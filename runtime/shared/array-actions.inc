; Wrap current execution fragment in MARK ... OP_LIST.
m14_wrap_list:
    LD A,OP_LIST
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    LD HL,0
    LD (NODE_OPERAND),HL
    CALL m3_statement_node
m14_prepend_mark:
    LD HL,(SEM_ROOT)
    PUSH HL
    LD HL,(SEM_LAST)
    PUSH HL
    LD A,OP_MARK
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    CALL m3_make_node
    LD DE,(SEM_FIRST)
    CALL m2_link_next
    LD HL,(NEW_NODE)
    LD (SEM_FIRST),HL
    POP HL
    LD (SEM_LAST),HL
    POP HL
    LD (SEM_ROOT),HL
    RET
m14_action_comma:
    CALL m3_action_first
    CALL m3_third_right
    JR m14_combine_list
m14_combine_list:
    CALL m3_save_left
    LD HL,(SEM_ROOT)
    CALL resolve_op
    PUSH HL
    POP IX
    LD A,(HL)
    CP OP_LIST
    JR NZ,m14_combine_new
    LD A,(IX+10)
    OR (IX+11)
    JR NZ,m14_append_list
m14_combine_new:
    LD HL,(SEM_LAST)
    LD DE,(RIGHT_SEM)
    CALL m2_link_next
    LD HL,(SEM_ROOT)
    LD DE,(RIGHT_SEM+4)
    CALL m2_link_sibling
    LD HL,(RIGHT_SEM+2)
    LD (SEM_LAST),HL
    LD HL,(SEM_ROOT)
    LD A,1
    CALL m11_mark_call_context
    CALL m14_wrap_list
    JR m14_list_tail
; A comma-generated LIST caches its final child and execution tail. Extend
; that list in place: one MARK for the flat list, regardless of item count.
m14_append_list:
    LD L,(IX+14)
    LD H,(IX+15)
    LD DE,(RIGHT_SEM)
    CALL m2_link_next
    LD HL,(RIGHT_SEM+2)
    LD DE,(SEM_ROOT)
    CALL m2_link_next
    LD HL,(SEM_ROOT)
    CALL resolve_op
    LD DE,10
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    PUSH HL
    LD A,1
    CALL m11_mark_call_context
    POP HL
    LD DE,(RIGHT_SEM+4)
    CALL m2_link_sibling
m14_list_tail:
    LD HL,(SEM_ROOT)
    CALL resolve_op
    PUSH HL
    POP IX
    LD HL,(RIGHT_SEM+4)
    LD (IX+10),L
    LD (IX+11),H
    LD HL,(RIGHT_SEM+2)
    LD (IX+14),L
    LD (IX+15),H
    RET
m14_action_empty:
    CALL m2_clear_sem
    CALL m3_token_line
    JP m14_wrap_list
m14_action_scalar:
    CALL m3_action_second
    LD HL,(SEM_ROOT)
    LD B,0
    CALL m14_context
    LD A,OP_SCALAR
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    LD HL,0
    LD (NODE_OPERAND),HL
    JP m3_statement_node
m14_action_array:
    LD A,OP_AV
    JR m14_array_leaf
m14_action_last:
    LD A,OP_ALAST
m14_array_leaf:
    PUSH AF
    CALL m3_action_variable
    POP AF
    LD HL,(SEM_ROOT)
    JR m14_rekind
; HL OP id, A kind. Preserve flags, operand and tree edges.
m14_rekind:
    PUSH AF
    CALL resolve_op
    POP AF
    LD (HL),A
    PUSH HL
    INC HL
    INC HL
    EX DE,HL
    DEC A
    LD L,A
    LD H,0
    PUSH DE
    LD DE,m3_handlers
    CALL m2_table_word
    POP DE
    EX DE,HL
    LD (HL),E
    INC HL
    LD (HL),D
    POP HL
    RET
