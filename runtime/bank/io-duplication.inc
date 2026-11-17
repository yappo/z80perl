; A duplicated IO owns a shared four-byte physical file position in +16.
; Per-handle layers, input buffers and close state remain in its own BUF.
; Synchronous scratch is preserved by existing destructor snapshots.
I58_TARGET EQU 0xEBD4
I58_SOURCE EQU 0xEBD8
I58_SHARE EQU 0xEBDC
I58_DUP EQU 0xEBE0
I58_MODELEN EQU 0xEBE2
I58_TEXTPOS EQU 0xEBE4
I58_TEXTLEN EQU 0xEBE6
I58_POSITION EQU 0xEBE8
I58_STATE EQU 0xCE00

io58_fileno:
    CALL io46_one_handle
    RET C
    JR Z,io58_fileno_undef
    CALL io47_pointer
    RET C
    LD DE,8
    ADD HL,DE
    LD A,(HL)
    OR A
    JR Z,io58_fileno_undef
    CALL io58_number
    RET C
    JP io46_return_count
io58_fileno_undef:
    CALL sv32_new
    RET C
    JP run32_string_return
; Stable logical descriptor: standard IO tags +2 are 1/2/3; others ID+3.
io58_number:
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    PUSH DE
    PUSH HL
    CALL sv32_view
    INC HL
    INC HL
    LD A,(HL)
    POP HL
    POP DE
    OR A
    JR Z,io58_number_regular
    DEC A
    LD L,A
    LD H,0
    LD DE,0
    OR A
    RET
io58_number_regular:
    LD BC,3
    ADD HL,BC
    RET NC
    INC DE
    XOR A
    RET
; DE:HL IO. Detach ownership before releasing, including close and reopen.
io58_drop_share:
    CALL sv32_raw_view
    RET C
    LD DE,16
    ADD HL,DE
    CALL glob35_take_id
    JP unit32_release_buffer
; BUF ID -> borrowed D-window pointer. Does not change IO46_BUF.
io58_buffer_pointer:
    PUSH HL
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    POP HL
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    XOR A
    RET
io58_operation_share:
    LD HL,(IO46_ID)
    LD DE,(IO46_ID+2)
    CALL sv32_view
    RET C
    LD DE,16
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    RET
io58_load_position:
    LD A,(IO46_FUNCTION)
    CP 2
    JR NC,io58_load_active
    XOR A
    RET
io58_load_active:
    CALL io58_operation_share
    RET C
    RET Z
    CALL io58_buffer_pointer
    RET C
    LD DE,IO46_STATE+4
    LD BC,4
    LDIR
    XOR A
    RET
io58_store_position:
    LD A,(IO46_FUNCTION)
    CP 2
    JR NC,io58_store_active
    XOR A
    RET
io58_store_active:
    CALL io58_operation_share
    RET C
    RET Z
    CALL io58_buffer_pointer
    RET C
    EX DE,HL
    LD HL,IO46_STATE+4
    LD BC,4
    LDIR
    XOR A
    RET

; Separate an optional & from the mode. HL/BC is its contiguous text.
; Keep normal mode parsing in the original routine, using an exact prefix.
io58_parse_mode:
    XOR A
    LD (I58_DUP),A
    LD (I58_MODELEN),HL
    PUSH HL
    PUSH BC
io58_find_amp:
    LD A,B
    OR C
    JR Z,io58_regular_mode
    LD A,(HL)
    CP 38
    JR Z,io58_amp
    INC HL
    DEC BC
    JR io58_find_amp
io58_regular_mode:
    POP BC
    POP HL
    JP io46_parse_mode
io58_amp:
    INC HL
    DEC BC
    LD (I58_TEXTPOS),HL
    LD (I58_TEXTLEN),BC
    LD A,B
    OR C
    JR Z,io58_amp_ok
    LD A,(HL)
    CP 61
    JR Z,io58_reuse_unsupported
