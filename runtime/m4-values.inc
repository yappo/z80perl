; Return an IV boolean for numeric comparisons. Opposite signs are ordered
; before subtraction so signed overflow cannot reverse the ordering.
pp_compare:
    CALL m3_binary_numbers
    LD A,H
    XOR D
    BIT 7,A
    JR NZ,m4_compare_signs
    OR A
    SBC HL,DE
    JR Z,m4_compare_equal
    JR C,m4_compare_less
    JR m4_compare_greater
m4_compare_signs:
    BIT 7,H
    JR NZ,m4_compare_less
m4_compare_greater:
    LD C,2
    JR m4_compare_result
m4_compare_less:
    LD C,1
    JR m4_compare_result
m4_compare_equal:
    LD C,0
m4_compare_result:
    LD A,(IX+0)
    CP OP_NCMP
    JP Z,m13_threeway
    CP OP_SCMP
    JP Z,m13_threeway
    CP OP_SEQ
    JR C,m13_compare_kind_ready
    SUB OP_SEQ-OP_EQ
m13_compare_kind_ready:
    CP OP_EQ
    JR Z,m4_equal_result
    CP OP_NE
    JR Z,m4_not_equal_result
    CP OP_LT
    JR Z,m4_less_result
    CP OP_LE
    JR Z,m4_less_equal_result
    CP OP_GT
    JR Z,m4_greater_result
    LD A,C
    CP 1
    JR NZ,m4_compare_true
    JR m4_compare_false
m4_equal_result:
    LD A,C
    OR A
    JR Z,m4_compare_true
    JR m4_compare_false
m4_not_equal_result:
    LD A,C
    OR A
    JR NZ,m4_compare_true
    JR m4_compare_false
m4_less_result:
    LD A,C
    CP 1
    JR Z,m4_compare_true
    JR m4_compare_false
m4_less_equal_result:
    LD A,C
    CP 2
    JR NZ,m4_compare_true
    JR m4_compare_false
m4_greater_result:
    LD A,C
    CP 2
    JR Z,m4_compare_true
m4_compare_false:
    JP m11_push_false
m4_compare_true:
    LD DE,1
    LD C,128
    JP m11_push_boolean
pp_cond_expr:
    CALL pop_sv
    BIT 4,(IX+1)
    CALL NZ,m20_capture_one
    CALL m11_record_result
    PUSH HL
    CALL sv_truth
    POP HL
    PUSH AF
    CALL sv_release
    POP AF
    BIT 3,(IX+1)
    JR Z,m16_condition_ready
    XOR 1
m16_condition_ready:
    OR A
    JR Z,m4_branch_false
    LD L,(IX+4)
    LD H,(IX+5)
    JR m4_branch_cleanup
m4_branch_false:
    BIT 2,(IX+1)
    CALL NZ,m11_unspecified_result
    LD L,(IX+10)
    LD H,(IX+11)
m4_branch_cleanup:
    PUSH HL
    LD HL,(VALUE_SP)
    LD DE,(VALUE_FLOOR)
    OR A
    SBC HL,DE
    JP NZ,error_stack_remains
    POP HL
    RET
