; M15 compilation uses ordinary OP trees. No argument values live on the host.
m15_argument_name:
    LD HL,(NAME_ID)
    CALL m3_name_address
    PUSH HL
    LD DE,7
    ADD HL,DE
    LD A,(HL)
    DEC A
    POP HL
    JR NZ,m15_not_argument
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD A,(HL)
    DEC A
    JR NZ,m15_not_argument
    INC HL
    LD A,(HL)
    OR A
    JR NZ,m15_not_argument
    LD A,(DE)
    CP 95
    JR NZ,m15_not_argument
    LD HL,ARG_BINDING
    LD (BIND_ID),HL
    SCF
    RET
m15_not_argument:
    OR A
    RET
m15_action_wantarray:
    CALL m3_token_line
    LD A,OP_WANTARRAY
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    LD HL,0
    LD (NODE_OPERAND),HL
    JP m3_leaf
m15_action_pop:
    XOR A
    JR m15_default_pop
m15_action_shift:
    LD A,1
m15_default_pop:
    LD (LIST_MODE),A
    LD HL,(COMPILE_UNIT)
    LD A,H
    OR L
    JP Z,m2_error_unsupported
    LD HL,ARG_BINDING
    LD (NODE_OPERAND),HL
    LD A,OP_AVREF
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    CALL m3_leaf
    JP m14_pop_build
m15_action_call:
    CALL m3_token_line
    LD L,(IX+2)
    LD H,(IX+3)
    LD (NAME_ID),HL
    CALL m11_intern_function
    LD (ARG_FUNCTION),HL
    CALL m3_third_right
    CALL m3_load_right
fold_call_arguments:
    CALL fold_named_call
    RET C
    CALL m15_prepare_arguments
    CALL m3_token_line
    LD HL,(ARG_FUNCTION)
    LD (NODE_OPERAND),HL
    LD A,OP_ENTERSUB
m15_call_node:
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    JP m3_statement_node
m15_prepare_arguments:
    XOR A
    LD (LOOP_BUILD_KIND),A
m16_prepare_arguments_common:
    LD HL,(SEM_ROOT)
    LD A,H
    OR L
    CALL Z,m14_wrap_list
    LD HL,(SEM_ROOT)
    LD A,3
    CALL m15_context
    LD HL,(SEM_ROOT)
    CALL m15_argument_tree
    JP m14_prepend_mark
m15_action_refcall:
    CALL m3_action_first
    JR m15_build_refcall
m15_action_callback:
    CALL m11_action_call
    ; callback->(...) first calls callback() in scalar context.
    CALL m14_prepend_mark
m15_build_refcall:
    LD HL,SEM_FIRST
    LD DE,ARG_SEM
    LD BC,14
    LDIR
    LD HL,50
    LD DE,SEM_FIRST
    CALL m4_rhs_copy
    CALL m15_prepare_arguments
    LD HL,(ARG_SEM+2)
    LD DE,(SEM_FIRST)
    CALL m2_link_next
    LD HL,(ARG_SEM+4)
    LD DE,(SEM_ROOT)
    CALL m2_link_sibling
    LD HL,(ARG_SEM)
    LD (SEM_FIRST),HL
    LD HL,(ARG_SEM+4)
    LD (SEM_ROOT),HL
    CALL m3_token_line
    LD A,OP_CALLREF
    JR m15_call_node
; Only returned lvalues alias: arithmetic operands remain ordinary rvalues.
m15_argument_tree:
    LD A,H
    OR L
    RET Z
    PUSH HL
    CALL resolve_op
    LD A,(HL)
    CP OP_SUBSTR
    JP Z,m19_argument_substr
    CP OP_PADSV
    JR Z,m15_argument_scalar
    CP OP_GVSV
    JR Z,m15_argument_scalar
    CP OP_RV2SV
    JR Z,m15_argument_done
    CP OP_RV2AV
    JR Z,m15_argument_array
    CP OP_RV2HV
    JR Z,m15_argument_array
    CP OP_AINDEX
    JR Z,m15_argument_array
    CP OP_HINDEX
    JR Z,m15_argument_array
    CP OP_HV
    JR Z,m15_argument_array
    CP OP_VALUES
    JR Z,m15_argument_array
    CP OP_HELEM
    JR Z,m15_argument_array
    CP OP_AV
    JR Z,m15_argument_array
    CP OP_AELEM
    JR Z,m15_argument_array
    CP OP_LIST
    JR Z,m15_argument_children
    CP OP_AND
    JR Z,m15_argument_right
    CP OP_OR
    JR Z,m15_argument_right
    CP OP_DOR
    JR Z,m15_argument_right
    CP OP_SELECT
    JR Z,m15_argument_branches
m15_argument_done:
    POP HL
    RET
m15_argument_scalar:
    POP HL
    PUSH HL
    LD A,OP_LVALUE
    CALL m14_rekind
    JR m15_argument_done
m15_argument_array:
    LD A,(LOOP_BUILD_KIND)
    OR A
    JR Z,m16_argument_deferred
    LD A,(HL)
    CP OP_AINDEX
    JR Z,m17_argument_element
    CP OP_HINDEX
    JR Z,m17_argument_element
    CP OP_HELEM
    JR Z,m17_argument_element
    CP OP_AELEM
    JR NZ,m16_argument_deferred