io58_amp_ok:
    LD A,1
    LD (I58_DUP),A
    DEC HL
    LD DE,(I58_MODELEN)
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    POP DE
    POP HL
    JP io46_parse_mode
io58_reuse_unsupported:
    POP BC
    POP HL
    JP io46_bad_mode

; Convert the remaining bytes of a two-argument mode to an owned PV.
; The contiguous input lives in window 6 and stays valid across SV creation.
io58_text_target:
    LD HL,(I46_BUFFER)
    LD DE,(I46_BUFFER+2)
    CALL sv32_make_pv
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    CALL sv32_view
    RET C
    LD DE,12
    ADD HL,DE
    PUSH HL
    LD HL,(I58_TEXTPOS)
    LD DE,(IO46_POINTER)
    OR A
    SBC HL,DE
    EX DE,HL
    POP HL
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    LD (HL),0
    INC HL
    LD (HL),0
    INC HL
    LD DE,(I58_TEXTLEN)
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    LD (HL),0
    INC HL
    LD (HL),0
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    XOR A
    RET

; The source can be a descriptor number, a handle name, or a GLOB reference.
io58_resolve_source:
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_PV
    JR Z,io58_source_string
    CP V32_IV
    JR Z,io58_source_number
    CP V32_NV
    JR Z,io58_source_number
    JR io58_source_handle
io58_source_string:
    LD HL,(S32_CACHE+16)
    LD DE,(S32_CACHE+18)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,io58_source_handle
    LD HL,S32_CACHE+12
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(S32_CACHE+8)
    LD DE,(S32_CACHE+10)
    CALL io58_source_byte
    RET C
    CP 48
    JR C,io58_source_handle
    CP 58
    JR NC,io58_source_handle
io58_source_number:
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL io46_integer
    RET C
    OR A
    JP NZ,io58_bad_source
    LD A,D
    OR E
    OR H
    JR NZ,io58_source_regular
    LD A,L
    CP 3
    JR NC,io58_source_regular
    LD HL,io58_stdin
    LD BC,5
    OR A
    JR Z,io58_standard
    INC C
    LD HL,io58_stdout
    DEC A
    JR Z,io58_standard
    LD HL,io58_stderr
io58_standard:
    LD (S32_LOCAL_LENGTH),BC
    LD DE,S32_BYTES
    LDIR
    CALL scalar32_local_pv
    RET C
    LD (X32_RECORD_TEMP),HL
    LD (X32_RECORD_TEMP+2),DE
    XOR A
    JP io46_handle
io58_source_regular:
    LD BC,3
    OR A
    SBC HL,BC
    JR NC,io58_source_id
    DEC DE
io58_source_id:
    LD (I46_IO),HL
    LD (I46_IO+2),DE
    CALL sv32_view
    JR C,io58_bad_source
    LD A,(HL)
    CP V32_IO
    JR NZ,io58_bad_source
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    XOR A
    RET
io58_source_handle:
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    XOR A
    JP io46_handle
io58_source_byte:
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    LD A,(HL)
    OR A
    RET
io58_bad_source:
    LD A,9
    SCF
    RET
io58_stdin:
    DB "STDIN"
io58_stdout:
    DB "STDOUT"
io58_stderr:
    DB "STDERR"

