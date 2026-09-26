; Bare names are accepted only as a sub name or an explicit name() call.
m11_word_token:
    CALL m3_intern_name
    LD (TOKEN_VALUE),HL
    LD A,(SUB_EXPECT_NAME)
    OR A
    JP NZ,m11_word_ready
    CALL m11_skip_trivia
    CP 45
    JP Z,m11_word_ready
    CP 40
    JP NZ,m2_error_unsupported
m11_word_ready:
    XOR A
    LD (SUB_EXPECT_NAME),A
    LD A,TOK_IDENT
    JP m2_emit_raw
m11_sub_token:
    LD A,1
    LD (SUB_EXPECT_NAME),A
    LD A,TOK_SUB
    JP m2_emit_raw
m11_skip_trivia:
    CALL m10_skip_space
    CP 35
    RET NZ
m11_skip_comment:
    CALL m2_take
    RET C
    CP 10
    JP NZ,m11_skip_comment
    JP m11_skip_trivia
; NAME_ID -> function ID. Cached independently of global variables at name+6.
m11_intern_function:
    LD HL,(NAME_ID)
    CALL m3_name_address
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    DEC HL
    LD A,D
    OR E
    JP NZ,m11_function_existing
    PUSH HL
    LD HL,(FUNC_COUNT)
    LD DE,FUNC_CAPACITY
    OR A
    SBC HL,DE
    JP NC,m11_error_functions
    ADD HL,DE
    INC HL
    LD (FUNC_COUNT),HL
    POP DE
    EX DE,HL
    LD (HL),E
    INC HL
    LD (HL),D
    EX DE,HL
    PUSH HL
    CALL m11_function_address
    LD DE,(NAME_ID)
    LD (HL),E
    INC HL
    LD (HL),D
    POP HL
    RET
m11_function_existing:
    EX DE,HL
    RET
m11_action_sub_begin:
    LD HL,(RHS_PTR)
    LD DE,PARSER_FRAME-2
    OR A
    SBC HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (NAME_ID),DE
    CALL m11_intern_function
    LD (SEM_FIRST),HL
    LD HL,(COMPILE_UNIT)
    LD (SEM_ROOT),HL
    XOR A
    JP m12_new_unit
m11_action_sub:
    LD HL,50
    LD DE,SUB_BODY_SEM
    CALL m4_rhs_copy
    LD IX,(RHS_PTR)
    LD L,(IX+34)
    LD H,(IX+35)
    LD (SUB_DEF_ID),HL
    LD L,(IX+38)
    LD H,(IX+39)
    LD (SUB_PREVIOUS_UNIT),HL
m12_sub_finish:
    ; Only calls whose scalar result may be the sub result inherit context.
    LD HL,(SUB_BODY_SEM+4)
    CALL m11_mark_tail_block
    CALL m3_token_line
    LD A,OP_LEAVESUB
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    LD HL,0
    LD (NODE_OPERAND),HL
    CALL m3_make_node
    LD DE,(SUB_BODY_SEM+4)
    LD (IX+6),E
    LD (IX+7),D
    PUSH HL
    LD HL,(SUB_BODY_SEM+2)
    LD DE,(NEW_NODE)
    CALL m2_link_next
    POP DE
    LD (SUB_BODY_SEM+4),DE
    LD HL,(COMPILE_UNIT)
    CALL m12_unit_address
    INC HL
    INC HL
    LD DE,(SUB_BODY_SEM)
    CALL m11_write_word
    LD DE,(SUB_BODY_SEM+4)
    CALL m11_write_word
    LD HL,(SUB_DEF_ID)
    LD A,H
    OR L
    JP Z,m12_anon_finish
    CALL m11_function_address
    INC HL
    INC HL
    LD DE,(SUB_BODY_SEM)
    CALL m11_write_word
    LD DE,(SUB_BODY_SEM+4)
    CALL m11_write_word
    LD DE,(COMPILE_UNIT)
    CALL m11_write_word
    LD HL,(SUB_PREVIOUS_UNIT)
    LD (COMPILE_UNIT),HL
    JP m2_clear_sem
