; Semantic payload (14 bytes): first execution ID, last execution ID,
; tree root, count, line, unique variable binding (0=no refs), last argument root.
m3_action_first:
    LD HL,(RHS_PTR)
    INC HL
    INC HL
    JP m3_copy_sem
m3_action_second:
    LD HL,(RHS_PTR)
    LD DE,PARSER_FRAME+2
    ADD HL,DE
m3_copy_sem:
    LD DE,SEM_FIRST
    LD BC,14
    LDIR
    RET
m3_save_left:
    LD HL,SEM_FIRST
    LD DE,LEFT_SEM
    LD BC,14
    LDIR
    RET
m3_restore_left:
    LD HL,LEFT_SEM
    JP m3_copy_sem
m3_third_right:
    LD HL,(RHS_PTR)
    LD DE,PARSER_FRAME*2+2
    ADD HL,DE
    LD DE,RIGHT_SEM
    LD BC,14
    LDIR
    RET
m3_second_right:
    LD HL,(RHS_PTR)
    LD DE,PARSER_FRAME+2
    ADD HL,DE
    LD DE,RIGHT_SEM
    LD BC,14
    LDIR
    RET
m3_load_right:
    LD HL,RIGHT_SEM
    JP m3_copy_sem
m3_token_line:
    LD IX,(RHS_PTR)
    LD L,(IX+10)
    LD H,(IX+11)
    LD (SEM_LINE),HL
    LD (ERROR_LINE),HL
    RET
; Create a node with checked kind/handler and current semantic line.
m3_make_node:
    CALL m2_new_op
    LD (NEW_NODE),HL
    LD A,(NODE_KIND)
    LD (IX+0),A
    DEC A
    LD L,A
    LD H,0
    LD DE,m3_handlers
    CALL m2_table_word
    LD (IX+2),L
    LD (IX+3),H
    LD HL,(NODE_OPERAND)
    LD (IX+10),L
    LD (IX+11),H
    LD A,(NODE_FLAGS)
    LD (IX+1),A
    CALL m2_set_op_line
    LD HL,(NEW_NODE)
    RET
m3_leaf:
    CALL m3_make_node
    LD (SEM_FIRST),HL
    LD (SEM_LAST),HL
    LD (SEM_ROOT),HL
    LD (SEM_SPARE),HL
    LD HL,1
    LD (SEM_COUNT),HL
    RET
m3_action_const:
    CALL m3_token_line
    LD L,(IX+2)
    LD H,(IX+3)
    LD (NODE_OPERAND),HL
    XOR A
    LD (NODE_FLAGS),A
    LD A,OP_CONST
    LD (NODE_KIND),A
    JP m3_leaf
m3_action_variable:
    CALL m3_token_line
    LD L,(IX+2)
    LD H,(IX+3)
    LD (NAME_ID),HL
    CALL m3_resolve_name
    LD (SEM_VAR),HL
    LD (NODE_OPERAND),HL
    CALL m3_variable_kind
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    JP m3_leaf
m3_variable_kind:
    LD DE,385
    OR A
    SBC HL,DE
    LD A,OP_PADSV
    RET C
    LD A,OP_GVSV
    RET
m3_action_add:
    LD A,OP_ADD
    JP m3_binary
m3_action_subtract:
    LD A,OP_SUBTRACT
    JP m3_binary
m3_action_multiply:
    LD A,OP_MULTIPLY
    JP m3_binary
m3_action_divide:
    LD A,OP_DIVIDE
m3_binary:
    LD (NODE_KIND),A
    CALL m3_action_first
    CALL m3_save_left
    CALL m3_third_right
    ; Enforce one resolved binding per arithmetic expression, not one use.
    LD HL,(LEFT_SEM+10)
    LD DE,(RIGHT_SEM+10)
    LD A,H
    OR L
    JP Z,m3_binary_right_binding
    LD A,D
    OR E
    JP Z,m3_binary_binding_ok
    OR A
    SBC HL,DE
    JP NZ,m3_error_variables
    JP m3_binary_binding_ok
m3_binary_right_binding:
    LD (SEM_VAR),DE
m3_binary_binding_ok:
    LD HL,0
    LD (NODE_OPERAND),HL
    XOR A
    LD (NODE_FLAGS),A
    CALL m3_make_node
    LD HL,(LEFT_SEM+4)
    LD (IX+6),L
    LD (IX+7),H
    LD DE,(RIGHT_SEM+4)
    CALL m2_link_sibling
    LD HL,(LEFT_SEM+2)
    LD DE,(RIGHT_SEM)
    CALL m2_link_next
    LD HL,(RIGHT_SEM+2)
    LD DE,(NEW_NODE)
    CALL m2_link_next
    JP m3_expression_result
m3_action_positive:
    LD A,OP_POSITIVE
    JP m3_unary
