; Builtin fixed arguments are scalar expressions; comma within parentheses is
; still a scalar comma expression. Keep argument roots as siblings, not LIST.
m19_action_scalar_arg:
    CALL m3_action_first
    LD HL,(SEM_ROOT)
    LD (SEM_SPARE),HL
    LD DE,1
    LD (SEM_COUNT),DE
    LD B,0
    JP m14_context
m19_action_args_two:
    CALL m3_action_first
    LD HL,1
    LD (SEM_COUNT),HL
    LD HL,(SEM_ROOT)
    LD (SEM_SPARE),HL
    JR m19_action_args_append
m19_action_args_more:
    CALL m3_action_first
m19_action_args_append:
    CALL m3_third_right
m19_append_args:
    LD HL,(SEM_LAST)
    LD DE,(RIGHT_SEM)
    CALL m2_link_next
    LD HL,(SEM_SPARE)
    LD DE,(RIGHT_SEM+4)
    CALL m2_link_sibling
    LD HL,(RIGHT_SEM+4)
    LD (SEM_SPARE),HL
    LD HL,(RIGHT_SEM+2)
    LD (SEM_LAST),HL
    LD HL,(SEM_COUNT)
    INC HL
    LD (SEM_COUNT),HL
    RET
m19_action_join_args:
    CALL m3_action_first
    CALL m3_third_right
    LD HL,(RIGHT_SEM+4)
    LD B,64
    CALL m14_context
    JR m19_append_args
m19_action_length:
    CALL m3_action_second
    LD HL,(SEM_ROOT)
    CALL resolve_op
    LD A,(HL)
    CP OP_LIST
    JP Z,m2_error_syntax
    LD HL,(SEM_ROOT)
    LD B,0
    CALL m14_context
    LD A,OP_LENGTH
    JP m18_unary
m19_action_length_default:
    ; Same $_ lookup as print's default, without emitting PRINT.
    CALL m2_clear_sem
    LD HL,m10_default_name
    LD (WORD_START),HL
    LD HL,1
    LD (NAME_LENGTH),HL
    XOR A
    LD (NAME_SIGIL),A
    CALL m3_intern_name
    LD (NAME_ID),HL
    CALL m3_resolve_name
    LD (NODE_OPERAND),HL
    CALL m3_variable_kind
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    CALL m3_leaf
    LD A,OP_LENGTH
    JP m18_unary
m19_action_index_call:
    CALL m3_third_right
    CALL m3_load_right
    JR m19_index_build
m19_action_index:
    CALL m3_action_second
m19_index_build:
    LD HL,(SEM_COUNT)
    LD DE,4
    OR A
    SBC HL,DE
    JP NC,m2_error_syntax
    LD A,OP_INDEX
    JR m19_fixed_build
m19_action_substr_call:
    CALL m3_third_right
    CALL m3_load_right
    JR m19_substr_build
m19_action_substr:
    CALL m3_action_second
m19_substr_build:
    LD HL,(SEM_COUNT)
    LD DE,5
    OR A
    SBC HL,DE
    JP NC,m2_error_syntax
    INC HL
    LD A,H
    OR L
    JR NZ,m19_substr_read
    ; Only the first argument of the four-argument form is writable.
    CALL m18_vivify_target
m19_substr_read:
    LD A,OP_SUBSTR
m19_fixed_build:
    LD (NODE_KIND),A
    LD HL,(SEM_COUNT)
    LD (NODE_OPERAND),HL
    XOR A
    LD (NODE_FLAGS),A
    JP m3_statement_node
m19_action_join_call:
    CALL m3_third_right
    CALL m3_load_right
    JR m19_join_build
m19_action_join:
    CALL m3_action_second
m19_join_build:
    CALL m14_prepend_mark
    LD A,OP_STRING_JOIN
    JP m18_unary

; Both explicit lvalues and argument aliases preserve the first scalar target.
m19_lvalue_substr:
    CALL m19_mark_substr
    JP Z,m13_error_lvalue
    JP m14_lvalue_done
m19_argument_substr:
    CALL m19_mark_substr
    JP m15_argument_done
m19_mark_substr:
    PUSH HL
    LD DE,10
    ADD HL,DE
    LD A,(HL)
    CP 4
    POP HL
    RET Z
    INC HL
    SET 0,(HL)
    LD DE,5
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL m15_argument_tree
    OR 1
    RET

; Perl rejects a constant source at compile time for direct substr assignment.
; References and argument/iterator aliases instead check readonly at the write.
m19_check_assignment:
    PUSH HL
    CALL resolve_op
    LD A,(HL)
    CP OP_SUBSTR
    JR NZ,m19_check_done
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL resolve_op
    LD A,(HL)
    CP OP_CONST
    JP Z,m13_error_lvalue
m19_check_done:
    POP HL
    RET
