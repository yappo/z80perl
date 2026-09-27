; Fold scalar selection only when the selector and both possible results
; are constants. Dynamic branches retain their existing execution/OP tree.
fold_selection:
    LD HL,(THEN_SEM+4)
    CALL fold_const_operand
    RET NZ
    LD A,(EXPR_KIND)
    CP OP_SELECT
    JP NZ,fold_selection_condition
    LD HL,(ELSE_SEM+4)
    CALL fold_const_operand
    RET NZ
fold_selection_condition:
    LD HL,(CONDITION_SEM+4)
    CALL fold_const_operand
    RET NZ
    LD A,(EXPR_KIND)
    CP OP_DOR
    JP Z,fold_selection_left
    CALL sv_truth
    LD C,A
    LD A,(EXPR_KIND)
    CP OP_SELECT
    JP Z,fold_selection_ternary
    CP OP_AND
    LD A,C
    JP Z,fold_selection_and
    XOR 1
fold_selection_and:
    OR A
    JP Z,fold_selection_left
    LD HL,THEN_SEM
    JP fold_selection_copy
fold_selection_ternary:
    LD A,C
    OR A
    LD HL,THEN_SEM
    JP NZ,fold_selection_copy
    LD HL,ELSE_SEM
    JP fold_selection_copy
fold_selection_left:
    LD HL,CONDITION_SEM
fold_selection_copy:
    CALL m3_copy_sem
    SCF
    RET
fold_const_operand:
    CALL resolve_op
    PUSH HL
    POP IX
    LD A,(HL)
    CP OP_CONST
    RET NZ
    LD L,(IX+10)
    LD H,(IX+11)
    LD A,H
    OR L
    JP NZ,fold_const_ready
    INC A
    RET
fold_const_ready:
    XOR A
    RET

fold_save_previous:
    CALL m11_function_address
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (SEM_SPARE),DE
    RET