m3_action_negate:
    LD A,OP_NEGATE
m3_unary:
    LD (NODE_KIND),A
    CALL m3_action_second
    CALL m3_token_line
    LD HL,0
    LD (NODE_OPERAND),HL
    XOR A
    LD (NODE_FLAGS),A
    CALL m3_make_node
    LD HL,(SEM_ROOT)
    LD (IX+6),L
    LD (IX+7),H
    LD HL,(SEM_LAST)
    LD DE,(NEW_NODE)
    CALL m2_link_next
m3_expression_result:
    LD HL,(NEW_NODE)
    LD (SEM_LAST),HL
    LD (SEM_ROOT),HL
    LD (SEM_SPARE),HL
    LD HL,1
    LD (SEM_COUNT),HL
    RET
m3_action_arguments:
    CALL m3_action_first
    CALL m3_third_right
    LD HL,(SEM_LAST)
    LD DE,(RIGHT_SEM)
    CALL m2_link_next
    LD HL,(SEM_SPARE)
    LD DE,(RIGHT_SEM+4)
    CALL m2_link_sibling
    LD HL,(RIGHT_SEM+2)
    LD (SEM_LAST),HL
    LD HL,(RIGHT_SEM+4)
    LD (SEM_SPARE),HL
    LD HL,(SEM_COUNT)
    INC HL
    LD (SEM_COUNT),HL
    LD HL,0
    LD (SEM_VAR),HL
    RET

m3_action_print:
    CALL m3_action_second
    CALL m3_token_line
    LD HL,(SEM_COUNT)
    LD (NODE_OPERAND),HL
    LD A,OP_PRINT
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    JP m3_statement_node
m3_action_my:
    CALL m3_third_right
    CALL m3_load_right
    CALL m3_token_line
    LD L,(IX+18)
    LD H,(IX+19)
    LD (NAME_ID),HL
    CALL m3_declare_name
    LD (NODE_OPERAND),HL
    LD HL,(SEM_FIRST)
    LD A,H
    OR L
    LD A,0
    JP Z,m3_my_flags
    INC A
m3_my_flags:
    LD (NODE_FLAGS),A
    LD A,OP_DECLARE
    LD (NODE_KIND),A
    JP m3_statement_node
m3_action_assign:
    CALL m3_third_right
    CALL m3_load_right
    CALL m3_token_line
    LD L,(IX+2)
    LD H,(IX+3)
    LD (NAME_ID),HL
    CALL m3_resolve_name
    LD (NODE_OPERAND),HL
    LD A,OP_SASSIGN
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    JP m3_statement_node
m3_action_preinc:
    LD A,OP_INC
    JP m3_update_second
m3_action_predec:
    LD A,OP_DEC
m3_update_second:
    LD (NODE_KIND),A
    CALL m3_token_line
    LD L,(IX+18)
    LD H,(IX+19)
    JP m3_update_name
m3_action_postinc:
    LD A,OP_INC
    JP m3_update_first
m3_action_postdec:
    LD A,OP_DEC
m3_update_first:
    LD (NODE_KIND),A
    CALL m3_token_line
    LD L,(IX+2)
    LD H,(IX+3)
m3_update_name:
    LD (NAME_ID),HL
    CALL m3_resolve_name
    LD (NODE_OPERAND),HL
    XOR A
    LD (NODE_FLAGS),A
m3_statement_node:
    CALL m3_make_node
    LD DE,(SEM_ROOT)
    LD (IX+6),E
    LD (IX+7),D
    LD HL,(SEM_FIRST)
    LD A,H
    OR L
    JP NZ,m3_statement_expression
    LD HL,(NEW_NODE)
    LD (SEM_FIRST),HL
    JP m3_statement_chain
m3_statement_expression:
    LD HL,(SEM_LAST)
    LD DE,(NEW_NODE)
    CALL m2_link_next
m3_statement_chain:
    LD HL,(LAST_PRINT)
    LD A,H
    OR L
    JP Z,m3_statement_first
    LD DE,(SEM_FIRST)
    CALL m2_link_next
    LD HL,(LAST_ROOT)
    LD DE,(NEW_NODE)
    CALL m2_link_sibling
    JP m3_statement_finish
m3_statement_first:
    LD HL,(SEM_FIRST)
    LD (IMAGE_ENTRY),HL
    LD HL,(NEW_NODE)
    LD (ROOT_PRINT),HL
m3_statement_finish:
    LD HL,(NEW_NODE)
    LD (LAST_PRINT),HL
    LD (LAST_ROOT),HL
    ; Runtime diagnostics use statement start, while tokens keep exact positions.
    LD HL,(SEM_FIRST)
m3_statement_lines:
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
    LD A,H
    OR L
    JP NZ,m3_statement_lines
    RET
