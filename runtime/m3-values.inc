; M3 handlers preserve IX (the current OP). All values remain Z80-owned.
m3_handlers:
    DW pp_const,pp_print,pp_padsv,pp_gvsv,pp_declare,pp_sassign
    DW pp_add,pp_subtract,pp_multiply,pp_divide,pp_positive,pp_negate
    DW pp_inc,pp_dec,pp_enter,pp_leave

m3_statement_done:
    LD HL,(VALUE_SP)
    LD DE,VALUE_BASE
    OR A
    SBC HL,DE
    JP NZ,error_stack_remains
    LD HL,0
    LD (TEMP_COUNT),HL
    JP op_next
pop_sv:
    LD HL,(VALUE_SP)
    LD DE,VALUE_BASE
    OR A
    SBC HL,DE
    JP Z,error_underflow
    JP C,error_underflow
    ADD HL,DE
    DEC HL
    LD D,(HL)
    DEC HL
    LD E,(HL)
    LD (VALUE_SP),HL
    EX DE,HL
    RET
; HL=SV ID -> HL=signed IV. Reading undef never changes its SV.
sv_number:
    CALL resolve_sv
    LD A,(HL)
    OR A
    JP Z,m3_number_undef
    CP SV_IV
    JP NZ,error_type
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD H,(HL)
    LD L,E
    RET
m3_number_undef:
    LD HL,0
    RET
; Pure truth helper for M4; A=0/1. Checks PV range/bank as print does.
sv_truth:
    CALL resolve_sv
    LD A,(HL)
    OR A
    RET Z
    CP SV_IV
    JP Z,m3_truth_iv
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
    LD A,B
    OR C
    RET Z
    DEC BC
    LD A,B
    OR C
    JP NZ,m3_truth_true
    LD A,(HL)
    CP 48
    JP Z,m3_truth_false
m3_truth_true:
    LD A,1
    RET
m3_truth_false:
    XOR A
    RET
m3_truth_iv:
    INC HL
    INC HL
    LD A,(HL)
    INC HL
    OR (HL)
    RET Z
    JP m3_truth_true

; Decimal conversion uses registers only; no string is stored in the SV.
m3_print_iv:
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD H,(HL)
    LD L,E
    BIT 7,H
    JP Z,m3_print_magnitude
    LD A,45
    OUT (PORT_STDOUT),A
    CALL m3_neg_hl
m3_print_magnitude:
    XOR A
    LD (DECIMAL_STARTED),A
    LD DE,10000
    CALL m3_stdout_digit
    LD DE,1000
    CALL m3_stdout_digit
    LD DE,100
    CALL m3_stdout_digit
    LD DE,10
    CALL m3_stdout_digit
    LD A,1
    LD (DECIMAL_STARTED),A
    LD DE,1
    CALL m3_stdout_digit
    JP print_argument
m3_stdout_digit:
    LD C,48
m3_stdout_digit_loop:
    OR A
    SBC HL,DE
    JP C,m3_stdout_digit_ready
    INC C
    JP m3_stdout_digit_loop
m3_stdout_digit_ready:
    ADD HL,DE
    LD A,C
    CP 48
    JP NZ,m3_stdout_digit_emit
    LD A,(DECIMAL_STARTED)
    OR A
    RET Z
m3_stdout_digit_emit:
    LD A,1
    LD (DECIMAL_STARTED),A
    LD A,C
    OUT (PORT_STDOUT),A
    RET
m3_neg_hl:
    XOR A
    SUB L
    LD L,A
    SBC A,A
    SUB H
    LD H,A
    RET

; A compile-time binding always identifies a dedicated writable variable SV.
; Validate it and mark global materialization on first write (not on reads).
m3_target:
    LD L,(IX+10)
    LD H,(IX+11)
m3_target_id:
    LD (ASSIGN_TARGET),HL
    PUSH HL
    LD DE,257
    OR A
    SBC HL,DE
    JP C,error_sv
    LD DE,256
    OR A
    SBC HL,DE
    JP NC,error_sv
    POP HL
    PUSH HL
    LD DE,385
    OR A
    SBC HL,DE
    JP C,m3_target_pad
    PUSH HL
    LD DE,(GLOBAL_COUNT)
    OR A
    SBC HL,DE
    JP NC,error_sv
    POP HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD DE,GLOBAL_BASE+4
    ADD HL,DE
    LD (HL),1
    POP HL
    JP resolve_sv
m3_target_pad:
    POP HL
    PUSH HL
    LD DE,257
    OR A
    SBC HL,DE
    LD DE,(PAD_COUNT)
    OR A
    SBC HL,DE
    JP NC,error_sv
    POP HL
    JP resolve_sv

pp_declare:
    CALL m3_target
    LD B,SV_SIZE
    XOR A
m3_clear_variable:
    LD (HL),A
    INC HL
    DJNZ m3_clear_variable
    BIT 0,(IX+1)
    JP Z,m3_statement_done
pp_sassign:
    CALL m3_target
    PUSH HL
    CALL pop_sv
    CALL resolve_sv
    POP DE
    ; Copy records, sharing only immutable PV bytes. Self-copy is harmless.
    LD BC,SV_SIZE
    LDIR
    JP m3_statement_done

pp_inc:
    CALL m3_target
    LD HL,(ASSIGN_TARGET)
    CALL sv_number
    INC HL
    JP m3_store_update
pp_dec:
    CALL m3_target
    LD HL,(ASSIGN_TARGET)
    CALL sv_number
    DEC HL
m3_store_update:
    PUSH HL
    LD HL,(ASSIGN_TARGET)
    CALL resolve_sv
    POP DE
    CALL m3_write_iv
    JP m3_statement_done
; HL=SV address, DE=integer. Canonical IV clears all other fields.
m3_write_iv:
    LD (HL),SV_IV
    INC HL
    LD (HL),0
    INC HL
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    LD (HL),0
    INC HL
    LD (HL),0
    INC HL
    LD (HL),0
    INC HL
    LD (HL),0
    RET
; Allocate temporary IV from an arena reset at each statement boundary.
m3_push_number:
    PUSH HL
    LD HL,(TEMP_COUNT)
    LD DE,TEMP_CAPACITY
    OR A
    SBC HL,DE
    JP NC,m3_error_temp
    ADD HL,DE
    INC HL
    LD (TEMP_COUNT),HL
    PUSH HL
    LD DE,(TEMP_HIGH_WATER)
    OR A
    SBC HL,DE
    POP HL
    JP C,m3_temp_high_done
    LD (TEMP_HIGH_WATER),HL
m3_temp_high_done:
    LD DE,512
    ADD HL,DE
    PUSH HL
    CALL resolve_sv
    POP BC
    POP DE
    PUSH BC
    CALL m3_write_iv
    POP HL
    CALL push_sv
    JP op_next
m3_binary_numbers:
    CALL pop_sv
    CALL sv_number
    LD (ARITH_RIGHT),HL
    CALL pop_sv
    CALL sv_number
    LD DE,(ARITH_RIGHT)
    RET
pp_add:
    CALL m3_binary_numbers
    ADD HL,DE
    JP m3_push_number
pp_subtract:
    CALL m3_binary_numbers
    OR A
    SBC HL,DE
    JP m3_push_number
pp_positive:
    CALL pop_sv
    CALL sv_number
    JP m3_push_number
pp_negate:
    CALL pop_sv
    CALL sv_number
    CALL m3_neg_hl
    JP m3_push_number
pp_multiply:
    CALL m3_binary_numbers
    LD B,H
    LD C,L
    LD HL,0
    LD A,16
m3_multiply_loop:
    BIT 0,E
    JP Z,m3_multiply_skip
    ADD HL,BC
m3_multiply_skip:
    SLA C
    RL B
    SRL D
    RR E
    DEC A
    JP NZ,m3_multiply_loop
    JP m3_push_number
pp_divide:
    CALL m3_binary_numbers
    LD A,D
    OR E
    JP Z,m3_error_divzero
    LD A,H
    XOR D
    AND 128
    LD (ARITH_SIGN),A
    BIT 7,H
    CALL NZ,m3_neg_hl
    EX DE,HL
    BIT 7,H
    CALL NZ,m3_neg_hl
    EX DE,HL
    ; DE=positive divisor, BC=dividend then quotient, HL=remainder.
    LD B,H
    LD C,L
    LD HL,0
    LD A,16
m3_divide_loop:
    SLA C
    RL B
    ADC HL,HL
    OR A
    SBC HL,DE
    JP NC,m3_divide_set
    ADD HL,DE
    JP m3_divide_next
m3_divide_set:
    INC C
m3_divide_next:
    DEC A
    JP NZ,m3_divide_loop
    LD H,B
    LD L,C
    LD A,(ARITH_SIGN)
    OR A
    CALL NZ,m3_neg_hl
    JP m3_push_number

; Scope frames hold IDs, not snapshots of outer values. LEAVE clears only
; slots owned by that scope. M4 will emit these for parsed control blocks.
pp_enter:
    LD HL,(SCOPE_SP)
    LD DE,SCOPE_END
    OR A
    SBC HL,DE
    JP NC,m3_error_scope
    ADD HL,DE
    LD E,(IX+10)
    LD D,(IX+11)
    LD A,D
    OR E
    JP Z,m3_error_scope
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    LD (SCOPE_SP),HL
    PUSH HL
    LD DE,(SCOPE_HIGH_WATER)
    OR A
    SBC HL,DE
    POP HL
    JP C,m3_statement_done
    LD (SCOPE_HIGH_WATER),HL
    JP m3_statement_done
pp_leave:
    LD HL,(SCOPE_SP)
    LD DE,SCOPE_BASE
    OR A
    SBC HL,DE
    JP Z,m3_error_scope
    JP C,m3_error_scope
    ADD HL,DE
    DEC HL
    LD D,(HL)
    DEC HL
    LD E,(HL)
    LD (SCOPE_SP),HL
    LD (SCOPE_ID),DE
    LD HL,PAD_BASE
    LD BC,(PAD_COUNT)
m3_leave_scan:
    LD A,B
    OR C
    JP Z,m3_statement_done
    PUSH BC
    PUSH HL
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD HL,(SCOPE_ID)
    OR A
    SBC HL,DE
    POP HL
    PUSH HL
    JP NZ,m3_leave_next
    LD DE,4
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL resolve_sv
    LD B,SV_SIZE
    XOR A
m3_leave_zero:
    LD (HL),A
    INC HL
    DJNZ m3_leave_zero
m3_leave_next:
    POP HL
    LD DE,8
    ADD HL,DE
    POP BC
    DEC BC
    JP m3_leave_scan
m3_error_temp:
    LD A,E_TEMP
    LD HL,m3_msg_temp
    JP m2_fail
m3_error_scope:
    LD A,E_SCOPE
    LD HL,m3_msg_scope
    JP m2_fail
m3_error_divzero:
    LD A,E_DIVZERO
    LD HL,m3_msg_divzero
    JP m2_fail
m3_msg_runtime: DB "Z80 runtime error",0
m3_msg_type: DB "Z80 numeric type error",0
m3_msg_temp: DB "Z80 temporary capacity error",0
m3_msg_scope: DB "Z80 scope stack error",0
m3_msg_divzero: DB "Illegal division by zero",0
