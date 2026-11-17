; Initialization is called once per machine, outside the resident hot path.
sv32_init:
    PUSH IX
    LD IX,V32_NAMESPACE
    LD HL,V32_BYTES
    CALL record_init
    POP IX
    RET C
    LD HL,0
    LD (V32_PENDING),HL
    LD (V32_PENDING+2),HL
    LD (WR57_HEAD),HL
    LD (WR57_HEAD+2),HL
    XOR A
    LD (V32_ACTIVE),A
    LD HL,V32_ZERO
    LD DE,V32_ZERO+1
    LD BC,V32_BYTES-1
    LD (HL),0
    LDIR
    LD A,128
    LD (V32_ZERO+1),A
    XOR A
    RET
