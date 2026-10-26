; Resident gate: CALL bank_call / DW first_page, entry.
; All main registers reach the callee unchanged. All callee results survive.
; Two 4 KiB windows at 2000..3FFF. Alternate registers are scratch.
; Preparation scratch is dead before entering the target; nesting is allowed.
bank_call:
    EX AF,AF'
    EXX
    POP HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD (BANK_TARGET_PAGE),DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD (BANK_TARGET_ADDR),DE
    PUSH HL
    LD HL,0
    ADD HL,SP
    LD DE,CPU_STACK_MIN+64
    OR A
    SBC HL,DE
    JP C,bank_error
    LD HL,(BANK_TARGET_PAGE)
    LD A,H
    CP 0x80
    JP NZ,bank_error
    LD A,L
    CP 2
    JP C,bank_error
    ; Linked ROM pairs use even selectors 8002..80FE.
    BIT 0,A
    JP NZ,bank_error
    LD A,(BANK_TARGET_ADDR+1)
    CP 0x20
    JP C,bank_error
    CP 0x40
    JP NC,bank_error
    LD A,(BANK_DEPTH)
    CP 96
    JP NC,bank_error
    INC A
    LD (BANK_DEPTH),A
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
    LD HL,(BANK_TARGET_PAGE)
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
    LD HL,(BANK_TARGET_ADDR)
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
    LD A,(BANK_DEPTH)
    DEC A
    LD (BANK_DEPTH),A
    EX AF,AF'
    EXX
    RET
bank_error:
    LD SP,CPU_STACK_TOP
    XOR A
    LD (BANK_DEPTH),A
    LD A,81
    OUT (0xF2),A
    HALT
bank_gate_end:

bank_discard_frames:
    PUSH AF
    XOR A
    LD (BANK_DEPTH),A
    POP AF
    RET

; Tail transfer leaves the caller's saved return mapping and stack untouched.
; Main AF/BC/DE/HL/IX/IY survive. Alternate registers are scratch.
bank_jump:
    EX AF,AF'
    EXX
    POP HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD A,D
    CP 0x80
    JP NZ,bank_error
    LD A,E
    CP 2
    JP C,bank_error
    CP 63
    JP NC,bank_error
    LD C,(HL)
    INC HL
    LD B,(HL)
    LD A,B
    CP 0x20
    JP C,bank_error
    CP 0x40
    JP NC,bank_error
    LD HL,0
    ADD HL,SP
    PUSH DE
    LD DE,CPU_STACK_MIN+16
    OR A
    SBC HL,DE
    POP DE
    JP C,bank_error
    LD A,E
    OUT (0x84),A
    LD A,D
    OUT (0x85),A
    INC DE
    LD A,E
    OUT (0x86),A
    LD A,D
    OUT (0x87),A
    PUSH BC
    EXX
    EX AF,AF'
    RET

; Linker-only call between two statically selected ROM pairs.
; CALL bank_call_known / DB target low page, caller low page / DW entry.
; The linker proves both pages are 8002..80FE and the entry is in 2000..3FFF.
; These callers run in a complete ROM pair whose high selectors are both 80.
; Only low selectors change; the public gate still handles arbitrary mappings.
; Preserve main registers/results, depth checks and the CPU stack bound.
bank_call_known:
    EX AF,AF'
    EXX
    POP HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    PUSH HL
    PUSH DE
    LD HL,0
    ADD HL,SP
    LD DE,CPU_STACK_MIN+64
    OR A
    SBC HL,DE
    JP C,bank_error
    LD A,(BANK_DEPTH)
    CP 96
    JP NC,bank_error
    INC A
    LD (BANK_DEPTH),A
    POP DE
    LD L,D
    LD H,0x80
    PUSH HL
    LD A,E
    OUT (0x84),A
    INC A
    OUT (0x86),A
    LD HL,bank_return_known
    PUSH HL
    PUSH BC
    EXX
    EX AF,AF'
    RET
bank_return_known:
    EXX
    EX AF,AF'
    POP HL
    LD A,L
    OUT (0x84),A
    INC A
    OUT (0x86),A
    LD A,(BANK_DEPTH)
    DEC A
    LD (BANK_DEPTH),A
    EX AF,AF'
    EXX
    RET
