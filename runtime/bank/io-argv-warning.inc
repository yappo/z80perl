; Diagnostic continuation 7 owns an AV in frame+20. Four AV elements keep
; readline's temporary scalars alive; the fifth is a PV holding byte state.
; WP47_IO is the existing managed pending-continuation owner. It is empty
; before a Perl warning hook starts, so print inside that hook is independent.
AR48_SAVE_INDEX EQU 0xCFBC
io48_argv_warning:
    LD A,46
    CALL warning41_enabled_d
    RET C
    OR A
    RET Z
    DEC A
    LD (X32_DIAG_FATAL),A
    CALL io48_save_record
    JP C,io48_warning_failed
    CALL io46_message_begin
    JP C,io48_warning_failed
    LD HL,io48_cant_open
    CALL io48_message_text
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL scalar32_print
    JP C,io48_warning_failed
    LD HL,io48_colon
    CALL io48_message_text
    LD HL,io48_errno_name
    LD BC,2
    CALL io48_global_copy
    LD BC,2
    CALL io47_global
    JP C,io48_warning_failed
    CALL scalar32_print
    JP C,io48_warning_failed
    ; Entering a Perl CV reuses LEFT/RIGHT/EXTRA for code, arguments and
    ; pad. The saved AV now owns these values; drop the transient owners
    ; before the call machinery overwrites those slots.
    CALL run32_cleanup_values
    JP C,io48_warning_failed
    CALL diagnostic48_source_suffix
    JP C,io48_warning_failed
    CALL io48_input_line_suffix
    JP C,io48_warning_failed
    CALL diagnostic32_period
    CALL io48_message_after_suffix
    JP C,io48_warning_failed
    OR A
    JR Z,io48_warning_inline
    LD A,7
    LD (VC_ITEM+11),A
    LD HL,WP47_IO
    LD DE,VC_ITEM+20
    LD BC,4
    LDIR
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_write
    JP C,io48_warning_failed
    LD HL,0
    LD (WP47_IO),HL
    LD (WP47_IO+2),HL
    LD A,1
    OR A
    RET
io48_warning_inline:
    CALL io48_restore_record
    RET C
    XOR A
    RET
io48_warning_failed:
    PUSH AF
    CALL io46_release_buffer
    LD HL,WP47_IO
    CALL sv32_clear_owner
    POP AF
    RET
io48_cant_open:
    DB "Can't open ",0
io48_colon:
    DB ": ",0
io48_errno_name:
    DB "$!"
io48_message_text:
    LD A,(HL)
    OR A
    RET Z
    CALL exception32_emit_byte
    INC HL
    JR io48_message_text

io48_input_line_suffix:
    CALL io47_pointer
    RET C
    LD DE,44
    ADD HL,DE
    LD DE,N39_A
    LD BC,8
    LDIR
    XOR A
    LD (N39_A+8),A
    LD HL,N39_A
    LD B,8
io48_line_nonzero:
    OR (HL)
    INC HL
    DJNZ io48_line_nonzero
    RET Z
    LD HL,io48_input_line_text
    CALL io48_message_text
    CALL n39_format
    RET C
    LD HL,S32_BYTES
    LD BC,(S32_LOCAL_LENGTH)
io48_line_digit:
    LD A,B
    OR C
    RET Z
    LD A,(HL)
    CALL exception32_emit_byte
    INC HL
    DEC BC
    JR io48_line_digit
io48_input_line_text:
    DB ", <> line ",0

io48_save_record:
    CALL av32_new
    RET C
    LD (WP47_IO),HL
    LD (WP47_IO+2),DE
    LD HL,0
    LD (AR48_SAVE_INDEX),HL
