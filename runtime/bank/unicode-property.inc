; Binary search a read-only u32 inversion list, starting on a ROM page.
; PAGE=u16 first physical page; COUNT=u16 boundaries; VALUE=u32.
; Return A=0/1 membership. Restore window D on every return.
U50_PROP_VALUE EQU 0xE840
U50_PROP_PAGE EQU 0xE844
U50_PROP_COUNT EQU 0xE846
U50_PROP_LOW EQU 0xE848
U50_PROP_HIGH EQU 0xE84A
U50_PROP_MID EQU 0xE84C
u50_property:
    IN A,(0x9A)
    LD L,A
    IN A,(0x9B)
    LD H,A
    PUSH HL
    LD HL,0
    LD (U50_PROP_LOW),HL
    LD HL,(U50_PROP_COUNT)
    LD (U50_PROP_HIGH),HL
u50_property_next:
    LD HL,(U50_PROP_HIGH)
    LD DE,(U50_PROP_LOW)
    OR A
    SBC HL,DE
    JR Z,u50_property_done
    SRL H
    RR L
    ADD HL,DE
    LD (U50_PROP_MID),HL
    ; Each boundary is four bytes; 1024 boundaries fit in one page.
    LD A,H
    SRL A
    SRL A
    LD E,A
    LD D,0
    PUSH HL
    LD HL,(U50_PROP_PAGE)
    ADD HL,DE
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    POP HL
    ADD HL,HL
    ADD HL,HL
    LD A,H
    AND 15
    OR 0xD0
    LD H,A
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    LD HL,(U50_PROP_VALUE+2)
    OR A
    SBC HL,BC
    JR NZ,u50_property_compared
    LD HL,(U50_PROP_VALUE)
    OR A
    SBC HL,DE
u50_property_compared:
    LD HL,(U50_PROP_MID)
    JR C,u50_property_lower
    INC HL
    LD (U50_PROP_LOW),HL
    JR u50_property_next
u50_property_lower:
    LD (U50_PROP_HIGH),HL
    JR u50_property_next
u50_property_done:
    LD A,E
    AND 1
    LD B,A
    POP HL
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD A,B
    OR A
    RET
