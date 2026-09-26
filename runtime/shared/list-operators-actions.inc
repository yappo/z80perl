; List operators own a block fragment and a separately evaluated list.
m20_action_map:
    XOR A
    JP m20_block_action
m20_action_grep:
    LD A,1
    JP m20_block_action
m20_action_sort_block:
    LD A,2
m20_block_action:
    LD (LIST_BUILD_MODE),A
    LD HL,18
    LD DE,LIST_BODY_SEM
    CALL m4_rhs_copy
    LD HL,34
    LD DE,SEM_FIRST
    CALL m4_rhs_copy
    JP m20_build
m20_action_sort:
    LD A,2
    LD (LIST_BUILD_MODE),A
    LD HL,LIST_BODY_SEM
    LD DE,LIST_BODY_SEM+1
    LD BC,13
    LD (HL),0
    LDIR
    CALL m3_action_second
    LD HL,(SEM_ROOT)
    CALL resolve_op
    LD A,(HL)
    CP OP_LIST
    JP NZ,m20_build
    LD DE,6
    ADD HL,DE
    LD A,(HL)
    INC HL
    OR (HL)
    JP Z,m2_error_syntax
m20_build:
    CALL m16_prepare_arguments
    LD A,(LIST_BUILD_MODE)
    CP 2
    JP NZ,m20_body_ready
    LD HL,(LIST_BODY_SEM)
    LD A,H
    OR L
    JP Z,m20_body_ready
    CALL resolve_op
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL resolve_op
    LD A,(HL)
    CP OP_LEAVE
    JP NZ,m20_body_ready
    LD HL,0
    LD (LIST_BODY_SEM),HL
    LD (LIST_BODY_SEM+2),HL
m20_body_ready:
    LD A,(LIST_BUILD_MODE)
    OR A
    LD A,0
    JP NZ,m20_tail_scalar
    LD A,3
m20_tail_scalar:
    LD (LIST_TAIL_CONTEXT),A
    LD HL,(LIST_BODY_SEM+4)
    LD A,H
    OR L
    CALL NZ,m20_mark_tail_block
    LD HL,m10_default_name
    LD A,(LIST_BUILD_MODE)
    CP 2
    JP NZ,m20_name_a_ready
    LD HL,m20_name_a
m20_name_a_ready:
    CALL m20_global_name
    LD (LIST_BUILD_BIND),HL
    LD HL,0
    LD A,(LIST_BUILD_MODE)
    CP 2
    JP NZ,m20_name_b_ready
    LD HL,m20_name_b
    CALL m20_global_name
m20_name_b_ready:
    LD (LIST_BUILD_BIND_B),HL
    CALL m3_token_line
    LD A,OP_LIST_ENTER
    LD (NODE_KIND),A
    LD A,(LIST_BUILD_MODE)
    LD (NODE_FLAGS),A
    LD HL,(LIST_BUILD_BIND)
    LD (NODE_OPERAND),HL
    CALL m3_statement_node
    LD HL,(SEM_ROOT)
    LD (LOOP_BUILD_ENTER),HL
    LD DE,(LIST_BUILD_BIND_B)
    LD (IX+14),E
    LD (IX+15),D
    LD A,OP_LIST_STEP
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    CALL m3_make_node
    LD (LOOP_BUILD_ITER),HL
    LD DE,(LIST_BODY_SEM)
    LD (IX+6),E
    LD (IX+7),D
    LD HL,(LIST_BODY_SEM+2)
    LD A,H
    OR L
    JP Z,m20_no_body_link
    LD DE,(LOOP_BUILD_ITER)
    CALL m2_link_next
m20_no_body_link:
    LD HL,(LOOP_BUILD_ENTER)
    LD DE,(LOOP_BUILD_ITER)
    CALL m2_link_next
    LD HL,(SEM_ROOT)
    CALL resolve_op
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    LD DE,(LOOP_BUILD_ITER)
    CALL m2_link_sibling
    LD HL,(LOOP_BUILD_ITER)
    LD (SEM_LAST),HL
    RET
m20_global_name:
    LD (WORD_START),HL
    LD HL,1
    LD (NAME_LENGTH),HL
    XOR A
    LD (NAME_SIGIL),A
    CALL m3_intern_name
    LD (NAME_ID),HL
    JP m3_resolve_global
m20_name_a: DB "a"
m20_name_b: DB "b"
m20_context_flag:
    INC HL
    RES 4,(HL)
    LD A,C
    CP 1
    JP NZ,m20_context_not_void
    SET 4,(HL)
m20_context_not_void:
    DEC HL
    JP m15_context_flag
m20_tail_warn:
    INC HL
    SET 5,(HL)
    RET
m20_tail_unspecified:
    SET 4,(HL)
    RET
; This milestone supports BLOCK LIST, not Perl's ambiguous hash-expression
; spelling. A leading semicolon explicitly selects a block in both parsers.
m20_check_block_brace:
    PUSH AF
    CP TOK_MAP
    JP Z,m20_check_brace
    CP TOK_GREP
    JP Z,m20_check_brace
    CP TOK_SORT
    JP NZ,m20_brace_done
m20_check_brace:
    LD HL,(LEX_LINE)
    PUSH HL
    LD HL,(LEX_PTR)
    PUSH HL
    CALL m2_take
    CALL m11_skip_trivia
    LD B,A
    POP HL
    LD (LEX_PTR),HL
    POP HL
    LD (LEX_LINE),HL
    LD A,B
    CP 123
    JP Z,m2_error_unsupported
    CP 125
    JP Z,m2_error_syntax
m20_brace_done:
    POP AF
    RET