m14_action_element:
    CALL m3_third_right
    CALL m3_load_right
    CALL m3_token_line
    LD L,(IX+2)
    LD H,(IX+3)
    LD (NAME_ID),HL
    CALL m3_resolve_name
    LD (NODE_OPERAND),HL
    LD A,OP_AELEM
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    JP m3_statement_node
; Convert a tree into writable targets. No scalar values are confused with IDs.
m14_lvalue:
    PUSH HL
    CALL resolve_op
    LD A,(HL)
    CP OP_SUBSTR
    JP Z,m19_lvalue_substr
    CP OP_RV2SV
    JP Z,m18_lvalue_deref
    CP OP_RV2AV
    JP Z,m18_lvalue_deref
    CP OP_RV2HV
    JP Z,m18_lvalue_deref
    CP OP_AINDEX
    JR Z,m14_lvalue_element
    CP OP_HINDEX
    JR Z,m14_lvalue_element
    CP OP_PADSV
    JR Z,m14_lvalue_scalar
    CP OP_GVSV
    JR Z,m14_lvalue_scalar
    CP OP_HV
    JP Z,m17_lvalue_hash
    CP OP_HVREF
    JR Z,m14_lvalue_done
    CP OP_HELEM
    JR Z,m14_lvalue_element
    CP OP_AV
    JR Z,m14_lvalue_array
    CP OP_AVREF
    JR Z,m14_lvalue_done
    CP OP_DECLARE
    JR Z,m14_lvalue_done
    CP OP_AELEM
    JR Z,m14_lvalue_element
    CP OP_LIST
    JP NZ,m13_error_lvalue
    INC HL
    SET 6,(HL)
    LD DE,5
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
m14_lvalue_children:
    LD A,H
    OR L
    JR Z,m14_lvalue_done
    CALL m14_lvalue
    CALL m11_sibling_id
    JR m14_lvalue_children
m14_lvalue_done:
    POP HL
    RET
m14_lvalue_scalar:
    POP HL
    PUSH HL
    LD A,OP_LVALUE
    CALL m14_rekind
    JR m14_lvalue_done
m14_lvalue_array:
    POP HL
    PUSH HL
    LD A,OP_AVREF
    CALL m14_rekind
    JR m14_lvalue_done
m14_lvalue_element:
    INC HL
    SET 0,(HL)
    JR m14_lvalue_done
m14_save_left:
    LD HL,SEM_FIRST
    LD DE,LIST_LEFT
    LD BC,14
    LDIR
    RET
m14_save_right:
    LD HL,SEM_FIRST
    LD DE,LIST_RIGHT
    LD BC,14
    LDIR
    RET
m14_action_assign:
    CALL m3_action_first
    LD HL,(SEM_ROOT)
    CALL resolve_op
    LD A,(HL)
    CP OP_RV2AV
    JR Z,m14_action_list_assign
    CP OP_RV2HV
    JR Z,m14_action_list_assign
    CP OP_HV
    JR Z,m14_action_list_assign
    CP OP_HVREF
    JR Z,m14_action_list_assign
    CP OP_LIST
    JR Z,m14_action_list_assign
    CP OP_AV
    JR Z,m14_action_list_assign
    CP OP_AVREF
    JR Z,m14_action_list_assign
    LD HL,(SEM_ROOT)
    CALL m19_check_assignment
    CALL m14_lvalue
    CALL m14_save_left
    CALL m3_third_right
    CALL m3_load_right
    CALL m14_save_right
    ; right first, then index/lvalue evaluation, then store.
    LD HL,(SEM_LAST)
    LD DE,(LIST_LEFT)
    CALL m2_link_next
    LD HL,(SEM_ROOT)
    LD DE,(LIST_LEFT+4)
    CALL m2_link_sibling
    LD HL,(LIST_LEFT+2)
    LD (SEM_LAST),HL
    LD A,OP_STORE
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    JP m3_statement_node
m14_action_list_assign:
    CALL m14_save_left
    CALL m3_third_right
    CALL m3_load_right
    JR m14_build_list_assign
; LIST_LEFT=targets, SEM=RHS. Snapshot values before evaluating targets.
m14_build_list_assign:
    LD HL,(SEM_ROOT)
    LD B,64
    CALL m14_context
    CALL m14_prepend_mark
    LD A,OP_FREEZE
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    CALL m3_statement_node
    CALL m14_save_right
    LD HL,LIST_LEFT
    CALL m3_copy_sem
    LD HL,(SEM_ROOT)
    CALL m14_lvalue
    CALL m14_prepend_mark
    CALL m14_save_left
    LD HL,(LIST_RIGHT+2)
    LD DE,(SEM_FIRST)
    CALL m2_link_next
    LD HL,(LIST_RIGHT+4)
    LD DE,(SEM_ROOT)
    CALL m2_link_sibling
    LD HL,(LIST_RIGHT)
    LD (SEM_FIRST),HL
    LD HL,(LIST_RIGHT+4)
    LD (SEM_ROOT),HL
    LD A,OP_LASSIGN
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    JP m3_statement_node
m14_action_my_array:
    CALL m3_token_line
    LD L,(IX+18)
    LD H,(IX+19)
    LD (NAME_ID),HL
    CALL m3_declare_name
    LD (NODE_OPERAND),HL
    CALL m14_pending
    LD A,OP_AVREF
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
m14_pending:
    LD HL,(BIND_ID)
    LD DE,257
    OR A
    SBC HL,DE
    LD DE,PAD_BASE+6
    CALL m3_sv_address
    LD (HL),2
    RET
