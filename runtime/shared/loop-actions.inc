; Compiler actions carry nesting state in parser semantic frames, never in
; one global nesting slot. Temporary build scratch is used only in reductions.
m16_last:
    XOR A
    JP m16_control_leaf
m16_next:
    LD A,1
    JP m16_control_leaf
m16_redo:
    LD A,2
m16_control_leaf:
    LD (NODE_FLAGS),A
    CALL m3_token_line
    LD HL,0
    LD (NODE_OPERAND),HL
    LD A,OP_LOOP_CONTROL
    LD (NODE_KIND),A
    JP m3_leaf
m16_action_unless:
    CALL m4_action_if
    JP m16_invert_condition
m16_invert_condition:
    LD HL,(SEM_ROOT)
    CALL resolve_op
    INC HL
    SET 3,(HL)
    RET
m16_action_until:
    CALL m5_action_while
    CALL m16_invert_condition
    XOR A
    JP m16_wrap_while
m16_action_while:
    CALL m5_action_while
    XOR A
m16_wrap_while:
    LD (NODE_FLAGS),A
    LD HL,(SEM_FIRST)
    LD (NODE_OPERAND),HL
    LD A,OP_LOOP_ENTER
    LD (NODE_KIND),A
    CALL m3_make_node
    LD DE,(SEM_ROOT)
    LD (IX+6),E
    LD (IX+7),D
    LD DE,(SEM_LAST)
    LD (IX+14),E
    LD (IX+15),D
    LD DE,(SEM_FIRST)
    LD (IX+4),E
    LD (IX+5),D
    LD (SEM_FIRST),HL
    LD (SEM_ROOT),HL
    LD (SEM_SPARE),HL
    LD HL,(SEM_LAST)
    JP m16_set_exit
m16_set_exit:
    CALL resolve_op
    LD (HL),OP_LOOP_EXIT
    INC HL
    INC HL
    LD DE,pp_loop_exit
    LD (HL),E
    INC HL
    LD (HL),D
    RET
m16_post_parts:
    CALL m3_token_line
    LD HL,2
    LD DE,THEN_SEM
    CALL m4_rhs_copy
    LD HL,34
    LD DE,CONDITION_SEM
    CALL m4_rhs_copy
    LD HL,ELSE_SEM
    LD DE,ELSE_SEM+1
    LD BC,13
    LD (HL),0
    LDIR
    LD HL,(CONDITION_SEM+4)
    XOR A
    JP m15_context
m16_post_if:
    CALL m16_post_parts
    JP m4_build_if
m16_post_unless:
    CALL m16_post_if
    JP m16_invert_condition
m16_post_while:
    CALL m16_post_parts
    CALL m5_build_while
    LD A,2
    JP m16_wrap_while
m16_post_until:
    CALL m16_post_parts
    CALL m5_build_while
    CALL m16_invert_condition
    LD A,2
    JP m16_wrap_while
; The list is parsed in the enclosing scope before introducing `my $x`.
m16_header_my:
    LD HL,66
    LD DE,SEM_FIRST
    CALL m4_rhs_copy
    CALL m16_prepare_arguments
    CALL m3_compile_enter
    LD (LOOP_BUILD_SCOPE),HL
    LD IX,(RHS_PTR)
    LD L,(IX+34)
    LD H,(IX+35)
    LD (NAME_ID),HL
    CALL m3_declare_name
    JP m16_header_ready
m16_header_var:
    LD HL,50
    LD DE,SEM_FIRST
    CALL m4_rhs_copy
    CALL m16_prepare_arguments
    CALL m3_compile_enter
    LD (LOOP_BUILD_SCOPE),HL
    LD IX,(RHS_PTR)
    LD L,(IX+18)
    LD H,(IX+19)
    LD (NAME_ID),HL
    CALL m3_resolve_name
    JP m16_header_ready
m16_header_default:
    LD HL,34
    LD DE,SEM_FIRST
    CALL m4_rhs_copy
    CALL m16_prepare_arguments
m16_default_header:
    CALL m3_compile_enter
    LD (LOOP_BUILD_SCOPE),HL
    LD HL,m10_default_name
    LD (WORD_START),HL
    LD HL,1
    LD (NAME_LENGTH),HL
    XOR A
    LD (NAME_SIGIL),A
    CALL m3_intern_name
    LD (NAME_ID),HL
    CALL m3_resolve_name
