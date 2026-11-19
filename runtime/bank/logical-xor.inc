; Perl toke.c uses the shared OROP token for or/xor, at the same precedence.
semantic32_59_word_or:
    LD HL,1
    CALL compile32_rhs
    RET C
    LD A,(CC32_FRAME+4)
    CP 170
    JP Z,semantic32_binary
    LD A,36
    JP semantic32_short
; Both operands have already executed. Convert each to boolean without
; numeric warnings, including undef, and return Perl's boolean 1/empty.
xor59_run:
    CALL run32_pop_right
    RET C
    CALL run32_pop_left
    RET C
    CALL scalar32_truth
    RET C
    PUSH AF
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL scalar32_truth
    POP BC
    RET C
    XOR B
    JP run32_boolean
