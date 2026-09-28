m17_action_hash:
    LD A,OP_HV
    JP m14_array_leaf
m17_lvalue_hash:
    POP HL
    PUSH HL
    LD A,OP_HVREF
    CALL m14_rekind
    JP m14_lvalue_done
m17_action_element:
    CALL m14_action_element
    LD HL,(SEM_ROOT)
    LD A,OP_HELEM
    JP m14_rekind
m17_action_my_hash:
    CALL m3_token_line
    LD L,(IX+18)
    LD H,(IX+19)
    LD (NAME_ID),HL
    CALL m3_declare_name
    LD (NODE_OPERAND),HL
    CALL m14_pending
    LD A,OP_HVREF
    LD (NODE_KIND),A
    LD A,4
    LD (NODE_FLAGS),A
    CALL m3_leaf
    CALL m14_save_left
    CALL m3_third_right
    CALL m3_load_right
    LD HL,(SEM_FIRST)
    LD A,H
    OR L
    JP NZ,m14_build_list_assign
    CALL m14_wrap_list
    JP m14_build_list_assign
m17_action_keys:
    LD A,OP_KEYS
    JR m17_builtin
m17_action_values:
    LD A,OP_VALUES
m17_builtin:
    PUSH AF
    CALL m3_action_second
    POP AF
m17_rekind_root:
    PUSH AF
    LD HL,(SEM_ROOT)
    CALL resolve_op
    LD A,(HL)
    CP OP_RV2HV
    JR NZ,m18_hash_rekind
    LD DE,10
    ADD HL,DE
    POP AF
    SUB OP_HV
    SUB 2
    LD (HL),A
    RET
m18_hash_rekind:
    POP AF
    LD HL,(SEM_ROOT)
    JP m14_rekind
m17_action_keys_call:
    LD A,OP_KEYS
    JR m17_builtin_call
m17_action_values_call:
    LD A,OP_VALUES
m17_builtin_call:
    PUSH AF
    CALL m3_third_right
    CALL m3_load_right
    POP AF
    JR m17_rekind_root
m17_action_exists:
    LD A,OP_EXISTS
    JR m17_element_builtin
m17_action_delete:
    LD A,OP_DELETE
m17_element_builtin:
    PUSH AF
    CALL m3_action_second
    LD HL,(SEM_ROOT)
    CALL resolve_op
    LD A,(HL)
    CP OP_HINDEX
    JR NZ,m18_named_element_builtin
    POP AF
    ADD A,OP_REXISTS-OP_EXISTS
    JR m17_rekind_root
m18_named_element_builtin:
    CP OP_HELEM
    JP NZ,m13_error_lvalue
    POP AF
    JR m17_rekind_root
