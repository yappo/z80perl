; M13 expressions. Semantic fragments carry separate tree and execution links.
m13_table_check_byte:
    ADD HL,DE
    LD L,(HL)
    LD H,0
    LD A,L
    CP 255
    RET NZ
    DEC H
    RET
m13_not_token:
    LD A,TOK_NOT
    JP m2_emit_token
m13_and_token:
    CALL m2_take
    CALL m2_peek
    CP 38
    JP NZ,m2_error_unsupported
    CALL m2_take
    LD A,TOK_AND
    JP m2_emit_token
m13_or_token:
    CALL m2_take
    CALL m2_peek
    CP 124
    JP NZ,m2_error_unsupported
    CALL m2_take
    LD A,TOK_OR
    JP m2_emit_token
m13_question_token:
    CALL m2_take
    LD A,TOK_QUESTION
    JP m2_emit_token
m13_colon_token:
    CALL m2_take
    LD A,TOK_COLON
    JP m2_emit_token
m13_dor_token:
    CALL m2_take
    LD A,TOK_DOR
    JP m2_emit_token
m13_ncmp_token:
    CALL m2_take
    LD A,TOK_NCMP
    JP m2_emit_token
m13_aadd_token:
    CALL m2_take
    LD A,TOK_AADD
    JP m2_emit_token
m13_asub_token:
    CALL m2_take
    LD A,TOK_ASUB
    JP m2_emit_token
m13_amul_token:
    CALL m2_take
    LD A,TOK_AMUL
    JP m2_emit_token
m13_adiv_token:
    CALL m2_take
    LD A,TOK_ADIV
    JP m2_emit_token
m13_acat_token:
    CALL m2_take
    LD A,TOK_ACAT
    JP m2_emit_token
m13_action_undef:
    CALL m3_token_line
    LD HL,0
    LD (NODE_OPERAND),HL
    XOR A
    LD (NODE_FLAGS),A
    LD A,OP_CONST
    LD (NODE_KIND),A
    JP m3_leaf
m13_action_not:
    LD A,OP_NOT
    JP m3_unary
m13_action_defined:
    LD A,OP_DEFINED
    JP m3_unary
m13_action_eq:
    LD A,OP_EQ
    JP m3_binary
m13_action_ne:
    LD A,OP_NE
    JP m3_binary
m13_action_lt:
    LD A,OP_LT
    JP m3_binary
m13_action_le:
    LD A,OP_LE
    JP m3_binary
m13_action_gt:
    LD A,OP_GT
    JP m3_binary
m13_action_ge:
    LD A,OP_GE
    JP m3_binary
m13_action_ncmp:
    LD A,OP_NCMP
    JP m3_binary
m13_action_seq:
    LD A,OP_SEQ
    JP m3_binary
m13_action_sne:
    LD A,OP_SNE
    JP m3_binary
m13_action_slt:
    LD A,OP_SLT
    JP m3_binary
m13_action_sle:
    LD A,OP_SLE
    JP m3_binary
m13_action_sgt:
    LD A,OP_SGT
    JP m3_binary
m13_action_sge:
    LD A,OP_SGE
    JP m3_binary
m13_action_scmp:
    LD A,OP_SCMP
    JP m3_binary

; The binding is resolved in the left fragment before parsing the RHS.
; Only a scalar variable (with optional parentheses) is an M13 lvalue.
m13_lvalue:
    LD HL,(SEM_ROOT)
    CALL resolve_op
    LD A,(HL)
    CP OP_PADSV
    JP Z,m13_lvalue_found
    CP OP_GVSV
    JP NZ,m13_error_lvalue
m13_lvalue_found:
    LD DE,10
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (EXPR_BIND),DE
    RET
m13_action_my:
    CALL m3_action_my
    LD HL,(SEM_ROOT)
    CALL resolve_op
    INC HL
    SET 2,(HL)
    LD HL,(BIND_ID)
    LD DE,257
    OR A
    SBC HL,DE
    LD DE,PAD_BASE
    CALL m3_sv_address
    LD DE,6
    ADD HL,DE
    LD (HL),2
    RET
