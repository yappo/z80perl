run46_print:
    XOR A
    LD (I47_DEFAULT_PRINT),A
    CALL warning41_print_resume
    RET C
    LD (I46_PRINT_RESUMED),A
    OR A
    JR NZ,io46_print_handle
    CALL run32_mark_pop
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_START
    LD BC,4
    LDIR
    LD HL,X32_LIST_END
    LD DE,X32_END
    LD BC,4
    LDIR
io46_print_handle:
    CALL io47_print_restore_io
    RET C
    OR A
    JR NZ,io47_print_io_ready
    LD A,(I47_DEFAULT_PRINT)
    OR A
    JR Z,io47_explicit_print
    XOR A
    CALL io47_root_get
    RET C
    JR io47_print_got_handle
io47_explicit_print:
    XOR A
    CALL run32_string_arg
    RET C
io47_print_got_handle:
    XOR A
    CALL io46_handle
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,io46_bad_handle
    CALL io47_print_pin
    RET C
io47_print_io_ready:
    LD HL,(WP52_PV)
    LD DE,(WP52_PV+2)
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,io52_print_resume_value
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    CALL sv32_view
    CALL sv32_payload_id
    LD (IO46_BUF),HL
    LD (IO46_BUF+2),DE
    CALL io46_state_pointer
    RET C
    LD DE,8
    ADD HL,DE
    BIT 1,(HL)
    JP Z,io46_bad_handle
    LD A,(I47_DEFAULT_PRINT)
    OR A
    JR NZ,io46_print_next
    LD A,(I46_PRINT_RESUMED)
    OR A
    JR NZ,io46_print_next
    LD HL,X32_START
    LD DE,X32_INDEX
    LD BC,4
    LDIR
    LD HL,X32_INDEX
    CALL source32_increment
    RET C
io46_print_next:
    LD HL,(X32_INDEX)
    LD BC,(X32_END)
    OR A
    SBC HL,BC
    JR NZ,io46_print_arg
    LD HL,(X32_INDEX+2)
    LD BC,(X32_END+2)
    SBC HL,BC
    JP Z,io47_print_finish
io46_print_arg:
    LD A,1
    LD (IO46_SYSTEM),A
    LD A,1
    LD (WP52_PHASE),A
    CALL io47_print_between
    JP C,io46_boolean_result
    OR A
    RET NZ
io52_after_separator:
    XOR A
    LD (WP52_PHASE),A
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    RET C
    LD HL,X32_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    CALL warning41_print_value
    RET C
    CP 2
    RET Z
    OR A
    JP NZ,io46_print_next
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL scalar32_string
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    CALL io47_print_pv
    JP C,io46_boolean_result
    OR A
    RET NZ
    JR io46_print_advance
io47_print_pv:
    JP io52_print_pv
io47_print_pv_bytes:
    LD A,1
    LD (IO46_SYSTEM),A
    CALL io46_range
    RET C
    LD HL,I46_RANGE
    LD DE,I46_BUFFER
    LD BC,4
    LDIR
    LD HL,I46_RANGE+4
    LD DE,I46_OFFSET
    LD BC,4
    LDIR
    LD HL,I46_RANGE+8
    LD DE,I46_LENGTH
    LD BC,4
    LDIR
    LD HL,0
    LD (I46_DONE),HL
    LD (I46_DONE+2),HL
    ; The chunk reader selects window 6, including for default STDOUT and
    ; warning output that do not enter through run46_file.
    IN A,(0x8C)
    LD L,A
    IN A,(0x8D)
    LD H,A
    PUSH HL
    CALL io46_print_bytes
    EX AF,AF'
    EXX
    POP HL
    LD A,L
    OUT (0x8C),A
    LD A,H
    OUT (0x8D),A
    EXX
    EX AF,AF'
    RET
io46_print_bytes:
    LD HL,(I46_LENGTH)
    LD DE,(I46_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL io46_transfer_chunk
    RET C
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    LD A,3
    CALL io46_operation
    JR C,io46_print_write_error
    CALL io46_progress
    JR io46_print_bytes
io46_print_write_error:
    ; write_to_stderr ignores stream write errors. Preserve failures in the
    ; memory kernel, and the regular print handler's own error protocol.
    LD B,A
    LD A,(X32_OP)
    CP 25
    JR NZ,io46_print_return_error
    LD A,(IO46_SYSTEM)
    OR A
    LD A,B
    JP Z,io46_set_errno
io46_print_return_error:
    LD A,B
    SCF
    RET
io46_print_advance:
    LD HL,X32_INDEX
    CALL source32_increment
    RET C
    JR io46_print_next

I47_DEFAULT_PRINT EQU 0xCF76
io47_default_print:
    LD A,1
    LD (I47_DEFAULT_PRINT),A
    JP io46_print_handle
io47_print_between:
    LD HL,(X32_INDEX)
    LD BC,(X32_START)
    OR A
    SBC HL,BC
    LD E,L
    LD D,H
    LD HL,(X32_INDEX+2)
    LD BC,(X32_START+2)
    SBC HL,BC
    LD A,H
    OR L
    JR NZ,io47_print_delimiter
    LD A,(I47_DEFAULT_PRINT)
    XOR 1
    LD C,A
    LD B,0
    EX DE,HL
    OR A
    SBC HL,BC
    LD A,H
    OR L
    RET Z
io47_print_delimiter:
    LD A,44
    JP io47_print_separator
io47_print_finish:
    LD A,1
    LD (IO46_SYSTEM),A
    LD A,2
    LD (WP52_PHASE),A
    LD A,92
    CALL io47_print_separator
    JP C,io46_boolean_result
    OR A
    RET NZ
    JP io46_true
io47_print_separator:
    PUSH AF
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    POP BC
    RET C
    LD A,B
    CALL io47_output_global
    RET C
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    OR A
    RET Z
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL scalar32_string
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    JP io47_print_pv

; A warning can change select(). The interrupted print keeps its original
; IO, retained by its diagnostic frame, rather than consulting select again.
WP47_IO EQU 0xCDC0
io47_print_pin:
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    CALL sv32_retain
    RET C
    LD (X32_RECORD_TEMP),HL
    LD (X32_RECORD_TEMP+2),DE
    XOR A
    RET
io47_print_restore_io:
    LD HL,(WP47_IO)
    LD DE,(WP47_IO+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD (I46_IO),HL
    LD (I46_IO+2),DE
    LD (X32_RECORD_TEMP),HL
    LD (X32_RECORD_TEMP+2),DE
    LD HL,0
    LD (WP47_IO),HL
    LD (WP47_IO+2),HL
    LD A,1
    OR A
    RET
io47_print_save:
    LD HL,(X32_RECORD_TEMP)
    LD DE,(X32_RECORD_TEMP+2)
    CALL sv32_retain
    RET C
    LD (WP47_IO),HL
    LD (WP47_IO+2),DE
    LD (VC_ITEM+24),HL
    LD (VC_ITEM+26),DE
    XOR A
    RET
io47_print_transferred:
    LD A,(VC_ITEM+11)
    CP 3
    JR NZ,io47_print_transfer_done
    LD HL,0
    LD (WP47_IO),HL
    LD (WP47_IO+2),HL
io47_print_transfer_done:
    XOR A
    RET
io47_print_restore_frame:
    LD A,(HK32_ROW+11)
    CP 10
    JR Z,io52_print_restore_io
    CP 3
    JR NZ,io47_print_transfer_done
io52_print_restore_io:
    LD HL,(HK32_ROW+24)
    LD DE,(HK32_ROW+26)
    LD (WP47_IO),HL
    LD (WP47_IO+2),DE
    LD A,(HK32_RETURNING)
    OR A
    JR Z,io47_print_drop
    LD A,(HK32_RESUME_KIND)
    CP 1
    JR NZ,io47_print_drop
    XOR A
    RET
io47_print_drop:
    LD HL,WP47_IO
    JP sv32_clear_owner
