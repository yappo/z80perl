; pp_warn chooses one exception value before invoking __WARN__ or writing
; to STDERR. RIGHT owns the string, including its character flag. Only the
; location suffix needs a byte vector; the original body stays in its BUF.
warn60_output:
    LD HL,(X32_END)
    LD BC,(X32_START)
    OR A
    SBC HL,BC
    EX DE,HL
    LD HL,(X32_END+2)
    LD BC,(X32_START+2)
    SBC HL,BC
    LD A,H
    OR L
    OR D
    JR NZ,warn60_list
    LD A,E
    OR A
    JR Z,warn60_previous
    DEC A
    JR NZ,warn60_list
    LD HL,X32_START
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_RV
    JR Z,warn60_reference
    CALL warn60_string
    RET C
    JR warn60_argument
warn60_list:
    CALL run32_join_range
    RET C
    CALL run32_pop_right
    RET C
warn60_argument:
    CALL warn60_range
    RET C
    JR NZ,warn60_check_newline
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    RET C
warn60_previous:
    CALL exception32_error_slot
    RET C
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_RV
    JR Z,warn60_reference
    CP V32_GV
    JR Z,warn60_default
    CALL warn60_string
    RET C
    CALL warn60_range
    RET C
    JR Z,warn60_default
    LD HL,warn60_caught
    JR warn60_suffix
warn60_reference:
    CALL warn60_has_hook
    JR Z,warn60_string_reference
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL sv32_clone
    RET C
    LD (EX32_VALUE),HL
    LD (EX32_VALUE+2),DE
    JP diagnostic32_finish
warn60_string_reference:
    CALL warn60_string
    RET C
    CALL warn60_range
    RET C
    JR Z,warn60_plain_suffix
warn60_check_newline:
    ; buf_page uses a byte offset within the backing BUF, including a
    ; sliced PV's starting offset. A final newline suppresses the location.
    LD HL,(S32_POSITION)
    LD BC,(S32_LENGTH)
    ADD HL,BC
    EX DE,HL
    LD HL,(S32_POSITION+2)
    LD BC,(S32_LENGTH+2)
    ADC HL,BC
    EX DE,HL
    CALL caller32_depth_decrement
    LD (BF_POS),HL
    LD (BF_POS+2),DE
    LD HL,(S32_BUFFER)
    LD DE,(S32_BUFFER+2)
    CALL buf_page
    RET C
    CALL byte32_map
    LD A,(HL)
    CP 10
    JR Z,warn60_deliver
warn60_plain_suffix:
    LD HL,warn60_empty
    JR warn60_suffix
warn60_default:
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    RET C
    LD HL,warn60_generic
warn60_suffix:
    PUSH HL
    CALL warn60_begin_suffix
    POP HL
    RET C
    CALL diagnostic32_text
    CALL diagnostic32_suffix_only
    RET C
    CALL exception32_end_message
    RET C
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,warn60_take_suffix
    LD HL,EX32_VALUE
    LD DE,P32_OTHER
    LD BC,4
    LDIR
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL pv32_concat
    RET C
    PUSH DE
    PUSH HL
    LD HL,EX32_VALUE
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (EX32_VALUE),HL
    LD (EX32_VALUE+2),DE
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    RET C
warn60_take_suffix:
    LD HL,EX32_VALUE
    CALL glob35_take_id
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
warn60_deliver:
    CALL warn60_has_hook
    JR Z,warn60_write
    LD HL,X32_RIGHT
    CALL glob35_take_id
    LD (EX32_VALUE),HL
    LD (EX32_VALUE+2),DE
    JP diagnostic32_finish
warn60_write:
    CALL io60_stderr
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,warn60_device
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL io52_print_pv
    RET C
    OR A
    RET NZ
    JP diagnostic32_finish
warn60_device:
    ; There is no Perl IO slot. Use the machine's standard error device.
    LD A,0xF1
    LD (S32_PORT),A
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL scalar32_print
    RET C
    JP diagnostic32_finish
warn60_string:
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL scalar32_string
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    RET
warn60_range:
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL scalar32_capture
    RET C
    CALL scalar32_pv_range
    RET C
    LD HL,(S32_LENGTH)
    LD DE,(S32_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    RET
warn60_has_hook:
    LD HL,(HK32_CODE)
    LD DE,(HK32_CODE+2)
    LD A,H
    OR L
    OR D
    OR E
    RET
warn60_begin_suffix:
    CALL exception32_begin_message
    RET C
    XOR A
    LD (S32_PORT),A
    RET
warn60_caught:
    DB 9,"...caught",0
warn60_generic:
    DB "Warning: something's wrong",0
warn60_empty:
    DB 0

; do_print found a character above 255 on a byte stream. The body remains
; owned by RIGHT. Both messages go to the same handle, in Perl's order.
warn60_wide:
    LD A,88
    CALL warning41_enabled_d
    RET C
    OR A
    RET Z
    DEC A
    LD (X32_DIAG_FATAL),A
    CALL warn60_begin_secondary
    RET C
    LD HL,warn60_wide_text
    CALL diagnostic32_text
    JR warn60_end_secondary
warn60_begin_secondary:
    LD A,(X32_DIAG_FATAL)
    OR A
    CALL NZ,hook32_lookup
    RET C
    JP warn60_begin_suffix
warn60_end_secondary:
    CALL diagnostic32_suffix_only
    RET C
    LD A,(X32_DIAG_FATAL)
    OR A
    JP NZ,diagnostic32_finish
    CALL exception32_end_message
    RET C
    LD HL,(EX32_VALUE)
    LD DE,(EX32_VALUE+2)
    CALL io47_print_pv_bytes
    PUSH AF
    LD HL,EX32_VALUE
    CALL sv32_clear_owner
    POP AF
    RET C
    LD HL,X32_RIGHT
    LD DE,I52_RESULT
    LD BC,4
    LDIR
    XOR A
    RET
warn60_wide_text:
    DB "Wide character in warn",0