m12_anon_finish:
    LD HL,(COMPILE_UNIT)
    PUSH HL
    LD HL,(SUB_PREVIOUS_UNIT)
    LD (COMPILE_UNIT),HL
    CALL m2_clear_sem
    CALL m3_token_line
    POP HL
    LD (NODE_OPERAND),HL
    LD A,OP_ANONCODE
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    JP m3_leaf
m11_action_call:
    CALL m3_token_line
    LD L,(IX+2)
    LD H,(IX+3)
    LD (NAME_ID),HL
    CALL m11_intern_function
    LD (NODE_OPERAND),HL
    LD A,OP_ENTERSUB
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    JP m3_leaf
m11_action_discard:
    CALL m3_action_first
    LD HL,(SEM_ROOT)
    LD A,1
    CALL m11_mark_call_context
    JP m10_action_discard
m11_action_return:
    CALL m3_action_second
    LD HL,(SEM_ROOT)
    LD A,2
    CALL m11_mark_call_context
    LD A,1
    JP m11_return_build
m11_action_return_empty:
    CALL m2_clear_sem
    XOR A
m11_return_build:
    LD (NODE_FLAGS),A
    CALL m3_token_line
    LD A,OP_RETURN
    LD (NODE_KIND),A
    LD HL,0
    LD (NODE_OPERAND),HL
    JP m3_statement_node
; Mark a sole call with void(1) or inherited(2) context. Other expressions
; still evaluate scalar operands even when the expression result is discarded.
m11_mark_call_context:
    PUSH AF
    CALL resolve_op
    LD A,(HL)
    CP OP_LIST
    JP Z,m14_mark_call_list
    CP OP_AND
    JP Z,m13_mark_logic_context
    CP OP_OR
    JP Z,m13_mark_logic_context
    CP OP_DOR
    JP Z,m13_mark_logic_context
    CP OP_SELECT
    JP Z,m13_mark_select_context
    CP OP_CALLREF
    JP Z,m12_mark_call_found
    CP OP_ENTERSUB
    JP NZ,m11_mark_call_done
m12_mark_call_found:
    POP AF
    INC HL
    LD (HL),A
    RET
m11_mark_call_done:
    POP AF
    RET
; ENTER's child list ends with LEAVE. Find the final actual statement.
m11_mark_tail_block:
    CALL resolve_op
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    LD BC,0
m11_tail_siblings:
    LD A,H
    OR L
    JP Z,m11_tail_last
    PUSH HL
    CALL resolve_op
    LD A,(HL)
    CP OP_LEAVE
    JP Z,m11_tail_skip_leave
    POP BC
    PUSH BC
m11_tail_skip_leave:
    LD DE,8
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    POP HL
    EX DE,HL
    JP m11_tail_siblings
m11_tail_last:
    LD H,B
    LD L,C
m11_mark_tail:
    LD A,H
    OR L
    RET Z
    CALL resolve_op
    LD A,(HL)
    CP OP_DISCARD
    JP Z,m11_tail_expression
    CP OP_ENTER
    JP Z,m11_tail_enter_address
    CP OP_COND_EXPR
    RET NZ
    INC HL
    BIT 2,(HL)
    RET NZ
    ; condition child, then block, alternative or NULL are sibling roots.
    LD DE,5
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL m11_sibling_id
    PUSH HL
    CALL m11_sibling_id
    ; Stack now contains then block, HL is alternative.
    PUSH HL
    LD HL,0
    ADD HL,SP
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL m11_mark_tail_block
    POP HL
    POP DE
    JP m11_mark_tail
m11_tail_enter_address:
    ; Convert ENTER address back to ID to reuse block traversal.
    LD DE,OP_BASE
    OR A
    SBC HL,DE
    SRL H
    RR L
    SRL H
    RR L
    SRL H
    RR L
    SRL H
    RR L
    INC HL
    JP m11_mark_tail_block
m11_tail_expression:
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    LD A,2
    JP m11_mark_call_context
m11_sibling_id:
    CALL resolve_op
    LD DE,8
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    RET
m11_error_functions:
    LD A,E_FUNCTIONS
    LD HL,m11_msg_functions
    JP m2_fail
m11_error_capture:
    LD A,E_UNSUPPORTED
    LD HL,m11_msg_capture
    JP m2_fail
m11_msg_functions: DB "Z80 function capacity error",0
m11_msg_capture: DB "Z80 unsupported lexical capture",0
