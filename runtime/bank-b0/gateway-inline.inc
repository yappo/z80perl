; B0 candidate for B2: CALL bank_call / DW first_page, entry.
; All main registers reach the callee unchanged. All callee results survive.
; Two 4 KiB windows at 2000..3FFF. Alternate registers are scratch.
; E002..E005 is used only before entering the target, so nesting is allowed.
bank_call:
    EX AF,AF'
    EXX
    POP HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD (0xE002),DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD (0xE004),DE
    PUSH HL
    LD HL,0
    ADD HL,SP
    LD DE,0xF040
    OR A
    SBC HL,DE
    JP C,bank_error
    LD HL,(0xE002)
    LD A,H
    CP 0x80
    JP NZ,bank_error
    LD A,L
    CP 2
    JP C,bank_error
    CP 63
    JP NC,bank_error
    LD A,(0xE005)
    CP 0x20
    JP C,bank_error
    CP 0x40
    JP NC,bank_error
    LD A,(0xE000)
    CP 32
    JP NC,bank_error
    INC A
    LD (0xE000),A
    IN A,(0x84)
    LD L,A
    IN A,(0x85)
    LD H,A
    PUSH HL
    IN A,(0x86)
    LD L,A
    IN A,(0x87)
    LD H,A
    PUSH HL
    LD HL,(0xE002)
    LD A,L
    OUT (0x84),A
    LD A,H
    OUT (0x85),A
    INC HL
    LD A,L
    OUT (0x86),A
    LD A,H
    OUT (0x87),A
    LD HL,bank_return
    PUSH HL
    LD HL,(0xE004)
    PUSH HL
    EXX
    EX AF,AF'
    RET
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
    LD A,(0xE000)
    DEC A
    LD (0xE000),A
    EX AF,AF'
    EXX
    RET
bank_error:
    LD A,81
    OUT (0xF2),A
    HALT
bank_gate_end:
