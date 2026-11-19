semantic32_59_tie_head:
    LD HL,1
    JR semantic59_tie_target
semantic32_59_tie_call_head:
    LD HL,2
semantic59_tie_target:
    CALL semantic32_rhs
    RET C
    JP semantic32_lvalue
semantic32_59_tie:
    CALL semantic32_first
    RET C
    LD HL,1
    CALL semantic32_right
    RET C
    CALL semantic32_combine_list
    RET C
    LD A,3
    CALL context32_sem
    RET C
    LD A,157
    CALL semantic32_setup
    LD HL,NS32_PREFIX
    LD DE,CC32_NODE+24
    LD BC,4
    LDIR
    CALL semantic32_append
    RET C
    JP semantic32_prepend_mark
semantic32_59_tied:
    LD A,158
    LD HL,1
    JR semantic59_tie_unary
semantic32_59_tied_call:
    LD A,158
    LD HL,2
    JR semantic59_tie_unary
semantic32_59_untie:
    LD A,159
    LD HL,1
    JR semantic59_tie_unary
semantic32_59_untie_call:
    LD A,159
    LD HL,2
semantic59_tie_unary:
    PUSH AF
    CALL semantic59_tie_target
    POP BC
    RET C
    LD A,B
    CALL semantic32_setup
    JP semantic32_append