m14_action_my_item:
    CALL m3_token_line
    LD L,(IX+2)
    LD H,(IX+3)
    LD (NAME_ID),HL
    JR m14_my_item
m14_my_item:
    CALL m3_declare_name
    LD (NODE_OPERAND),HL
    CALL m14_pending
    LD A,OP_DECLARE
    LD (NODE_KIND),A
    LD A,4
    LD (NODE_FLAGS),A
    JP m3_leaf
m14_action_my_more:
    CALL m3_action_first
    CALL m14_save_left
    CALL m3_token_line
    LD L,(IX+34)
    LD H,(IX+35)
    LD (NAME_ID),HL
    CALL m14_my_item
    LD HL,SEM_FIRST
    LD DE,RIGHT_SEM
    LD BC,14
    LDIR
    LD HL,LIST_LEFT
    CALL m3_copy_sem
    JP m14_combine_list
m14_action_my_list:
    CALL m3_third_right
    CALL m3_load_right
    LD HL,(SEM_ROOT)
    CALL resolve_op
    LD A,(HL)
    CP OP_LIST
    RET Z
    JP m14_wrap_list
m14_action_aadd:
    LD A,OP_ADD
    JR m14_compound
m14_action_asub:
    LD A,OP_SUBTRACT
    JR m14_compound
m14_action_amul:
    LD A,OP_MULTIPLY
    JR m14_compound
m14_action_adiv:
    LD A,OP_DIVIDE
    JR m14_compound
m14_action_acat:
    LD A,OP_CONCAT
m14_compound:
    LD (EXPR_KIND),A
    CALL m3_action_first
    CALL m14_scalar_lvalue
    LD A,OP_DUP
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    CALL m3_statement_node
    CALL m14_save_left
    CALL m3_third_right
    CALL m3_load_right
    LD HL,(LIST_LEFT+2)
    LD DE,(SEM_FIRST)
    CALL m2_link_next
    LD HL,(LIST_LEFT+4)
    LD DE,(SEM_ROOT)
    CALL m2_link_sibling
    LD HL,(LIST_LEFT)
    LD (SEM_FIRST),HL
    LD HL,(LIST_LEFT+4)
    LD (SEM_ROOT),HL
    LD A,(EXPR_KIND)
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    CALL m3_statement_node
    LD A,OP_STORE
    LD (NODE_KIND),A
    LD A,1
    LD (NODE_FLAGS),A
    JP m3_statement_node
m14_scalar_lvalue:
    LD HL,(SEM_ROOT)
    CALL resolve_op
    LD A,(HL)
    CP OP_SUBSTR
    JR Z,m14_scalar_lvalue_ok
    CP OP_RV2SV
    JR Z,m14_scalar_lvalue_ok
    CP OP_AINDEX
    JR Z,m14_scalar_lvalue_ok
    CP OP_HINDEX
    JR Z,m14_scalar_lvalue_ok
    CP OP_PADSV
    JR Z,m14_scalar_lvalue_ok
    CP OP_GVSV
    JR Z,m14_scalar_lvalue_ok
    CP OP_HELEM
    JR Z,m14_scalar_lvalue_ok
    CP OP_AELEM
    JP NZ,m13_error_lvalue
m14_scalar_lvalue_ok:
    LD HL,(SEM_ROOT)
    JP m14_lvalue
m14_action_preinc:
    LD A,OP_INC
    JR m14_preupdate
m14_action_predec:
    LD A,OP_DEC
m14_preupdate:
    LD (EXPR_KIND),A
    CALL m3_action_second
    LD A,12
    JR m14_update
m14_action_postinc:
    LD A,OP_INC
    JR m14_postupdate
