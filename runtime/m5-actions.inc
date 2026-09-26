; WHILE '(' condition ')' block: reuse the branch and scope handlers.
; Only execution links form a cycle. child/sibling remain an acyclic tree.
m5_action_while:
    LD HL,34
    LD DE,CONDITION_SEM
    CALL m4_rhs_copy
    LD HL,66
    LD DE,THEN_SEM
    CALL m4_rhs_copy
    CALL m3_token_line
m5_build_while:
    LD HL,(SEM_LINE)
    LD (BRANCH_LINE),HL
    LD HL,(CONDITION_SEM)
    CALL m4_set_lines
    LD A,4
    LD (NODE_FLAGS),A
    LD HL,0
    LD (NODE_OPERAND),HL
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
    ; LEAVE completes this iteration before re-reading the condition.
    LD HL,(THEN_SEM+2)
    LD DE,(CONDITION_SEM)
    CALL m2_link_next
    LD HL,(CONDITION_SEM+4)
    LD DE,(THEN_SEM+4)
    CALL m2_link_sibling
    LD HL,(THEN_SEM+4)
    LD DE,(JOIN_ID)
    CALL m2_link_sibling
    LD HL,(JOIN_ID)
    ; Shared finalizer sets false edge and fragment first/last/root/line.
    JP m4_false_edge
