; Simple statements return a fragment; sequence reductions compose fragments.
; M3 used one global list, which cannot represent nested block sequences.
m3_statement_chain:
    LD HL,(NEW_NODE)
    LD (SEM_LAST),HL
    LD (SEM_ROOT),HL
    LD (SEM_SPARE),HL
    LD HL,1
    LD (SEM_COUNT),HL
    LD HL,0
    LD (SEM_VAR),HL
    CALL fold_fragment
    LD HL,(SEM_FIRST)
    JR m4_set_lines
; HL is a not-yet-linked execution chain. Preserve statement start lines.
m4_set_lines:
    LD A,H
    OR L
    RET Z
    CALL resolve_op
    PUSH HL
    LD DE,12
    ADD HL,DE
    LD DE,(SEM_LINE)
    LD (HL),E
    INC HL
    LD (HL),D
    POP HL
    LD DE,4
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    JR m4_set_lines
m4_action_program:
    CALL m3_action_first
    LD HL,(SEM_FIRST)
    LD (IMAGE_ENTRY),HL
    LD HL,(SEM_ROOT)
    LD (ROOT_PRINT),HL
    RET
m4_action_sequence:
    CALL m3_action_first
    CALL m3_second_right
    LD HL,(SEM_FIRST)
    LD A,H
    OR L
    JP Z,m3_load_right
    LD HL,(RIGHT_SEM)
    LD A,H
    OR L
    RET Z
    EX DE,HL
    LD HL,(SEM_LAST)
    CALL m2_link_next
    LD HL,(SEM_SPARE)
    LD DE,(RIGHT_SEM+4)
    CALL m2_link_sibling
    LD HL,(RIGHT_SEM+2)
    LD (SEM_LAST),HL
    LD HL,(RIGHT_SEM+12)
    LD (SEM_SPARE),HL
    RET
m4_action_scope_enter:
    CALL m3_compile_enter
    LD (SEM_FIRST),HL
    LD HL,(RHS_PTR)
    LD DE,6
    OR A
    SBC HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (SEM_LINE),DE
    RET
; Copy one RHS semantic payload at byte offset HL into address DE.
m4_rhs_copy:
    LD BC,(RHS_PTR)
    ADD HL,BC
    LD BC,14
    LDIR
    RET
m4_action_block:
    LD HL,34
    LD DE,LEFT_SEM
    CALL m4_rhs_copy
    LD IX,(RHS_PTR)
    LD L,(IX+18)
    LD H,(IX+19)
    LD (BLOCK_SCOPE),HL
    LD L,(IX+58)
    LD H,(IX+59)
    LD (BLOCK_END_LINE),HL
    CALL m3_token_line
    CALL m3_compile_leave
    XOR A
    LD (NODE_FLAGS),A
    LD HL,(BLOCK_SCOPE)
    LD (NODE_OPERAND),HL
    LD A,OP_ENTER
    LD (NODE_KIND),A
    CALL m3_make_node
    LD (BLOCK_ENTER),HL
    LD A,OP_LEAVE
    LD (NODE_KIND),A
    LD HL,0
    LD (NODE_OPERAND),HL
    CALL m3_make_node
    LD (BLOCK_LEAVE),HL
    LD HL,(LEFT_SEM)
    LD A,H
    OR L
    JR Z,m4_empty_block
    LD HL,(LEFT_SEM+2)
    LD DE,(BLOCK_LEAVE)
    CALL m2_link_next
    LD HL,(LEFT_SEM+12)
    LD DE,(BLOCK_LEAVE)
    CALL m2_link_sibling
    LD HL,(BLOCK_ENTER)
    LD DE,(LEFT_SEM)
    CALL m2_link_next
    LD HL,(LEFT_SEM+4)
    JR m4_block_child
m4_empty_block:
    LD HL,(BLOCK_ENTER)
    LD DE,(BLOCK_LEAVE)
    CALL m2_link_next
    LD HL,(BLOCK_LEAVE)
m4_block_child:
    PUSH HL
    LD HL,(BLOCK_ENTER)
    CALL resolve_op
    LD DE,6
    ADD HL,DE
    POP DE
    LD (HL),E
    INC HL
    LD (HL),D
    LD HL,(BLOCK_ENTER)
    LD (SEM_FIRST),HL
    LD (SEM_ROOT),HL
    LD (SEM_SPARE),HL
    LD HL,(BLOCK_LEAVE)
    LD (SEM_LAST),HL
    RET