; Borrow source from an argument; destination is I58_TARGET throughout.
io58_duplicate:
    ; open closes the destination before examining a duplicate descriptor.
    ; This also makes self-duplication fail with EBADF, as in Perl.
    PUSH DE
    PUSH HL
    LD HL,(I58_TARGET)
    LD DE,(I58_TARGET+2)
    LD A,1
    CALL io46_operation
    LD B,A
    LD A,(IO46_SYSTEM)
    OR A
    LD A,B
    POP HL
    POP DE
    JP NZ,io58_dup_kernel
    CALL io58_resolve_source
    JP C,io58_dup_error
    LD A,H
    OR L
    OR D
    OR E
    JP Z,io58_dup_bad
    LD (I58_SOURCE),HL
    LD (I58_SOURCE+2),DE
    CALL io47_pointer
    JP C,io58_dup_kernel
    LD DE,I58_STATE
    LD BC,34
    LDIR
    LD A,(I58_STATE+8)
    OR A
    JP Z,io58_dup_bad
    LD A,(I58_STATE+32)
    CP 4
    JP NC,io58_dup_bad
    ; A new duplicate starts without layers or an input buffer. Open's
    ; supplied access bits cannot grant access absent from the source.
    LD A,(IO46_MODE)
    AND 3
    LD B,A
    LD A,(I58_STATE+8)
    AND 3
    AND B
    CP B
    JP NZ,io58_dup_bad
    LD A,(I52_LAYER)
    LD (I58_STATE+33),A
    LD HL,(I58_SOURCE)
    LD DE,(I58_SOURCE+2)
    CALL sv32_view
    LD DE,16
    ADD HL,DE
    CALL named32_read_id
    LD (I58_SHARE),HL
    LD (I58_SHARE+2),DE
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,io58_share_ready
io58_share_allocate:
    LD HL,4
    LD DE,0
    CALL buf_new
    JP C,io58_dup_kernel
    LD (I58_SHARE),HL
    LD (I58_SHARE+2),DE
    CALL io58_buffer_pointer
    EX DE,HL
    LD HL,I58_STATE+4
    LD BC,4
    LDIR
    LD HL,(I58_SOURCE)
    LD DE,(I58_SOURCE+2)
    CALL sv32_view
    LD DE,16
    ADD HL,DE
    EX DE,HL
    LD HL,I58_SHARE
    LD BC,4
    LDIR
io58_share_ready:
    LD HL,(I58_SHARE)
    LD DE,(I58_SHARE+2)
    CALL buf_retain
    JP C,io58_dup_kernel
    LD HL,(I58_TARGET)
    LD DE,(I58_TARGET+2)
    CALL io58_drop_share
    JP C,io58_dup_kernel
    LD HL,(I58_TARGET)
    LD DE,(I58_TARGET+2)
    CALL sv32_view
    LD DE,16
    ADD HL,DE
    EX DE,HL
    LD HL,I58_SHARE
    LD BC,4
    LDIR
    LD HL,I58_TARGET
    LD DE,I46_IO
    LD BC,4
    LDIR
    CALL io47_pointer
    JP C,io58_dup_kernel
    PUSH HL
    EX DE,HL
    LD HL,I58_STATE
    LD BC,34
    LDIR
    ; Reset errors and byte/Unicode queues; keep per-handle line count.
    POP HL
    LD DE,34
    ADD HL,DE
    LD (HL),0
    INC HL
    LD B,9
io58_clear_read:
    LD (HL),0
    INC HL
    DJNZ io58_clear_read
    CALL io52_clear_queue
    JP C,io58_dup_kernel
    JP io46_true
io58_dup_bad:
    LD A,9
io58_dup_error:
    PUSH AF
    LD HL,I58_TARGET
    LD DE,I46_IO
    LD BC,4
    LDIR
    POP AF
    JP io46_file_error
io58_dup_kernel:
    SCF
    RET

io58_open_mode_failed:
    CALL io46_release_buffer
    JP io46_unknown_mode
io58_open_dup:
    LD A,(X32_OP+16)
    CP 2
    JR Z,io58_open_dup_text
    LD HL,(I58_TEXTLEN)
    LD A,H
    OR L
    JR NZ,io58_open_mode_failed
    CALL io46_release_buffer
    RET C
    LD A,2
    CALL run32_string_arg
    RET C
    JP io58_duplicate
io58_open_dup_text:
    CALL io58_text_target
    RET C
    PUSH DE
    PUSH HL
    CALL io46_release_buffer
    POP HL
    POP DE
    RET C
    JP io58_duplicate
