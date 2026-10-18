semantic32_split:
    LD HL,1
    JR semantic37_split_rhs
semantic32_split_call:
    LD HL,2
semantic37_split_rhs:
    CALL semantic32_rhs
    RET C
    LD HL,(CC32_SEM+14)
    LD A,H
    OR L
    JP NZ,semantic32_syntax
    LD HL,(CC32_SEM+12)
    LD A,H
    OR A
    JP NZ,semantic32_syntax
    LD A,L
    CP 4
    JP NC,semantic32_syntax
    ; A syntactic m// is a pattern here, not a match against $_.
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    LD A,(HL)
    CP 133
    JR NZ,semantic37_split_default_check
    INC HL
    INC HL
    BIT 0,(HL)
    JR Z,semantic37_split_default_check
    LD (HL),0
    DEC HL
    DEC HL
    LD (HL),134
semantic37_split_default_check:
    LD HL,(CC32_SEM+12)
    DEC HL
    LD A,H
    OR L
    JR NZ,semantic37_split_build
semantic37_split_add_default:
    LD HL,CC32_SEM
    LD DE,CC37_ARRAY_QUOTE
    LD BC,32
    LDIR
    CALL semantic32_default
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_RIGHT
    LD BC,32
    LDIR
    LD HL,CC37_ARRAY_QUOTE
    LD DE,CC32_SEM
    LD BC,32
    LDIR
    CALL semantic32_combine
    RET C
    LD HL,2
    LD (CC32_SEM+12),HL
semantic37_split_build:
    LD A,136
    CALL semantic32_setup
    LD HL,CC32_SEM+12
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    JP semantic32_append
semantic32_split_default:
    CALL semantic32_first_location
    RET C
    CALL quote37_separator_new
    RET C
    LD (U32_VALUE),HL
    LD (U32_VALUE+2),DE
    PUSH DE
    PUSH HL
    CALL sv32_view
    INC HL
    SET 7,(HL)
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_adopt_constant
    JR NC,semantic37_split_constant
    POP HL
    POP DE
    PUSH AF
    CALL sv32_release
    POP AF
    RET
semantic37_split_constant:
    LD A,1
    CALL semantic32_setup
    POP HL
    LD (CC32_NODE+16),HL
    POP HL
    LD (CC32_NODE+18),HL
    CALL semantic32_leaf
    RET C
    JR semantic37_split_add_default