m16_header_ready:
    LD (NODE_OPERAND),HL
    CALL m3_token_line
    LD A,1
    LD (NODE_FLAGS),A
    LD A,OP_LOOP_ENTER
    LD (NODE_KIND),A
    CALL m3_statement_node
    LD HL,(LOOP_BUILD_SCOPE)
    LD (SEM_VAR),HL
    RET
m16_action_for:
    CALL m3_compile_leave
    LD HL,2
    LD DE,CONDITION_SEM
    CALL m4_rhs_copy
    LD HL,18
    LD DE,THEN_SEM
    CALL m4_rhs_copy
    JP m16_build_for
m16_post_for:
    LD HL,2
    LD DE,THEN_SEM
    CALL m4_rhs_copy
    LD HL,34
    LD DE,SEM_FIRST
    CALL m4_rhs_copy
    CALL m16_prepare_arguments
    CALL m16_default_header
    CALL m3_compile_leave
    LD HL,SEM_FIRST
    LD DE,CONDITION_SEM
    LD BC,14
    LDIR
m16_build_for:
    LD HL,(CONDITION_SEM+8)
    LD (SEM_LINE),HL
    LD HL,(CONDITION_SEM+2)
    LD (LOOP_BUILD_ENTER),HL
    LD A,OP_ITER
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    LD HL,0
    LD (NODE_OPERAND),HL
    CALL m3_make_node
    LD (LOOP_BUILD_ITER),HL
    LD DE,(THEN_SEM)
    LD (IX+6),E
    LD (IX+7),D
    LD A,OP_LOOP_EXIT
    LD (NODE_KIND),A
    CALL m3_make_node
    LD (LOOP_BUILD_EXIT),HL
    LD DE,(LOOP_BUILD_ITER)
    LD HL,(THEN_SEM+2)
    CALL m2_link_next
    LD HL,(LOOP_BUILD_ENTER)
    CALL m2_link_next
    LD HL,(LOOP_BUILD_ENTER)
    CALL resolve_op
    LD DE,14
    ADD HL,DE
    LD DE,(LOOP_BUILD_ITER)
    LD (HL),E
    INC HL
    LD (HL),D
    LD HL,(LOOP_BUILD_ITER)
    LD DE,(LOOP_BUILD_EXIT)
    CALL m2_link_next
    ; ENTER owns list and body tree roots, separate from the cyclic next links.
    LD HL,(LOOP_BUILD_ENTER)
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
    LD DE,(LOOP_BUILD_EXIT)
    CALL m2_link_sibling
    LD HL,CONDITION_SEM
    CALL m3_copy_sem
    LD HL,(LOOP_BUILD_ENTER)
    LD (SEM_ROOT),HL
    LD (SEM_SPARE),HL
    LD HL,(LOOP_BUILD_EXIT)
    LD (SEM_LAST),HL
    RET
; A bare block is a one-iteration control target; branch/sub blocks are not.
m16_action_bare:
    CALL m3_action_first
    LD A,OP_LOOP_EXIT
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    LD HL,0
    LD (NODE_OPERAND),HL
    CALL m3_make_node
    LD (LOOP_BUILD_EXIT),HL
    EX DE,HL
    LD HL,(SEM_LAST)
    CALL m2_link_next
    LD HL,(LOOP_BUILD_EXIT)
    LD (NODE_OPERAND),HL
    LD A,4
    LD (NODE_FLAGS),A
    LD A,OP_LOOP_ENTER
    LD (NODE_KIND),A
    CALL m3_make_node
    LD DE,(SEM_FIRST)
    LD (IX+4),E
    LD (IX+5),D
    LD DE,(SEM_ROOT)
    LD (IX+6),E
    LD (IX+7),D
    LD DE,(LOOP_BUILD_EXIT)
    LD (IX+14),E
    LD (IX+15),D
    PUSH HL
    LD HL,(SEM_ROOT)
    CALL m2_link_sibling
    POP HL
    LD (SEM_FIRST),HL
    LD (SEM_ROOT),HL
    LD (SEM_SPARE),HL
    LD HL,(LOOP_BUILD_EXIT)
    LD (SEM_LAST),HL
    RET

m16_tail_loop:
    INC HL
    BIT 2,(HL)
    RET Z
    LD DE,5
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    JP m11_mark_tail_block

m16_prepare_arguments:
    LD A,1
    LD (LOOP_BUILD_KIND),A
    JP m16_prepare_arguments_common
