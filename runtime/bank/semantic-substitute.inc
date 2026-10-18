CC37_REPLACEMENT EQU 0xC5B4
CC37_REPLACE_TREE EQU 0xC5B8
CC37_SUBST_FLAGS EQU 0xC5BC
semantic32_substitute:
    LD HL,4
    CALL compile32_rhs
    RET C
    LD A,(CC32_FRAME+4)
    LD (CC37_SUBST_FLAGS),A
    LD (CC36_REGEX_FLAGS),A
    LD HL,3
    CALL semantic32_rhs
    RET C
    CALL semantic32_interpolation
    RET C
    LD A,138
    CALL semantic32_reference_append
    RET C
semantic38_substitute_ready:
    LD HL,CC32_SEM
    LD DE,CC37_REPLACEMENT
    LD BC,4
    LDIR
    LD HL,CC32_SEM+8
    LD DE,CC37_REPLACE_TREE
    LD BC,4
    LDIR
    CALL semantic32_quoted
    RET C
    CALL semantic36_static_pattern
    RET C
    LD A,132
    CALL semantic32_setup
    LD A,(CC36_REGEX_FLAGS)
    AND 15
    LD (CC32_NODE+16),A
    CALL semantic32_append
    RET C
    LD HL,CC37_REPLACE_TREE
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    LD A,12
    CALL semantic32_edge
    RET C
    CALL symbol32_default
    RET C
    LD A,137
    CALL semantic32_setup
    LD A,(CC37_SUBST_FLAGS)
    AND 16
    SRL A
    LD B,A
    LD A,(CC37_SUBST_FLAGS)
    AND 64
    SRL A
    SRL A
    OR B
    OR 5
    LD (CC32_NODE+2),A
    LD HL,CC32_SYMBOL_BINDING
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    LD HL,CC37_REPLACEMENT
    LD DE,CC32_NODE+24
    LD BC,4
    LDIR
    JP semantic32_append
semantic37_bind_substitute:
    INC HL
    INC HL
    LD A,(HL)
    BIT 0,A
    JP Z,semantic32_regex_binary_build
    AND 28
    LD B,A
    LD A,(CC36_REGEX_MODE)
    OR B
    LD (CC36_REGEX_MODE),A
    AND 18
    CP 18
    JP Z,semantic32_syntax
    LD (HL),0
    DEC HL
    DEC HL
    LD (HL),134
    LD DE,24
    ADD HL,DE
    LD DE,CC37_REPLACEMENT
    LD BC,4
    LDIR
    CALL semantic32_first
    RET C
    LD A,(CC36_REGEX_MODE)
    AND 16
    LD A,5
    JR Z,semantic37_substitute_target_context
    INC A
semantic37_substitute_target_context:
    CALL context32_sem
    RET C
    LD A,137
    CALL semantic32_binary
    RET C
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    INC HL
    INC HL
    LD A,(CC36_REGEX_MODE)
    LD (HL),A
    LD DE,22
    ADD HL,DE
    EX DE,HL
    LD HL,CC37_REPLACEMENT
    LD BC,4
    LDIR
    XOR A
    RET