m17_argument_element:
    INC HL
    SET 0,(HL)
    RES 1,(HL)
    JR m15_argument_done
m16_argument_deferred:
    INC HL
    SET 1,(HL)
    JR m15_argument_done
m15_argument_children:
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
m15_argument_walk:
    LD A,H
    OR L
    JR Z,m15_argument_done
    CALL m15_argument_tree
    CALL m11_sibling_id
    JR m15_argument_walk
m15_argument_right:
    CALL m14_context_right
    CALL m15_argument_tree
    JR m15_argument_done
m15_argument_branches:
    CALL m14_context_right
    JR m15_argument_walk
; A=scalar(0), void(1), inherited(2), list(3), inherited-list-or-void(4).
; Arrays/LIST carry bit5 for dynamic context, bit6 for static list.
m15_context:
    PUSH BC
    PUSH HL
    LD C,A
    LD A,H
    OR L
    JR Z,m15_context_done
    CALL resolve_op
    LD A,(HL)
    CP OP_ENTERSUB
    JR Z,m15_context_call
    CP OP_CALLREF
    JR Z,m15_context_call
    CP OP_LIST_ENTER
    JP Z,m20_context_flag
    CP OP_LIST
    JR Z,m15_context_list
    CP OP_RV2AV
    JR Z,m15_context_flag
    CP OP_RV2HV
    JR Z,m15_context_flag
    CP OP_HV
    JR Z,m15_context_flag
    CP OP_KEYS
    JR Z,m15_context_flag
    CP OP_VALUES
    JR Z,m15_context_flag
    CP OP_AV
    JR Z,m15_context_flag
    CP OP_LASSIGN
    JR Z,m15_context_flag
    CP OP_AND
    JR Z,m15_context_right
    CP OP_OR
    JR Z,m15_context_right
    CP OP_DOR
    JR Z,m15_context_right
    CP OP_SELECT
    JR Z,m15_context_branches
m15_context_done:
    POP HL
    POP BC
    RET
m15_context_call:
    INC HL
    LD (HL),C
    JR m15_context_done
m15_set_context_flag:
    INC HL
    LD A,(HL)
    AND 159
    LD B,A
    LD A,C
    CP 3
    LD A,64
    JR Z,m15_set_flag
    LD A,C
    CP 2
    LD A,32
    JR Z,m15_set_flag
    LD A,C
    CP 4
    LD A,32
    JR Z,m15_set_flag
    XOR A
m15_set_flag:
    OR B
    LD (HL),A
    DEC HL
    RET
m15_context_flag:
    CALL m15_set_context_flag
    JR m15_context_done
m15_context_list:
    CALL m15_set_context_flag
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
m15_context_items:
    LD A,H
    OR L
    JR Z,m15_context_done
    PUSH HL
    CALL m11_sibling_id
    LD A,H
    OR L
    POP HL
    LD A,C
    JR Z,m15_context_item
    CP 3
    JR Z,m15_context_item
    CP 2
    LD A,2
    JR Z,m15_context_item
    LD A,C
    CP 4
    JR Z,m15_context_item
    LD A,1
m15_context_item:
    CALL m15_context
    CALL m11_sibling_id
    JR m15_context_items
m15_context_right:
    CALL m14_context_right
    LD A,C
    CALL m15_context
    JR m15_context_done
m15_context_branches:
    CALL m14_context_right
m15_context_branch_loop:
    LD A,H
    OR L
    JR Z,m15_context_done
    LD A,C
    CALL m15_context
    CALL m11_sibling_id
    JR m15_context_branch_loop
m14_context_right:
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    JP m11_sibling_id
; Legacy helper labels used by the shared expression traversal.
m12_mark_call_found:
    POP AF
    INC HL
    LD (HL),A
    RET
m11_mark_call_done:
    POP AF
    RET

; A marker is needed only where a tail expression can produce zero/many values.
; Scalar statements retain the one-value DISCARD contract and avoid extra OPs.
m15_build_discard:
    XOR A
    LD (LIST_MODE),A
    LD A,(COMPILE_UNIT)
    OR A
    JP Z,m10_action_discard
    LD HL,(SEM_ROOT)
    CALL resolve_op
    LD A,(HL)
    CP OP_LIST_ENTER
    JR Z,m15_mark_discard
    CP OP_RV2AV
    JR Z,m15_mark_discard
    CP OP_RV2HV
    JR Z,m15_mark_discard
    CP OP_HV
    JR Z,m15_mark_discard
    CP OP_KEYS
    JR Z,m15_mark_discard
    CP OP_VALUES
    JR Z,m15_mark_discard
    CP OP_AV
    JR Z,m15_mark_discard
    CP OP_LIST
    JR Z,m15_mark_discard
    CP OP_LASSIGN
    JR Z,m15_mark_discard
    CP OP_ENTERSUB
    JR Z,m15_mark_discard
    CP OP_CALLREF
    JR Z,m15_mark_discard
    CP OP_SELECT
    JR Z,m15_mark_discard
    CP OP_AND
    JR Z,m15_mark_discard
    CP OP_OR
    JR Z,m15_mark_discard
    CP OP_DOR
    JP NZ,m10_action_discard
m15_mark_discard:
    CALL m14_prepend_mark
    LD A,2
    LD (LIST_MODE),A
    JP m10_action_discard
