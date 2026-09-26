pp_concat:
    LD HL,2
    JP m10_join
pp_interpolate:
    LD L,(IX+10)
    LD H,(IX+11)
; Join N stack values. Two passes (measure, copy), operands remain owned until
; construction finishes. IV conversion uses a six-byte scratch view per pass.
m10_join:
    LD DE,VALUE_CAPACITY+1
    PUSH HL
    OR A
    SBC HL,DE
    JP NC,error_arguments
    POP HL
    ADD HL,HL
    EX DE,HL
    LD HL,(VALUE_SP)
    LD (STR_END),HL
    OR A
    SBC HL,DE
    JP C,error_underflow
    LD (STR_START),HL
    LD (STR_CURSOR),HL
    LD DE,(VALUE_FLOOR)
    OR A
    SBC HL,DE
    JP C,error_underflow
    LD HL,0
    LD (STR_LENGTH),HL
m10_measure:
    CALL m10_next_view
    JP C,m10_measured
    LD HL,(STR_LENGTH)
    ADD HL,BC
    JP C,pv_error_capacity
    LD (STR_LENGTH),HL
    LD DE,HEAP_MAX_STRING+1
    OR A
    SBC HL,DE
    JP NC,pv_error_capacity
    JP m10_measure
m10_measured:
    LD BC,(STR_LENGTH)
    CALL pv_alloc
    LD (STR_BUFFER),HL
    LD (STR_DEST),HL
    LD HL,(STR_START)
    LD (STR_CURSOR),HL
m10_copy:
    CALL m10_next_view
    JP C,m10_copied
    LD A,B
    OR C
    JP Z,m10_copy
    LD DE,(STR_DEST)
    LDIR
    LD (STR_DEST),DE
    JP m10_copy
m10_copied:
    CALL sv_alloc
    LD (STR_RESULT),HL
    CALL resolve_sv
    LD (HL),SV_PV
    INC HL
    LD (HL),0
    INC HL
    LD DE,(STR_BUFFER)
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    LD DE,(STR_LENGTH)
    LD (HL),E
    INC HL
    LD (HL),D
m10_join_release:
    LD HL,(VALUE_SP)
    LD DE,(STR_START)
    OR A
    SBC HL,DE
    JP Z,m10_join_ready
    CALL pop_sv
    CALL sv_release
    JP m10_join_release
m10_join_ready:
    LD HL,(STR_RESULT)
    CALL push_owned_sv
    JP op_next
m10_next_view:
    LD HL,(STR_CURSOR)
    LD DE,(STR_END)
    OR A
    SBC HL,DE
    JP Z,m10_views_end
    LD HL,(STR_CURSOR)
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD (STR_CURSOR),HL
    EX DE,HL
    CALL m10_string_view
    OR A
    RET
m10_views_end:
    SCF
    RET
; HL=SV ID -> HL=read-only bytes, BC=length. View valid until next conversion.
m10_string_view:
    CALL resolve_sv
    LD A,(HL)
    CP SV_IV
    JP Z,m10_iv_view
    CP SV_RV
    JP Z,m18_rv_view
    CP SV_CODE
    JP Z,m12_code_view
    OR A
    JP Z,m10_empty_view
    CP SV_PV
    JP NZ,error_type
    INC HL
    LD A,(HL)
    OR A
    JP NZ,error_bank
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    EX DE,HL
    JP check_string
m10_empty_view:
    LD HL,CONST_BASE
    LD BC,0
    RET
m10_iv_view:
    INC HL
    BIT 0,(HL)
    JP NZ,m10_empty_view
    DEC HL
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD H,(HL)
    LD L,E
    LD DE,IV_BUFFER
    LD (IV_DEST),DE
    BIT 7,H
    JP Z,m10_iv_magnitude
    LD A,45
    CALL m10_iv_byte
    CALL m3_neg_hl
m10_iv_magnitude:
    XOR A
    LD (DECIMAL_STARTED),A
    LD DE,10000
    CALL m10_iv_digit
    LD DE,1000
    CALL m10_iv_digit
    LD DE,100
    CALL m10_iv_digit
    LD DE,10
    CALL m10_iv_digit
    LD A,1
    LD (DECIMAL_STARTED),A
    LD DE,1
    CALL m10_iv_digit
    LD HL,(IV_DEST)
    LD DE,IV_BUFFER
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    EX DE,HL
    RET
m10_iv_digit:
    LD C,48
m10_iv_digit_loop:
    OR A
    SBC HL,DE
    JP C,m10_iv_digit_ready
    INC C
    JP m10_iv_digit_loop
m10_iv_digit_ready:
    ADD HL,DE
    LD A,C
    CP 48
    JP NZ,m10_iv_digit_emit
    LD A,(DECIMAL_STARTED)
    OR A
    RET Z
m10_iv_digit_emit:
    LD A,1
    LD (DECIMAL_STARTED),A
    LD A,C
m10_iv_byte:
    PUSH HL
    LD HL,(IV_DEST)
    LD (HL),A
    INC HL
    LD (IV_DEST),HL
    POP HL
    RET
pp_discard:
    BIT 1,(IX+1)
    JP NZ,m15_discard
m15_old_discard:
    CALL pop_sv
    CALL m11_record_result
    CALL sv_release
    JP m3_statement_done
m10_print_result:
    LD HL,1
    JP m3_push_number
