; /e is compiled in the enclosing parser, exactly like do BLOCK. Additional
; e modifiers append ordinary string-eval OPs, not a host code evaluator.
CC38_ECOUNT EQU 0xC5C0
CC38_EFLAGS EQU 0xC5C4
semantic32_replacement_code:
    CALL semantic32_block
    RET C
    CALL semantic38_do_loaded
    RET C
    LD HL,3
    CALL compile32_rhs
    RET C
    LD HL,CC32_FRAME+4
    LD DE,CC32_SEM+20
    LD BC,4
    LDIR
    XOR A
    RET
semantic32_substitute_code:
    LD HL,2
    CALL semantic32_rhs
    RET C
    LD HL,(CC32_SEM+20)
    LD DE,(CC32_SEM+22)
    CALL op32_view
    RET C
    LD DE,16
    ADD HL,DE
    LD DE,CC38_ECOUNT
    LD BC,4
    LDIR
    INC HL
    INC HL
    INC HL
    INC HL
    LD DE,CC38_EFLAGS
    LD BC,4
    LDIR
semantic38_extra_eval:
    LD HL,(CC38_ECOUNT)
    LD DE,(CC38_ECOUNT+2)
    CALL caller32_depth_decrement
    LD (CC38_ECOUNT),HL
    LD (CC38_ECOUNT+2),DE
    LD A,H
    OR L
    OR D
    OR E
    JR Z,semantic38_code_ready
    CALL semantic38_eval_loaded
    RET C
    JR semantic38_extra_eval
semantic38_code_ready:
    LD A,(CC38_EFLAGS)
    LD (CC37_SUBST_FLAGS),A
    LD (CC36_REGEX_FLAGS),A
    LD A,138
    CALL semantic32_reference_append
    RET C
    JP semantic38_substitute_ready
