m10_action_concat:
    LD A,OP_CONCAT
    JP m3_binary
m10_action_discard:
    CALL m3_action_first
    LD A,OP_DISCARD
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    LD HL,0
    LD (NODE_OPERAND),HL
    JP m3_statement_node
m10_action_print:
    CALL m3_action_second
    LD A,2
    LD (PRINT_FORM),A
    JP m10_print_build
m10_action_print_call:
    CALL m3_third_right
    CALL m3_load_right
    XOR A
    LD (PRINT_FORM),A
    JP m10_print_build
m10_action_print_empty:
    ; Empty RHS semantics were initialized by the parser.
    LD A,2
    LD (PRINT_FORM),A
m10_print_build:
    CALL m3_token_line
    LD HL,(SEM_COUNT)
    LD A,H
    OR L
    JP NZ,m10_print_arguments_ready
    ; $_ is a normal fallback global in this subset. Intern compiler bytes.
    LD HL,m10_default_name
    LD (WORD_START),HL
    LD HL,1
    LD (NAME_LENGTH),HL
    CALL m3_intern_name
    LD (NAME_ID),HL
    CALL m3_resolve_name
    LD (NODE_OPERAND),HL
    LD A,OP_GVSV
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    CALL m3_leaf
m10_print_arguments_ready:
    LD HL,(SEM_COUNT)
    LD (NODE_OPERAND),HL
    LD A,OP_PRINT
    LD (NODE_KIND),A
    LD A,(PRINT_FORM)
    LD (NODE_FLAGS),A
    JP m3_statement_node
m10_default_name: DB "_"
; Comparisons are condition-only in this subset. Bare print would absorb the
; comparison to its right in Perl. Reject that ambiguous subset boundary.
m10_action_compare:
    LD IX,(RHS_PTR)
    LD L,(IX+2)
    LD H,(IX+3)
    CALL m10_compare_fragment
    LD IX,(RHS_PTR)
    LD L,(IX+34)
    LD H,(IX+35)
    CALL m10_compare_fragment
    JP m4_action_compare
m10_compare_fragment:
    LD A,H
    OR L
    RET Z
    CALL resolve_op
    LD A,(HL)
    CP OP_PRINT
    JP NZ,m10_compare_next
    INC HL
    BIT 1,(HL)
    JP NZ,m2_error_unsupported
    DEC HL
m10_compare_next:
    LD DE,4
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    JP m10_compare_fragment
m10_action_quoted:
    CALL m3_action_second
    ; A single literal piece is already an immutable PV constant.
    LD HL,(SEM_COUNT)
    DEC HL
    LD A,H
    OR L
    JP NZ,m10_quoted_build
    LD HL,(SEM_ROOT)
    CALL resolve_op
    LD A,(HL)
    CP OP_CONST
    RET Z
m10_quoted_build:
    CALL m3_token_line
    LD HL,(SEM_COUNT)
    LD (NODE_OPERAND),HL
    LD A,OP_INTERPOLATE
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    JP m3_statement_node
m10_action_quote_parts:
    CALL m3_action_first
    CALL m3_second_right
    LD HL,(SEM_COUNT)
    LD A,H
    OR L
    JP Z,m3_load_right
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
    RET
