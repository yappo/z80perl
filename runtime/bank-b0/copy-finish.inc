bank_copy_done:
    EXX
    POP HL
    LD A,L
    OUT (DEST_LOW_PORT),A
    LD A,H
    OUT (DEST_HIGH_PORT),A
    POP HL
    LD A,L
    OUT (SOURCE_LOW_PORT),A
    LD A,H
    OUT (SOURCE_HIGH_PORT),A
    EXX
    RET
bank_copy_next_source:
    PUSH HL
    LD HL,(0xE010)
    INC HL
    LD (0xE010),HL
    LD A,L
    OUT (SOURCE_LOW_PORT),A
    LD A,H
    OUT (SOURCE_HIGH_PORT),A
    POP HL
    LD H,0x60
    RET
bank_copy_next_dest:
    PUSH HL
    LD HL,(0xE012)
    INC HL
    LD (0xE012),HL
    LD A,L
    OUT (DEST_LOW_PORT),A
    LD A,H
    OUT (DEST_HIGH_PORT),A
    POP HL
    LD D,0x80
    RET
bank_copy_end:
