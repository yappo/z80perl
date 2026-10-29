; ARGV is an ordinary GV/IO plus two IO flags: bit 0 marks ARGV,
; bit 1 means a file sequence has started. IO+12 optionally owns STDIN's
; IO, sharing its buffered bytes while keeping ARGV's own line counter.
AR48_IO EQU 0xCFB0
AR48_AV EQU 0xCFB4
AR48_INITIAL EQU 0xCFB8
AR48_PHASE EQU 0xCFB9

io48_install_argv:
    XOR A
    LD (I47_BOOT_KIND),A
    LD HL,io48_argv_glob
    LD DE,S32_BYTES
    LD BC,5
    LDIR
    LD HL,S32_BYTES
    LD BC,5
    CALL io47_install
    RET C
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    CALL sv32_view
    INC HL
    SET 0,(HL)
    XOR A
    RET
io48_argv_glob:
    DB "*ARGV"
io48_argv_array:
    DB "@ARGV"
io48_argv_scalar:
    DB "$ARGV"
io48_stdin_glob:
    DB "*STDIN"

; local *ARGV replaces the GP. Its next IO slot must regain ARGV magic.
io49_gv_is_argv:
    LD HL,(I46_GLOB)
    LD DE,(I46_GLOB+2)
    CALL sv32_view
    RET C
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    PUSH DE
    PUSH HL
    CALL buf_length
    JR C,io49_argv_name_error
    LD A,D
    OR E
    OR H
    JR NZ,io49_argv_name_wrong
    LD A,L
    CP 4
    JR NZ,io49_argv_name_wrong
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    POP HL
    POP DE
    CALL buf_page
    RET C
    CALL byte32_map
    LD DE,io48_argv_glob+1
    LD B,4
io49_argv_name_match:
    LD A,(DE)
    CP (HL)
    JR NZ,io49_not_argv
    INC DE
    INC HL
    DJNZ io49_argv_name_match
    LD A,1
    OR A
    RET
io49_argv_name_wrong:
    POP HL
    POP DE
io49_not_argv:
    XOR A
    RET
io49_argv_name_error:
    POP HL
    POP DE
    RET
io49_mark_argv:
    CALL io49_gv_is_argv
    RET C
    OR A
    RET Z
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    CALL sv32_view
    RET C
    INC HL
    SET 0,(HL)
    XOR A
    RET

io48_default_argv:
    LD HL,io48_argv_glob
    LD BC,5
    PUSH BC
    CALL io48_global_copy
    POP BC
    CALL io47_global
    RET C
    XOR A
    JP io46_handle
io48_global_copy:
    LD DE,S32_BYTES
    LDIR
    LD HL,S32_BYTES
    RET
io48_is_argv:
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL sv32_view
    RET C
    INC HL
    LD A,(HL)
    AND 1
    RET

; Prepare the first file only when needed. Return A=1 for a current file,
; A=0 when the complete sequence is exhausted, C for an internal failure.
io48_argv_prepare:
    CALL io48_is_argv
    RET C
    OR A
    JR Z,io48_ordinary_ready
    BIT 1,(HL)
    JR NZ,io48_ordinary_ready
    SET 1,(HL)
    CALL io47_pointer
    RET C
    LD DE,44
    ADD HL,DE
    LD D,H
    LD E,L
    INC DE
    LD BC,7
    LD (HL),0
    LDIR
    LD A,1
    LD (AR48_INITIAL),A
    JR io48_argv_open_next
io48_ordinary_ready:
    LD A,1
    OR A
    RET
io48_argv_next:
    CALL io48_is_argv
    RET C
    OR A
    RET Z
    XOR A
    LD (AR48_INITIAL),A