m13_action_assign:
    CALL m3_action_first
    CALL m13_lvalue
    LD HL,(SEM_ROOT)
    LD (EXPR_LEFT_ID),HL
    CALL m3_third_right
    CALL m3_load_right
    LD HL,(EXPR_BIND)
    LD (NODE_OPERAND),HL
    LD A,4
    LD (NODE_FLAGS),A
    LD A,OP_SASSIGN
    LD (NODE_KIND),A
    CALL m13_rewrite_lvalue
    LD HL,(SEM_ROOT)
    LD (IX+6),L
    LD (IX+7),H
    LD HL,(SEM_LAST)
    LD DE,(NEW_NODE)
    CALL m2_link_next
    JP m3_statement_chain
m13_assign_result:
    LD HL,(EXPR_BIND)
    LD (NODE_OPERAND),HL
    LD A,4
    LD (NODE_FLAGS),A
    LD A,OP_SASSIGN
    LD (NODE_KIND),A
    JP m3_statement_node
m13_action_aadd:
    LD A,OP_ADD
    JP m13_compound
m13_action_asub:
    LD A,OP_SUBTRACT
    JP m13_compound
m13_action_amul:
    LD A,OP_MULTIPLY
    JP m13_compound
m13_action_adiv:
    LD A,OP_DIVIDE
    JP m13_compound
m13_action_acat:
    LD A,OP_CONCAT
m13_compound:
    LD (EXPR_KIND),A
    CALL m3_action_first
    CALL m13_lvalue
    LD A,(EXPR_KIND)
    CALL m3_binary
    JP m13_assign_result
m13_action_preinc:
    LD A,OP_INC
    JP m13_pre_update
m13_action_predec:
    LD A,OP_DEC
m13_pre_update:
    LD (EXPR_KIND),A
    CALL m3_action_second
    LD A,4
    JP m13_update
m13_action_postinc:
    LD A,OP_INC
    JP m13_post_update
m13_action_postdec:
    LD A,OP_DEC
m13_post_update:
    LD (EXPR_KIND),A
    CALL m3_action_first
    LD A,6
m13_update:
    LD (NODE_FLAGS),A
    CALL m13_lvalue
    LD HL,(SEM_ROOT)
    LD (EXPR_LEFT_ID),HL
    LD HL,(EXPR_BIND)
    LD (NODE_OPERAND),HL
    LD A,(EXPR_KIND)
    LD (NODE_KIND),A
    CALL m13_rewrite_lvalue
    JP m3_statement_chain

; Reuse the scalar lookup leaf as the updating OP: its binding is already
; resolved, and an assignment does not need to execute a redundant read.
m13_rewrite_lvalue:
    LD HL,(EXPR_LEFT_ID)
    LD (NEW_NODE),HL
    CALL resolve_op
    PUSH HL
    POP IX
    LD A,(NODE_KIND)
    LD (IX+0),A
    DEC A
    LD L,A
    LD H,0
    LD DE,m3_handlers
    CALL m2_table_word
    LD (IX+2),L
    LD (IX+3),H
    LD A,(NODE_FLAGS)
    LD (IX+1),A
    LD HL,(NODE_OPERAND)
    LD (IX+10),L
    LD (IX+11),H
    RET

; A branch and a no-stack-effect join delimit each result-producing fragment.
m13_action_and:
    LD A,OP_AND
    JP m13_short
m13_action_or:
    LD A,OP_OR
    JP m13_short
m13_action_dor:
    LD A,OP_DOR
m13_short:
    LD (EXPR_KIND),A
    LD HL,2
    LD DE,CONDITION_SEM
    CALL m4_rhs_copy
    LD HL,34
    LD DE,THEN_SEM
    CALL m4_rhs_copy
    CALL m13_branch_nodes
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
    LD DE,(JOIN_ID)
    JP m13_branch_finish
