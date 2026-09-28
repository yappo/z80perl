; WARN/DIE consume already evaluated arguments in source order. No joined
; string allocation is needed for the current undef/IV/immutable-PV subset.
pp_warn:
    XOR A
    JR m6_diagnostic
pp_die:
    LD A,1
m6_diagnostic:
    LD (DIAG_FATAL),A
    XOR A
    LD (DIAG_LAST),A
    BIT 4,(IX+1)
    JR Z,m14_diag_static
    CALL m14_output_range
    JR m6_argument
m14_diag_static:
    LD L,(IX+10)
    LD H,(IX+11)
    LD A,H
    OR L
    JP Z,error_arguments
    PUSH HL
    LD DE,VALUE_CAPACITY+1
    OR A
    SBC HL,DE
    JP NC,error_arguments
    POP HL
    ADD HL,HL
    EX DE,HL
    LD HL,(VALUE_SP)
    LD (PRINT_END),HL
    OR A
    SBC HL,DE
    JP C,error_underflow
    PUSH HL
    LD DE,(VALUE_FLOOR)
    OR A
    SBC HL,DE
    JP C,error_underflow
    POP HL
    LD (PRINT_CURSOR),HL
    LD (VALUE_SP),HL
    LD HL,0
    LD (OUTPUT_OWNER),HL
m6_argument:
    LD HL,(OUTPUT_OWNER)
    CALL sv_release
    LD HL,0
    LD (OUTPUT_OWNER),HL
    LD HL,(PRINT_CURSOR)
    LD DE,(PRINT_END)
    OR A
    SBC HL,DE
    JP Z,m6_message_end
    LD HL,(PRINT_CURSOR)
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD (PRINT_CURSOR),HL
    EX DE,HL
    LD (OUTPUT_OWNER),HL
    CALL resolve_sv
    LD A,(HL)
    CP SV_UNDEF
    JR Z,m6_argument
    CP SV_IV
    JR Z,m6_integer
    CP SV_RV
    JP Z,m18_warn_rv
    CP SV_CODE
    JP Z,m12_warn_code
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
    CALL check_string
m6_bytes:
    LD A,B
    OR C
    JR Z,m6_argument
    LD A,(HL)
    OUT (PORT_STDERR),A
    LD (DIAG_LAST),A
    INC HL
    DEC BC
    JR m6_bytes
m6_integer:
    INC HL
    BIT 0,(HL)
    JR NZ,m6_argument
    DEC HL
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD H,(HL)
    LD L,E
    ; Decimal IV always emits at least one byte, never ends in LF.
    LD A,48
    LD (DIAG_LAST),A
    BIT 7,H
    JR Z,m6_magnitude
    LD A,45
    OUT (PORT_STDERR),A
    CALL m3_neg_hl
m6_magnitude:
    CALL m6_unsigned
    JP m6_argument
; Unsigned magnitude/line number in HL. Existing checked stderr digit helper.
m6_unsigned:
    XOR A
    LD (DECIMAL_STARTED),A
    LD DE,10000
    CALL m2_decimal_digit
    LD DE,1000
    CALL m2_decimal_digit
    LD DE,100
    CALL m2_decimal_digit
    LD DE,10
    CALL m2_decimal_digit
    LD A,1
    LD (DECIMAL_STARTED),A
    LD DE,1
    JP m2_decimal_digit
m6_message_end:
    LD A,(DIAG_LAST)
    CP 10
    JR Z,m6_finish
    OR A
    JR NZ,m6_location
    ; NUL cannot occur in accepted source strings, so LAST=0 means empty.
    LD A,(DIAG_FATAL)
    OR A
    LD HL,m6_msg_warn
    JR Z,m6_default_message
    LD HL,m6_msg_die
m6_default_message:
    CALL m2_write_message
m6_location:
    LD HL,m2_msg_location
    CALL m2_write_message
    LD HL,(ERROR_LINE)
    CALL m6_unsigned
    LD HL,m2_msg_end
    CALL m2_write_message
m6_finish:
    LD A,(DIAG_FATAL)
    OR A
    JR Z,m11_warn_result
    ; Terminal language failure: keep pad/scope for inspection, clear consumed
    ; temporaries and discard handler call frames. No next OP or unwind/resume.
    LD SP,CPU_STACK_TOP
    LD A,E_DIE
    JP machine_exit
m6_msg_warn: DB "Warning: something's wrong",0
m6_msg_die: DB "Died",0

m11_warn_result:
    BIT 5,(IX+1)
    CALL NZ,m20_capture_warn
    LD HL,1
    CALL m11_record_iv
    JP m3_statement_done