m14_action_postdec:
    LD A,OP_DEC
m14_postupdate:
    LD (EXPR_KIND),A
    CALL m3_action_first
    LD A,14
m14_update:
    LD (NODE_FLAGS),A
    CALL m14_scalar_lvalue
    LD A,(EXPR_KIND)
    LD (NODE_KIND),A
    JP m3_statement_node
; push/unshift: RHS in list context; evaluate array target after its values.
m14_action_push:
    XOR A
    JR m14_push_bare
m14_action_unshift:
    LD A,1
m14_push_bare:
    LD (LIST_MODE),A
    LD HL,18
    LD DE,LIST_LEFT
    CALL m4_rhs_copy
    LD HL,50
    LD DE,SEM_FIRST
    CALL m4_rhs_copy
    JR m14_push_build
m14_action_push_call:
    XOR A
    JR m14_push_call
m14_action_unshift_call:
    LD A,1
m14_push_call:
    LD (LIST_MODE),A
    LD HL,34
    LD DE,LIST_LEFT
    CALL m4_rhs_copy
    LD HL,66
    LD DE,SEM_FIRST
    CALL m4_rhs_copy
    JR m14_push_build
m14_action_push_empty:
    CALL m3_action_second
    JR m14_push_empty
m14_action_push_empty_call:
    CALL m3_third_right
    CALL m3_load_right
m14_push_empty:
    CALL m14_save_left
    XOR A
    LD (LIST_MODE),A
    CALL m2_clear_sem
    CALL m14_wrap_list
m14_push_build:
    LD HL,(SEM_ROOT)
    LD B,64
    CALL m14_context
    CALL m14_prepend_mark
    CALL m14_save_right
    LD HL,(LIST_LEFT+4)
    CALL m14_lvalue
    LD HL,(SEM_LAST)
    LD DE,(LIST_LEFT)
    CALL m2_link_next
    LD HL,(SEM_ROOT)
    LD DE,(LIST_LEFT+4)
    CALL m2_link_sibling
    LD HL,(LIST_LEFT+2)
    LD (SEM_LAST),HL
    LD A,OP_APUSH
    LD (NODE_KIND),A
    LD A,(LIST_MODE)
    LD (NODE_FLAGS),A
    JP m3_statement_node
m14_action_pop:
    XOR A
    JR m14_pop_bare
m14_action_shift:
    LD A,1
m14_pop_bare:
    LD (LIST_MODE),A
    CALL m3_action_second
    JR m14_pop_build
m14_action_pop_call:
    XOR A
    JR m14_pop_call
m14_action_shift_call:
    LD A,1
m14_pop_call:
    LD (LIST_MODE),A
    CALL m3_third_right
    CALL m3_load_right
m14_pop_build:
    LD HL,(SEM_ROOT)
    CALL m14_lvalue
    LD A,OP_APOP
    LD (NODE_KIND),A
    LD A,(LIST_MODE)
    LD (NODE_FLAGS),A
    JP m3_statement_node
; Output owns a dynamic marked list (argument count is determined at runtime).
m14_output_build:
    LD A,(NODE_KIND)
    PUSH AF
    LD A,(NODE_FLAGS)
    PUSH AF
    LD HL,(SEM_ROOT)
    LD B,64
    CALL m14_context
    CALL m14_prepend_mark
    POP AF
    OR 16
    LD (NODE_FLAGS),A
    POP AF
    LD (NODE_KIND),A
    JP m3_statement_node
; Scalar comma evaluates preceding items in void context and its last in the
; caller's context. Call expressions still return one stack value before M15.
m14_mark_call_list:
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    POP AF
m14_mark_call_item:
    LD B,A
    LD A,H
    OR L
    RET Z
    LD A,B
    PUSH AF
    PUSH HL
    CALL m11_sibling_id
    LD A,H
    OR L
    POP HL
    POP AF
    JP Z,m11_mark_call_context
    PUSH AF
    PUSH HL
    LD A,1
    CALL m11_mark_call_context
    POP HL
    CALL m11_sibling_id
    POP AF
    JR m14_mark_call_item
m14_action_parent_assign:
    CALL m3_action_first
    LD HL,(SEM_ROOT)
    CALL resolve_op
    LD A,(HL)
    CP OP_LIST
    CALL NZ,m14_wrap_list
    JP m14_action_list_assign