m13_action_select:
    LD A,OP_SELECT
    LD (EXPR_KIND),A
    LD HL,2
    LD DE,CONDITION_SEM
    CALL m4_rhs_copy
    LD HL,34
    LD DE,THEN_SEM
    CALL m4_rhs_copy
    LD HL,66
    LD DE,ELSE_SEM
    CALL m4_rhs_copy
    CALL m13_branch_nodes
    LD HL,(CONDITION_SEM+2)
    LD DE,(BRANCH_ID)
    CALL m2_link_next
    LD HL,(BRANCH_ID)
    LD DE,(THEN_SEM)
    CALL m2_link_next
    LD HL,(THEN_SEM+2)
    LD DE,(JOIN_ID)
    CALL m2_link_next
    LD HL,(ELSE_SEM+2)
    LD DE,(JOIN_ID)
    CALL m2_link_next
    LD HL,(CONDITION_SEM+4)
    LD DE,(THEN_SEM+4)
    CALL m2_link_sibling
    LD HL,(THEN_SEM+4)
    LD DE,(ELSE_SEM+4)
    CALL m2_link_sibling
    LD DE,(ELSE_SEM)
m13_branch_finish:
    PUSH DE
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
    LD HL,(CONDITION_SEM+8)
    LD (SEM_LINE),HL
    LD HL,1
    LD (SEM_COUNT),HL
    RET
m13_branch_nodes:
    CALL m3_token_line
    LD A,(EXPR_KIND)
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    LD HL,0
    LD (NODE_OPERAND),HL
    CALL m3_make_node
    LD (BRANCH_ID),HL
    LD DE,(CONDITION_SEM+4)
    LD (IX+6),E
    LD (IX+7),D
    LD A,OP_JOIN
    LD (NODE_KIND),A
    CALL m3_make_node
    LD (JOIN_ID),HL
    RET

; Conditional my needs a scope covering the condition and its blocks; deferred.
m13_action_condition:
    CALL m3_action_first
    LD HL,(SEM_ROOT)
    JP m13_check_condition_tree
m13_check_condition_tree:
    LD A,H
    OR L
    RET Z
    CALL resolve_op
    LD A,(HL)
    CP OP_DECLARE
    JP Z,m2_error_unsupported
    PUSH HL
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL m13_check_condition_tree
    POP HL
    LD DE,8
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    JP m13_check_condition_tree
m13_error_lvalue:
    LD A,E_UNSUPPORTED
    LD HL,m13_msg_lvalue
    JP m2_fail
m13_msg_lvalue: DB "Z80 unsupported assignment target",0

m13_diag_token:
    PUSH AF
    CALL m11_skip_trivia
    CP 40
    JP Z,m2_error_syntax
    POP AF
    JP m2_emit_raw

m13_defined_token:
    CALL m11_skip_trivia
    CP 40
    LD A,TOK_DEFINED
    JP NZ,m2_emit_raw
    LD A,TOK_DEFINEDP
    JP m2_emit_raw

; Perl introduces lexical declarations only after the complete statement.
; Do not introduce pending lexicals of an enclosing compilation unit while
; compiling statements inside a nested anonymous subroutine.
m13_action_simple_done:
    CALL m3_action_first
    LD HL,PAD_BASE+6
    LD BC,(PAD_COUNT)
m13_intro_scan:
    LD A,B
    OR C
    RET Z
    LD A,(HL)
    CP 2
    JP NZ,m13_intro_next
    INC HL
    LD A,(COMPILE_UNIT)
    CP (HL)
    DEC HL
    JP NZ,m13_intro_next
    LD (HL),1
m13_intro_next:
    LD DE,8
    ADD HL,DE
    DEC BC
    JP m13_intro_scan

; m11_mark_call_context pushed AF; HL is the branch OP address.
; Conditions always need scalar; only selected result expressions inherit.
m13_mark_logic_context:
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL m11_sibling_id
    POP AF
    JP m11_mark_call_context
m13_mark_select_context:
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL m11_sibling_id
    POP AF
    PUSH AF
    PUSH HL
    CALL m11_mark_call_context
    POP HL
    CALL m11_sibling_id
    POP AF
    JP m11_mark_call_context
