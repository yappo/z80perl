; B0 only: one code window at 2000. Constants come from the 4/8 KiB probe.
; HL=target ROM page, DE=CPU entry. AF/BC/IX/IY reach the callee unchanged.
; HL/DE are consumed. All main result registers, including AF, survive return.
; Shadow registers are scratch. Interrupt inputs are absent and IFF1/IFF2=0.
; Mapping save/return uses the resident CPU stack; no host intervention.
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
    CP FIRST_CODE_PAGE
    JP C,bank_error
    CP ROM_PAGE_COUNT
    JP NC,bank_error
    LD A,D
    CP 0x20
    JP C,bank_error
    CP CODE_END_HIGH
    JP NC,bank_error
    LD A,(0xE000)
    CP 32
    JP NC,bank_error
    INC A
    LD (0xE000),A
    LD B,H
    LD C,L
    IN A,(CODE_LOW_PORT)
    LD L,A
    IN A,(CODE_HIGH_PORT)
    LD H,A
    EX (SP),HL
    LD A,C
    OUT (CODE_LOW_PORT),A
    LD A,B
    OUT (CODE_HIGH_PORT),A
    LD B,H
    LD C,L
    POP HL
    EX (SP),HL
    PUSH HL
    POP AF
    CALL bank_jump
bank_return:
    EXX
    EX AF,AF'
    POP HL
    LD A,L
    OUT (CODE_LOW_PORT),A
    LD A,H
    OUT (CODE_HIGH_PORT),A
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
