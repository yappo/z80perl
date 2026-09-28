; Unit flags: bit0 anonymous, bit1 empty prototype, bit2 constant body.
; During compilation unit+6 stores a constant SV ID. At boot it is replaced
; by the named CV address. Only already completed definitions are inlined.
fold_prototype:
    LD HL,(COMPILE_UNIT)
    CALL m12_unit_address
    INC HL
    SET 1,(HL)
    ; Publish the prototype before compiling its body (including recursion).
    LD HL,(RHS_PTR)
    LD DE,PARSER_FRAME-2
    OR A
    SBC HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL m11_function_address
    LD DE,6
    ADD HL,DE
    LD DE,(COMPILE_UNIT)
    JP m11_write_word
fold_action_sub:
    LD HL,66
    JP fold_sub_body_copy
fold_sub_body:
    LD HL,(COMPILE_UNIT)
    CALL m12_unit_address
    INC HL
    BIT 1,(HL)
    RET Z
    PUSH HL
    LD HL,(SUB_BODY_SEM)
    CALL resolve_op
    PUSH HL
    POP IX
    LD L,(IX+4)
    LD H,(IX+5)
fold_sub_scan:
    CALL resolve_op
    PUSH HL
    POP IX
    LD A,(IX+0)
    CP OP_CONST
    JR NZ,fold_sub_not_constant
    LD L,(IX+10)
    LD H,(IX+11)
    LD A,H
    OR L
    JR Z,fold_sub_not_constant
    LD (FOLD_LAST),HL
    LD L,(IX+4)
    LD H,(IX+5)
    CALL resolve_op
    PUSH HL
    POP IX
    LD A,(IX+0)
    CP OP_DISCARD
    JR NZ,fold_sub_not_constant
    LD L,(IX+4)
    LD H,(IX+5)
    PUSH HL
    CALL resolve_op
    LD A,(HL)
    CP OP_LEAVE
    POP HL
    JR NZ,fold_sub_scan
    LD HL,(FOLD_LAST)
    CALL resolve_sv
    LD DE,6
    ADD HL,DE
    ; A constant CV supplies a PADTMP-like value even for a boolean body.
    LD (HL),1
fold_sub_value_ready:
    POP HL
    SET 2,(HL)
    LD DE,5
    ADD HL,DE
    LD DE,(FOLD_LAST)
    JP m11_write_word
fold_sub_not_constant:
    POP HL
    RET
; Function ID -> unit address and prototype flags (A). No definition => A=0.
fold_function:
    CALL m11_function_address
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    LD A,H
    OR L
    RET Z
    CALL m12_unit_address
    INC HL
    LD A,(HL)
    RET
fold_named_call:
    LD HL,(ARG_FUNCTION)
    CALL fold_function
    OR A
    BIT 1,A
    RET Z
    PUSH AF
    PUSH HL
    LD HL,(SEM_FIRST)
    LD A,H
    OR L
    JP NZ,m2_error_syntax
    POP HL
    POP AF
    BIT 2,A
    RET Z
    LD DE,5
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (NODE_OPERAND),DE
    CALL m3_token_line
    XOR A
    LD (NODE_FLAGS),A
    LD A,OP_CONST
    LD (NODE_KIND),A
    CALL m3_leaf
    SCF
    RET
fold_bare_token:
    LD HL,(TOKEN_VALUE)
    LD (NAME_ID),HL
    CALL m11_intern_function
    CALL fold_function
    OR A
    BIT 1,A
    JP Z,m2_error_unsupported
    LD A,TOK_CONSTSUB
    JP m2_emit_raw
fold_bare_call:
    CALL m3_token_line
    LD L,(IX+2)
    LD H,(IX+3)
    LD (NAME_ID),HL
    CALL m11_intern_function
    LD (ARG_FUNCTION),HL
    JP fold_call_arguments

fold_warn_redefinition:
    LD HL,(SUB_DEF_ID)
    LD A,H
    OR L
    RET Z
    LD IX,(RHS_PTR)
    LD L,(IX+46)
    LD H,(IX+47)
    LD A,H
    OR L
    RET Z
    CALL fold_prototype_warning
    CALL fold_unit_constant
    RET Z
    LD (EXPR_LEFT_ID),DE
    LD HL,(COMPILE_UNIT)
    CALL fold_unit_constant
    JP Z,fold_redefined_warning
    LD (EXPR_RIGHT_ID),DE
    CALL m13_string_order
    LD A,C
    OR A
    RET Z
    JP fold_redefined_warning
fold_unit_constant:
    CALL m12_unit_address
    INC HL
    BIT 2,(HL)
    RET Z
    LD DE,5
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    OR 1
    RET