io48_argv_open_next:
    LD HL,I46_IO
    LD DE,AR48_IO
    LD BC,4
    LDIR
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    RET C
    LD HL,io48_argv_array
    LD BC,5
    PUSH BC
    CALL io48_global_copy
    POP BC
    CALL io47_global
    RET C
    LD (AR48_AV),HL
    LD (AR48_AV+2),DE
    CALL av32_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,io48_argv_shift
    LD A,(AR48_INITIAL)
    OR A
    JP Z,io48_argv_finished
    LD A,2
    LD (AR48_INITIAL),A
    LD A,45
    LD (S32_BYTES),A
    LD HL,1
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    JR io48_argv_name
io48_argv_shift:
    LD HL,(AR48_AV)
    LD DE,(AR48_AV+2)
    CALL av32_shift
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
io48_argv_name:
    LD HL,io48_argv_scalar
    LD BC,5
    PUSH BC
    CALL io48_global_copy
    POP BC
    CALL io47_global
    RET C
    PUSH DE
    PUSH HL
    LD HL,X32_RIGHT
    LD DE,V32_SOURCE_ID
    LD BC,4
    LDIR
    POP HL
    POP DE
    CALL sv32_assign
    RET C
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL scalar32_string
    RET C
    PUSH DE
    PUSH HL
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    POP HL
    POP DE
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    CALL io46_range
    RET C
    CALL io46_contiguous
    RET C
    LD HL,(IO46_POINTER)
    LD BC,(IO46_COUNT)
    LD A,B
    OR A
    JR NZ,io48_argv_regular
    LD A,C
    CP 1
    JR NZ,io48_argv_regular
    LD A,(HL)
    CP 45
    JR NZ,io48_argv_regular
    LD A,(AR48_INITIAL)
    CP 2
    JR Z,io48_argv_stdin
    LD A,(X32_OP+2)
    AND 16
    JR Z,io48_argv_stdin
io48_argv_regular:
    LD A,(X32_OP+2)
    AND 16
    JR NZ,io48_argv_regular_ready
    ; The ordinary diamond inherits two-argument open syntax. Until pipes
    ; and mode prefixes exist, reject them rather than opening that spelling.
    LD HL,(IO46_POINTER)
    LD BC,(IO46_COUNT)
    LD A,B
    OR C
    JR Z,io48_argv_regular_ready
    LD A,(HL)
    CP 33
    JR C,io48_argv_special
    CP 60
    JR Z,io48_argv_special
    CP 62
    JR Z,io48_argv_special
    CP 124
    JR Z,io48_argv_special
    CP 43
    JR NZ,io48_argv_check_end
    LD A,B
    OR A
    JR NZ,io48_argv_check_mode
    LD A,C
    CP 1
    JR Z,io48_argv_regular_ready
io48_argv_check_mode:
    INC HL
    LD A,(HL)
    DEC HL
    CP 60
    JR Z,io48_argv_special
    CP 62
    JR Z,io48_argv_special
io48_argv_check_end:
    ADD HL,BC
    DEC HL
    LD A,(HL)
    CP 33
    JR C,io48_argv_special
    CP 124
    JR Z,io48_argv_special
io48_argv_regular_ready:
    LD A,1
    LD (IO46_MODE),A
    LD HL,(AR48_IO)
    LD DE,(AR48_IO+2)
    XOR A
    CALL io46_operation
    PUSH AF
    CALL io46_release_buffer
    POP AF
    JR NC,io48_argv_opened
    LD B,A
    LD A,(IO46_SYSTEM)
    OR A
    LD A,B
    SCF
    RET NZ
    CALL io46_set_errno
    ; Diagnostics are emitted before trying the next pathname.
    CALL io48_argv_warning
    RET C
    OR A
    JR Z,io48_argv_warn_done
    LD A,2
    OR A
    RET
io48_argv_warn_done:
    XOR A
    LD (AR48_INITIAL),A
    JP io48_argv_open_next
io48_argv_special:
    CALL io46_release_buffer
    RET C
    LD A,MM_E_UNSUPPORTED
    SCF
    RET
io48_argv_opened:
    LD HL,AR48_IO
    LD DE,I46_IO
    LD BC,4
    LDIR
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    RET C
    LD A,1
    OR A
    RET
