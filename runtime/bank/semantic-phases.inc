; Compiler fields after stash scratch, before the name cache.
CC32_PHASE_KIND EQU 0xCD68
CC32_PHASE_STAGE EQU 0xCD69
CC32_PHASE_EVENT EQU 0xCD6A
CC32_PHASE_VALUE EQU 0xCD6C
semantic32_phase:
    LD HL,(CC32_RULE_LENGTH)
    DEC HL
    PUSH HL
    DEC HL
    LD B,H
    LD C,L
    POP HL
    CALL semantic32_sub_finish
    RET C
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    INC HL
    INC HL
    INC HL
    SET 4,(HL)
    LD A,103
    CALL semantic32_setup
    PUSH HL
    LD HL,(CC32_RULE_LENGTH)
    LD A,L
    SUB 3
    LD L,A
    LD H,0
    CALL compile32_rhs
    POP HL
    RET C
    LD A,(CC32_FRAME+4)
    LD (CC32_NODE+16),A
    CALL semantic32_append
    RET C
    LD HL,CC32_SEM+16
    LD DE,CC32_USE_LOCATION
    LD BC,4
    LDIR
    JP semantic32_use_save
