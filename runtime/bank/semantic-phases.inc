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
    PUSH AF
    LD HL,(CC32_SUB_ID)
    LD DE,(CC32_SUB_ID+2)
    CALL function32_view
    LD DE,52
    ADD HL,DE
    POP AF
    LD (HL),A
    CALL semantic32_append
    RET C
    LD HL,CC32_SEM+16
    LD DE,CC32_USE_LOCATION
    LD BC,4
    LDIR
    CALL semantic32_use_save
    RET C
    LD A,1
    LD (CC32_PHASE_EVENT),A
    XOR A
    RET
