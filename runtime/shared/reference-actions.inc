; Reference formation owns a stable SV ID, never a vector cell address.
m18_action_refgen:
    CALL m3_action_second
    LD HL,(SEM_ROOT)
    CALL m14_lvalue
    LD A,OP_REFGEN
    JR m18_unary
m18_action_ref:
    CALL m3_action_second
    LD A,OP_REF
    JR m18_unary
m18_action_deref_sv:
    CALL m3_action_second
    LD A,OP_RV2SV
    JR m18_deref
m18_action_deref_av:
    CALL m3_action_second
    LD A,OP_RV2AV
    JR m18_deref
m18_action_deref_hv:
    CALL m3_action_second
    LD A,OP_RV2HV
m18_deref:
    PUSH AF
    CALL m18_vivify_target
    POP AF
m18_unary:
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    LD HL,0
    LD (NODE_OPERAND),HL
    JP m3_statement_node
; Values that can hold an autovivified RV must be evaluated as storage.
m18_vivify_target:
    LD HL,(SEM_ROOT)
    CALL resolve_op
    LD A,(HL)
    CP OP_SUBSTR
    JP Z,m14_scalar_lvalue
    CP OP_PADSV
    JP Z,m14_scalar_lvalue
    CP OP_GVSV
    JP Z,m14_scalar_lvalue
    CP OP_AELEM
    JP Z,m14_scalar_lvalue
    CP OP_HELEM
    JP Z,m14_scalar_lvalue
    CP OP_AINDEX
    JP Z,m14_scalar_lvalue
    CP OP_HINDEX
    JP Z,m14_scalar_lvalue
    RET
m18_action_array_base:
    CALL m3_action_first
    LD A,OP_RV2AV
    CALL m18_deref
    JR m18_raw_root
m18_action_hash_base:
    CALL m3_action_first
    LD A,OP_RV2HV
    CALL m18_deref
m18_raw_root:
    LD HL,(SEM_ROOT)
    CALL resolve_op
    INC HL
    SET 0,(HL)
    RET
m18_action_aindex:
    LD A,OP_AINDEX
    JR m18_index
m18_action_hindex:
    LD A,OP_HINDEX
m18_index:
    PUSH AF
    CALL m3_action_first
    CALL m3_save_left
    CALL m3_second_right
    LD HL,(SEM_LAST)
    LD DE,(RIGHT_SEM)
    CALL m2_link_next
    LD HL,(SEM_ROOT)
    LD DE,(RIGHT_SEM+4)
    CALL m2_link_sibling
    LD HL,(RIGHT_SEM+2)
    LD (SEM_LAST),HL
    POP AF
    CALL m18_unary
    LD HL,(SEM_ROOT)
    CALL resolve_op
    INC HL
    SET 7,(HL)
    RET
m18_action_anon_av:
    LD A,OP_ANONAV
    JR m18_anon
m18_action_anon_hv:
    LD A,OP_ANONHV
m18_anon:
    PUSH AF
    CALL m3_action_second
    LD HL,(SEM_ROOT)
    LD A,H
    OR L
    CALL Z,m14_wrap_list
    LD HL,(SEM_ROOT)
    LD B,64
    CALL m14_context
    CALL m14_prepend_mark
    LD A,OP_FREEZE
    CALL m18_unary
    POP AF
    JP m18_unary
m18_action_coderef:
    CALL m3_token_line
    LD L,(IX+18)
    LD H,(IX+19)
    LD (NAME_ID),HL
    CALL m11_intern_function
    LD (NODE_OPERAND),HL
    LD A,OP_CODEREF
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    JP m3_leaf
m18_lvalue_deref:
    INC HL
    SET 0,(HL)
    JP m14_lvalue_done
