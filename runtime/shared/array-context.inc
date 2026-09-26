; Context uses bit 6 (list). Scalar is zero; scalar() is an explicit barrier.
m14_context:
    LD A,H
    OR L
    RET Z
    PUSH BC
    PUSH HL
    CALL resolve_op
    LD A,(HL)
    CP OP_ENTERSUB
    JP Z,m14_context_call
    CP OP_CALLREF
    JP Z,m14_context_call
    CP OP_AV
    JP Z,m14_context_flag
    CP OP_LASSIGN
    JP Z,m14_context_flag
    CP OP_LIST
    JP Z,m14_context_list
    CP OP_AND
    JP Z,m14_context_logic
    CP OP_OR
    JP Z,m14_context_logic
    CP OP_DOR
    JP Z,m14_context_logic
    CP OP_SELECT
    JP Z,m14_context_select
    POP HL
    POP BC
    RET
m14_context_call:
    INC HL
    LD (HL),0
    JP m14_context_done
m14_context_flag:
    INC HL
    LD A,(HL)
    AND 191
    OR B
    LD (HL),A
    POP HL
    POP BC
    RET
m14_context_list:
    INC HL
    LD A,(HL)
    AND 191
    OR B
    LD (HL),A
    DEC HL
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
m14_context_children:
    LD A,H
    OR L
    JP Z,m14_context_done
    CALL m14_context
    PUSH HL
    CALL m11_sibling_id
    LD A,H
    OR L
    POP HL
    JP Z,m14_context_child_next
    LD A,B
    OR A
    JP NZ,m14_context_child_next
    PUSH BC
    PUSH HL
    LD A,1
    CALL m11_mark_call_context
    POP HL
    POP BC
m14_context_child_next:
    CALL m11_sibling_id
    JP m14_context_children
m14_context_done:
    POP HL
    POP BC
    RET
m14_context_logic:
    CALL m14_context_right
    CALL m14_context
    JP m14_context_done
m14_context_select:
    CALL m14_context_right
    JP m14_context_children
m14_context_right:
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    JP m11_sibling_id
