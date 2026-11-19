semantic32_variable:
    CALL semantic32_first
    RET C
semantic32_variable_loaded:
    LD HL,(CC32_SEM)
    LD DE,(CC32_SEM+2)
    XOR A
    CALL symbol32_resolve
    RET C
    CALL binding32_read
    RET C
    LD A,(B32_CACHE+12)
    AND 1
    ADD A,3
    CALL semantic32_setup
    LD HL,CC32_SYMBOL_BINDING
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    CALL compiler32_pad_slot
    RET C
    CALL semantic32_leaf
    RET C
    LD HL,CC32_SYMBOL_BINDING
    LD DE,CC32_SEM+20
    LD BC,4
    LDIR
    XOR A
    RET
semantic32_my:
    LD HL,2
    CALL semantic32_rhs
    RET C
    LD HL,1
    CALL compile32_rhs
    RET C
    LD HL,CC32_FRAME+20
    LD DE,CC32_SEM+16
    LD BC,4
    LDIR
    LD HL,(CC32_FRAME+4)
    LD DE,(CC32_FRAME+6)
    XOR A
    CALL symbol32_declare
    RET C
    LD HL,0
    CALL compile32_rhs
    RET C
    LD HL,CC32_FRAME+20
    LD DE,CC32_SEM+16
    LD BC,4
    LDIR
    LD A,5
    CALL semantic32_setup
    LD HL,CC32_SYMBOL_BINDING
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    LD HL,(CC32_SEM)
    LD DE,(CC32_SEM+2)
    LD A,H
    OR L
    OR D
    OR E
    LD A,4
    JR Z,semantic32_my_flags
    INC A
semantic32_my_flags:
    LD (CC32_NODE+2),A
    CALL compiler32_pad_slot
    RET C
    JP semantic32_append
semantic32_simple_done:
    CALL semantic32_first
    RET C
    JP symbol32_introduce
; Scalar updates require a writable result node, not arithmetic children.
semantic32_lvalue:
    LD A,5
    JP context32_sem
semantic32_scalar_lvalue:
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    LD A,(HL)
    CP 3
    JR Z,semantic32_variable_lvalue
    CP 4
    JR Z,semantic32_variable_lvalue
    CP 57
    JP Z,semantic32_lvalue
    CP 51
    JP Z,semantic32_lvalue
    CP 52
    JP Z,semantic32_lvalue
    CP 70
    JP Z,semantic32_lvalue
    CP 76
    JP Z,semantic32_lvalue
    CP 83
    JP Z,semantic32_lvalue
    CP 84
    JP Z,semantic32_lvalue
    CP 123
    JP Z,semantic32_lvalue
    CP 90
    JP Z,semantic32_lvalue
    JP semantic32_unsupported_target
semantic32_unsupported_target:
    LD A,1
    LD (CC32_DIAGNOSTIC_KIND),A
    JP lexer32_unsupported
semantic32_variable_lvalue:
    LD (HL),56
    XOR A
    RET
semantic32_assign:
    CALL semantic32_first
    RET C
    JP semantic32_assignment
; A=increment/decrement kind, B=8/10 (lvalue and optional post result),
; HL=RHS index. Compiler temporaries are stored before any banked helper.
CC32_UPDATE_FLAGS EQU 0xC22E
semantic32_update:
    CALL compiler32_hint_block
    LD (CC32_ACTION),A
    LD A,B
    LD (CC32_UPDATE_FLAGS),A
    CALL semantic32_rhs
    RET C
    CALL semantic32_scalar_lvalue
    RET C
    LD A,(CC32_ACTION)
    CALL semantic32_setup
    LD A,(CC32_UPDATE_FLAGS)
    LD (CC32_NODE+2),A
    JP semantic32_append
