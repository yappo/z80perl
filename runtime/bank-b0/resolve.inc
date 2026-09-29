; B0 radix-256 directory walk. An entry is page:u16, offset:u16.
; Root at E024/E026; ID at E020..E023. Leaf returns HL=page, DE=offset.
; Tables occupy 1024-byte aligned blocks, four blocks per 4 KiB page.
; The producer supplies well-formed tables. B3 adds allocation/validation.
resolve32:
    LD IY,0xE023
    LD B,4
    JR resolve_digits
resolve16:
    LD IY,0xE021
    LD B,2
resolve_digits:
    EXX
    IN A,(DIRECTORY_LOW_PORT)
    LD L,A
    IN A,(DIRECTORY_HIGH_PORT)
    LD H,A
    PUSH HL
    EXX
    LD HL,(0xE024)
    LD DE,(0xE026)
resolve_digit:
    LD A,L
    OUT (DIRECTORY_LOW_PORT),A
    LD A,H
    OUT (DIRECTORY_HIGH_PORT),A
    LD A,(IY+0)
    LD L,A
    LD H,0
    ADD HL,HL
    ADD HL,HL
    ADD HL,DE
    LD A,H
    ADD A,0xA0
    LD H,A
    PUSH BC
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    PUSH BC
    POP IX
    EX DE,HL
    PUSH IX
    POP DE
    POP BC
    DEC IY
    DJNZ resolve_digit
    EXX
    POP HL
    LD A,L
    OUT (DIRECTORY_LOW_PORT),A
    LD A,H
    OUT (DIRECTORY_HIGH_PORT),A
    EXX
    RET
resolve_end:
