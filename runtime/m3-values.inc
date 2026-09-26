m3_statement_done:
    LD HL,(VALUE_SP)
    LD DE,(VALUE_FLOOR)
    OR A
    SBC HL,DE
    JP NZ,error_stack_remains
    JP op_next
pop_sv:
    LD HL,(VALUE_SP)
    LD DE,(VALUE_FLOOR)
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
    CP SV_RV
    JP Z,m3_truth_true
    CP SV_CODE
    JP Z,m3_truth_true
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
    BIT 0,(HL)
    JP NZ,print_argument
    DEC HL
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

; Runtime binding slots own one SV, independently of compile-time name IDs.
m3_target:
    LD L,(IX+10)
    LD H,(IX+11)
m3_target_id:
    CALL binding_slot
    PUSH HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD A,D
    OR E
    JP NZ,m9_target_existing
    CALL sv_alloc
    EX DE,HL
m9_target_existing:
    POP HL
    LD (HL),E
    INC HL
    LD (HL),D
    EX DE,HL
    LD (ASSIGN_TARGET),HL
    JP resolve_sv

pp_declare:
    CALL m3_target
    CALL pv_release_value
    LD B,6
    XOR A
m12_declare_clear:
    LD (HL),A
    INC HL
    DJNZ m12_declare_clear
    BIT 0,(IX+1)
    JP Z,m11_assignment_result
pp_sassign:
    CALL m3_target
    PUSH HL
    CALL pop_sv
    PUSH HL
    CALL resolve_sv
    CALL pv_retain_value
    POP BC
    POP DE
    PUSH BC
    EX DE,HL
    CALL pv_release_value
    EX DE,HL
    ; Copy the six value bytes only. Never copy the reference count.
    LD BC,6
    LDIR
    POP HL
    CALL sv_release
    JP m11_assignment_result

pp_inc:
    CALL m14_update_target
    CALL m11_before_update
    LD HL,(ASSIGN_TARGET)
    CALL sv_number
    INC HL
    JP m3_store_update
pp_dec:
    CALL m14_update_target
    CALL m11_before_update
    LD HL,(ASSIGN_TARGET)
    CALL sv_number
    DEC HL
m3_store_update:
    PUSH HL
    LD HL,(ASSIGN_TARGET)
    CALL resolve_sv
    POP DE
    CALL m3_write_iv
    JP m11_update_result
; HL=SV address, DE=integer. Preserve the owner count at +6.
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
    RET
; Allocation returns one owned reference, transferred to the value stack.
m3_push_number:
    PUSH HL
    CALL sv_alloc
    PUSH HL
    CALL resolve_sv
    POP BC
    POP DE
    PUSH BC
    CALL m3_write_iv
    POP HL
    CALL push_owned_sv
    JP op_next
; pop transfers stack ownership; read it, then release before allocating results.
m9_pop_number:
    CALL pop_sv
    PUSH HL
    CALL sv_number
    EX DE,HL
    POP HL
    CALL sv_release
    EX DE,HL
    RET
m3_binary_numbers:
    CALL m9_pop_number
    LD (ARITH_RIGHT),HL
    CALL m9_pop_number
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
    CALL m9_pop_number
    JP m3_push_number
pp_negate:
    CALL m9_pop_number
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

; LEAVE detaches pad owners in this scope. Other owners keep the SV alive.
pp_enter:
    CALL m20_block_start
    CALL m11_block_result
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
    LD (HL),0
    INC HL
    LD D,(HL)
    LD (HL),0
    EX DE,HL
    CALL sv_release
m3_leave_next:
    POP HL
    LD DE,8
    ADD HL,DE
    POP BC
    DEC BC
    JP m3_leave_scan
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
m3_msg_scope: DB "Z80 scope stack error",0
m3_msg_divzero: DB "Illegal division by zero",0