io48_save_value:
    CALL io48_value_slot
    CALL named32_read_id
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    CALL io48_save_set
    RET C
    LD HL,(AR48_SAVE_INDEX)
    INC HL
    LD (AR48_SAVE_INDEX),HL
    LD A,L
    CP 4
    JR C,io48_save_value
    LD HL,272
    LD DE,0
    CALL buf_new
    RET C
    LD (I46_BUFFER),HL
    LD (I46_BUFFER+2),DE
    CALL sv32_make_pv
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    CALL io46_release_buffer
    RET C
    LD HL,X32_RESULT
    LD DE,A32_VALUE
    LD BC,4
    LDIR
    CALL io48_save_set
    RET C
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
    CALL io48_saved_bytes
    RET C
    EX DE,HL
    LD HL,0xCE00
    LD BC,64
    LDIR
    LD HL,0xCF00
    LD BC,192
    LDIR
    LD HL,X32_START
    LD BC,12
    LDIR
    XOR A
    RET
io48_save_set:
    LD HL,(AR48_SAVE_INDEX)
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    LD HL,(WP47_IO)
    LD DE,(WP47_IO+2)
    JP av32_set
io48_value_slot:
    LD A,(AR48_SAVE_INDEX)
    CP 3
    LD HL,X32_RECORD_TEMP
    RET Z
    LD HL,X32_LEFT
    OR A
    RET Z
    LD HL,X32_RIGHT
    CP 1
    RET Z
    LD HL,X32_EXTRA
    RET
io48_saved_bytes:
    LD HL,4
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    LD HL,(WP47_IO)
    LD DE,(WP47_IO+2)
    CALL av32_get
    RET C
    CALL sv32_view
    CALL sv32_payload_id
    LD BC,0
    LD (BF_POS),BC
    LD (BF_POS+2),BC
    CALL buf_page
    RET C
    JP byte32_map
io48_restore_record:
    CALL io48_saved_bytes
    RET C
    LD DE,0xCE00
    LD BC,64
    LDIR
    LD DE,0xCF00
    LD BC,192
    LDIR
    LD DE,X32_START
    LD BC,12
    LDIR
    LD HL,0
    LD (AR48_SAVE_INDEX),HL
io48_restore_value:
    CALL io48_value_slot
    CALL sv32_clear_owner
    RET C
    LD HL,(AR48_SAVE_INDEX)
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    LD HL,(WP47_IO)
    LD DE,(WP47_IO+2)
    CALL av32_get
    RET C
    CALL sv32_retain
    RET C
    PUSH DE
    PUSH HL
    CALL io48_value_slot
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    LD HL,(AR48_SAVE_INDEX)
    INC HL
    LD (AR48_SAVE_INDEX),HL
    LD A,L
    CP 4
    JR C,io48_restore_value
    LD HL,WP47_IO
    JP sv32_clear_owner

io48_restore_warning:
    LD A,(HK32_ROW+11)
    CP 7
    JR NZ,io48_restore_none
    LD HL,HK32_ROW+20
    LD DE,WP47_IO
    LD BC,4
    LDIR
    LD HL,0
    LD (HK32_ROW+20),HL
    LD (HK32_ROW+22),HL
    LD A,(HK32_RETURNING)
    OR A
    JR NZ,io48_restore_none
    LD HL,WP47_IO
    JP sv32_clear_owner
io48_restore_none:
    XOR A
    RET
io48_hook_resume:
    LD HL,HK32_VALUE
    CALL sv32_clear_owner
    RET C
    CALL io48_restore_record
    RET C
    XOR A
    LD (AR48_INITIAL),A
    CALL io48_argv_open_next
    RET C
    CP 2
    JR Z,io48_hook_done
    LD B,A
    LD A,(AR48_PHASE)
    CP 2
    LD A,B
    JR Z,io48_hook_eof
    LD A,(AR48_PHASE)
    OR A
    LD A,B
    JR NZ,io48_hook_record
    OR A
    JR Z,io48_hook_empty
    CALL io48_readline_prepared
    JR io48_hook_result
io48_hook_empty:
    CALL io47_readline_error_return
    JR io48_hook_result
io48_hook_record:
    CALL io48_record_advanced
    JR io48_hook_result
io48_hook_eof:
    CALL io48_eof_argv_ready
io48_hook_result:
    RET C
io48_hook_done:
    LD A,1
    OR A
    RET