m4_action_eq:
    LD HL,OP_EQ
    JR m4_comparison_kind
m4_action_ne:
    LD HL,OP_NE
    JR m4_comparison_kind
m4_action_lt:
    LD HL,OP_LT
    JR m4_comparison_kind
m4_action_le:
    LD HL,OP_LE
    JR m4_comparison_kind
m4_action_gt:
    LD HL,OP_GT
    JR m4_comparison_kind
m4_action_ge:
    LD HL,OP_GE
m4_comparison_kind:
    LD (SEM_FIRST),HL
    RET
m4_action_compare:
    LD IX,(RHS_PTR)
    LD A,(IX+18)
    JP m3_binary
m4_action_signed_plus:
    XOR A
    JR m4_signed_constant
m4_action_signed_minus:
    LD A,1
m4_signed_constant:
    LD (NODE_FLAGS),A
    CALL m3_token_line
    LD L,(IX+18)
    LD H,(IX+19)
    LD (NODE_OPERAND),HL
    LD A,(NODE_FLAGS)
    OR A
    JR Z,m4_signed_ready
    CALL sv_number
    CALL m3_neg_hl
    PUSH HL
    LD HL,(NODE_OPERAND)
    CALL resolve_sv
    POP DE
    CALL m3_write_iv
m4_signed_ready:
    XOR A
    LD (NODE_FLAGS),A
    LD A,OP_CONST
    LD (NODE_KIND),A
    JP m3_leaf
; IF and ELSIF share the same six RHS fields. Each has an explicit join;
; a false edge enters its alternative, a true edge skips all alternatives.
m4_action_if:
    LD HL,34
    LD DE,CONDITION_SEM
    CALL m4_rhs_copy
    LD HL,66
    LD DE,THEN_SEM
    CALL m4_rhs_copy
    LD HL,82
    LD DE,ELSE_SEM
    CALL m4_rhs_copy
    CALL m3_token_line
m4_build_if:
    LD HL,(SEM_LINE)
    LD (BRANCH_LINE),HL
    LD HL,(CONDITION_SEM)
    CALL m4_set_lines
    LD HL,0
    LD (NODE_OPERAND),HL
    XOR A
    LD (NODE_FLAGS),A
    LD A,OP_COND_EXPR
    LD (NODE_KIND),A
    CALL m3_make_node
    LD (BRANCH_ID),HL
    LD DE,(CONDITION_SEM+4)
    LD (IX+6),E
    LD (IX+7),D
    LD A,OP_NULL
    LD (NODE_KIND),A
    CALL m3_make_node
    LD (JOIN_ID),HL
    LD HL,(CONDITION_SEM+2)
    LD DE,(BRANCH_ID)
    CALL m2_link_next
    LD HL,(BRANCH_ID)
    LD DE,(THEN_SEM)
    CALL m2_link_next
    LD HL,(THEN_SEM+2)
    LD DE,(JOIN_ID)
    CALL m2_link_next
    LD HL,(CONDITION_SEM+4)
    LD DE,(THEN_SEM+4)
    CALL m2_link_sibling
    LD HL,(ELSE_SEM)
    LD A,H
    OR L
    JR Z,m4_no_alternative
    LD HL,(ELSE_SEM+2)
    LD DE,(JOIN_ID)
    CALL m2_link_next
    LD HL,(THEN_SEM+4)
    LD DE,(ELSE_SEM+4)
    CALL m2_link_sibling
    LD HL,(ELSE_SEM+4)
    LD DE,(JOIN_ID)
    CALL m2_link_sibling
    LD HL,(ELSE_SEM)
    JR m4_false_edge
m4_no_alternative:
    LD HL,(THEN_SEM+4)
    LD DE,(JOIN_ID)
    CALL m2_link_sibling
    LD HL,(JOIN_ID)
m4_false_edge:
    PUSH HL
    LD HL,(BRANCH_ID)
    CALL resolve_op
    LD DE,10
    ADD HL,DE
    POP DE
    LD (HL),E
    INC HL
    LD (HL),D
    CALL m2_clear_sem
    LD HL,(CONDITION_SEM)
    LD (SEM_FIRST),HL
    LD HL,(JOIN_ID)
    LD (SEM_LAST),HL
    LD HL,(BRANCH_ID)
    LD (SEM_ROOT),HL
    LD (SEM_SPARE),HL
    LD HL,(BRANCH_LINE)
    LD (SEM_LINE),HL
    RET
