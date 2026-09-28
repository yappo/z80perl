; Fold scalar selection only when the selector and both possible results
; are constants. Dynamic branches retain their existing execution/OP tree.
fold_selection:
    LD HL,(THEN_SEM+4)
    CALL fold_const_operand
    RET NZ
    LD A,(EXPR_KIND)
    CP OP_SELECT
    JR NZ,fold_selection_condition
    LD HL,(ELSE_SEM+4)
    CALL fold_const_operand
    RET NZ
fold_selection_condition:
    LD HL,(CONDITION_SEM+4)
    CALL fold_const_operand
    RET NZ
    LD A,(EXPR_KIND)
    CP OP_DOR
    JR Z,fold_selection_left
    CALL sv_truth
    LD C,A
    LD A,(EXPR_KIND)
    CP OP_SELECT
    JR Z,fold_selection_ternary
    CP OP_AND
    LD A,C
    JR Z,fold_selection_and
    XOR 1
fold_selection_and:
    OR A
    JR Z,fold_selection_left
    LD HL,THEN_SEM
    JR fold_selection_copy
fold_selection_ternary:
    LD A,C
    OR A
    LD HL,THEN_SEM
    JR NZ,fold_selection_copy
    LD HL,ELSE_SEM
    JR fold_selection_copy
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
    JR NZ,fold_const_ready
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

; Old unit ID in HL; emit prototype warning before constant redefinition.
fold_prototype_warning:
    PUSH HL
    CALL m12_unit_address
    INC HL
    LD C,(HL)
    LD HL,(COMPILE_UNIT)
    CALL m12_unit_address
    INC HL
    LD A,(HL)
    XOR C
    AND 2
    JR Z,fold_prototype_done
    LD A,C
    PUSH AF
    LD HL,fold_msg_prototype
    CALL m2_write_message
    CALL fold_print_name
    POP AF
    BIT 1,A
    LD HL,fold_msg_proto_to_none
    JR NZ,fold_prototype_tail
    LD HL,fold_msg_proto_to_empty
fold_prototype_tail:
    CALL m2_write_message
    LD HL,(BLOCK_END_LINE)
    CALL fold_warning_location
fold_prototype_done:
    POP HL
    RET
fold_msg_prototype: DB "Prototype mismatch: sub main::",0
fold_msg_proto_to_none: DB " () vs none",0
fold_msg_proto_to_empty: DB ": none vs ()",0