io48_argv_stdin:
    CALL io46_release_buffer
    RET C
    LD HL,(AR48_IO)
    LD DE,(AR48_IO+2)
    LD (IO46_ID),HL
    LD (IO46_ID+2),DE
    CALL io48_drop_parent
    RET C
    LD HL,io48_stdin_glob
    LD BC,6
    PUSH BC
    CALL io48_global_copy
    POP BC
    CALL io47_global
    RET C
    XOR A
    CALL io46_handle
    RET C
    CALL sv32_retain
    RET C
    PUSH DE
    PUSH HL
    LD HL,(AR48_IO)
    LD DE,(AR48_IO+2)
    CALL sv32_view
    LD DE,12
    ADD HL,DE
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    LD HL,AR48_IO
    LD DE,I46_IO
    LD BC,4
    LDIR
    CALL io47_pointer
    RET C
    PUSH HL
    LD DE,8
    ADD HL,DE
    LD (HL),1
    POP HL
    LD DE,32
    ADD HL,DE
    LD (HL),5
    JP io48_argv_opened
io48_argv_finished:
    ; eof() leaves the exhausted last stream in place. The following
    ; readline must report EOF once before a fresh empty ARGV uses STDIN.
    LD A,(AR48_PHASE)
    CP 2
    JR NZ,io48_argv_finish_read
    XOR A
    RET
io48_argv_finish_read:
    LD HL,(AR48_IO)
    LD DE,(AR48_IO+2)
    LD (IO46_ID),HL
    LD (IO46_ID+2),DE
    CALL io48_drop_parent
    RET C
    LD HL,(AR48_IO)
    LD DE,(AR48_IO+2)
    CALL sv32_view
    INC HL
    RES 1,(HL)
    CALL io47_pointer
    RET C
    LD DE,8
    ADD HL,DE
    LD (HL),0
    XOR A
    RET
io48_drop_parent:
    LD HL,(IO46_ID)
    LD DE,(IO46_ID+2)
    CALL sv32_view
    RET C
    LD DE,12
    ADD HL,DE
    JP sv32_clear_owner

io48_close_flags:
    LD HL,(IO46_ID)
    LD DE,(IO46_ID+2)
    CALL sv32_view
    RET C
    INC HL
    RES 1,(HL)
    XOR A
    RET

; Select the shared byte stream for low-level operations only. Higher
; record processing keeps ARGV's IO and its independent line counter.
io48_operation_target:
    CP 2
    RET C
    PUSH AF
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR Z,io48_operation_original
    POP BC
    POP BC
    POP AF
    RET
io48_operation_original:
    POP HL
    POP DE
    POP AF
    RET

io48_forward_byte:
    XOR A
    JR io48_forward
io48_forward_position:
    LD A,1
    JR io48_forward
io48_forward_eof:
    LD A,2
io48_forward:
    ; Store a small operation kind, never a pointer into another ROM bank.
    LD (AR48_FORWARD),A
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    LD (I46_IO),HL
    LD (I46_IO+2),DE
    CALL io48_forward_call
    EXX
    EX AF,AF'
    POP HL
    POP DE
    LD (I46_IO),HL
    LD (I46_IO+2),DE
    EX AF,AF'
    EXX
    RET
AR48_FORWARD EQU 0xCFBA
io48_forward_call:
    LD A,(AR48_FORWARD)
    OR A
    JP Z,io47_getbyte
    CP 1
    JP Z,io47_logical_position
    JP io47_stream_eof

io48_eof_argv:
    CALL io46_begin
    RET C
    CALL io48_default_argv
    RET C
    CALL sv32_retain
    RET C
    LD (X32_RECORD_TEMP),HL
    LD (X32_RECORD_TEMP+2),DE
    LD A,2
    LD (AR48_PHASE),A
    CALL io48_argv_prepare
    RET C
io48_eof_argv_ready:
    CP 2
    RET Z
    OR A
    JP Z,io46_true
    CALL io47_stream_eof
    RET C
    OR A
    JR NZ,io48_eof_stream
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    LD A,5
    CALL io46_operation
    RET C
    PUSH DE
    PUSH HL
    CALL io47_logical_position
    POP BC
    OR A
    SBC HL,BC
    EX DE,HL
    POP BC
    SBC HL,BC
    LD HL,0
    JP C,io46_eof_result
    JR io48_eof_advance
io48_eof_stream:
    LD A,H
    OR L
    JP Z,io46_eof_result
io48_eof_advance:
    CALL io48_argv_next
    RET C
    JR io48_eof_argv_ready

