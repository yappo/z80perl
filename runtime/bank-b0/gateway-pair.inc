; B0: two adjacent 4 KiB code windows, together covering 2000..3FFF.
; Same register contract as gateway.inc. The four OUTs are individually visible.
bank_call:
    PUSH AF
    PUSH BC
    PUSH HL
    LD HL,0
    ADD HL,SP
    LD BC,0xF040
    OR A
    SBC HL,BC
    JP C,bank_error
    POP HL
    LD A,H
    CP 0x80
    JP NZ,bank_error
    LD A,L
    CP 2
    JP C,bank_error
    CP 63
    JP NC,bank_error
    LD A,D
    CP 0x20
    JP C,bank_error
    CP 0x40
    JP NC,bank_error
    LD A,(0xE000)
    CP 32
    JP NC,bank_error
    INC A
    LD (0xE000),A
    LD B,H
    LD C,L
    IN A,(0x84)
    LD L,A
    IN A,(0x85)
    LD H,A
    EX (SP),HL
    PUSH HL
    IN A,(0x86)
    LD L,A
    IN A,(0x87)
    LD H,A
    PUSH HL
    LD A,C
    OUT (0x84),A
    LD A,B
    OUT (0x85),A
    INC BC
    LD A,C
    OUT (0x86),A
    LD A,B
    OUT (0x87),A
    POP HL
    EX (SP),HL
    LD B,H
    LD C,L
    PUSH IX
    LD IX,0
    ADD IX,SP
    LD L,(IX+6)
    LD H,(IX+7)
    PUSH HL
    POP AF
    POP IX
    CALL bank_jump
bank_return:
    EXX
    EX AF,AF'
    POP HL
    LD A,L
    OUT (0x86),A
    LD A,H
    OUT (0x87),A
    POP HL
    LD A,L
    OUT (0x84),A
    LD A,H
    OUT (0x85),A
    POP HL
    LD A,(0xE000)
    DEC A
    LD (0xE000),A
    EX AF,AF'
    EXX
    RET
bank_jump:
    EX DE,HL
    JP (HL)
bank_error:
    LD A,81
    OUT (0xF2),A
    HALT
bank_gate_end:
