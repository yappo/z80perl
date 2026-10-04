; Borrowed storage locations for the active execution unit. The context/call
; frame retains that unit. IDs are not reused, and the unit owns its vector.
; Re-read the descriptor and actual slot on every OP: growth and cleared or
; changed owner slots must remain visible. No OP ownership check is omitted.
; C900: unit ID; C904: descriptor page/offset; C908: descriptor16;
; C918: buffer ID; C91C: page key; C920: physical page/base; C924: data-valid.
X32_OP_STORAGE EQU 0xC900

unit32_execution_op:
    LD (U32_OBJECT),HL
    LD (U32_OBJECT+2),DE
    CALL op32_view
    RET C
    LD (U32_CHECK_VIEW),HL
    LD DE,28
    ADD HL,DE
    LD DE,U32_SLOT
    LD BC,4
    LDIR
    LD HL,(X32_UNIT_ID)
    LD DE,(X32_OP_STORAGE)
    OR A
    SBC HL,DE
    JR NZ,unit32_execution_resolve
    LD HL,(X32_UNIT_ID+2)
    LD DE,(X32_OP_STORAGE+2)
    OR A
    SBC HL,DE
    JR Z,unit32_execution_descriptor
unit32_execution_resolve:
    LD HL,(X32_UNIT_ID)
    LD DE,(X32_UNIT_ID+2)
    CALL unit32_view
    RET C
    LD DE,4
    ADD HL,DE
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD H,B
    LD L,C
    PUSH IX
    LD IX,VC_NAMESPACE
    CALL id_get
    POP IX
    RET C
    LD (X32_OP_STORAGE+4),HL
    LD (X32_OP_STORAGE+6),DE
    LD HL,X32_UNIT_ID
    LD DE,X32_OP_STORAGE
    LD BC,4
    LDIR
    XOR A
    LD (X32_OP_STORAGE+36),A
unit32_execution_descriptor:
    LD A,(X32_OP_STORAGE+4)
    OUT (0x9A),A
    LD A,(X32_OP_STORAGE+5)
    OUT (0x9B),A
    LD HL,(X32_OP_STORAGE+6)
    LD DE,0xD000
    ADD HL,DE
    LD DE,X32_OP_STORAGE+8
    LD BC,16
    LDIR
    LD HL,(U32_SLOT)
    LD DE,(X32_OP_STORAGE+8)
    OR A
    SBC HL,DE
    LD HL,(U32_SLOT+2)
    LD DE,(X32_OP_STORAGE+10)
    SBC HL,DE
    JP NC,mm_range
    LD HL,(U32_SLOT)
    LD DE,(U32_SLOT+2)
    ADD HL,HL
    RL E
    RL D
    JP C,buf_overflow
    ADD HL,HL
    RL E
    RL D
    JP C,buf_overflow
    LD (BF_POS),HL
    LD (BF_POS+2),DE
    LD HL,(U32_SLOT+1)
    LD A,(U32_SLOT+3)
    LD E,A
    LD D,0
    SRL E
    RR H
    RR L
    SRL E
    RR H
    RR L
    LD A,(X32_OP_STORAGE+36)
    OR A
    JR Z,unit32_execution_data
    LD BC,(X32_OP_STORAGE+28)
    OR A
    SBC HL,BC
    JR NZ,unit32_execution_data
    LD A,(X32_OP_STORAGE+30)
    CP E
    JR NZ,unit32_execution_data
    LD HL,(X32_OP_STORAGE+16)
    LD BC,(X32_OP_STORAGE+24)
    OR A
    SBC HL,BC
    JR NZ,unit32_execution_data
    LD HL,(X32_OP_STORAGE+18)
    LD BC,(X32_OP_STORAGE+26)
    OR A
    SBC HL,BC
    JR Z,unit32_execution_read
unit32_execution_data:
    LD HL,(U32_SLOT+1)
    LD A,(U32_SLOT+3)
    LD E,A
    SRL E
    RR H
    RR L
    SRL E
    RR H
    RR L
    LD (X32_OP_STORAGE+28),HL
    LD A,E
    LD (X32_OP_STORAGE+30),A
    LD HL,(X32_OP_STORAGE+16)
    LD DE,(X32_OP_STORAGE+18)
    CALL buf_page
    RET C
    LD (X32_OP_STORAGE+32),HL
    LD HL,(BF_POS)
    LD A,H
    AND 15
    LD H,A
    EX DE,HL
    OR A
    SBC HL,DE
    LD (X32_OP_STORAGE+34),HL
    LD HL,X32_OP_STORAGE+16
    LD DE,X32_OP_STORAGE+24
    LD BC,4
    LDIR
    LD A,1
    LD (X32_OP_STORAGE+36),A
unit32_execution_read:
    LD A,(X32_OP_STORAGE+32)
    OUT (0x9A),A
    LD A,(X32_OP_STORAGE+33)
    OUT (0x9B),A
    LD HL,(BF_POS)
    LD A,H
    AND 15
    LD H,A
    LD DE,(X32_OP_STORAGE+34)
    ADD HL,DE
    LD DE,0xD000
    ADD HL,DE
    LD DE,U32_OBJECT
    LD B,4
unit32_execution_match:
    LD A,(DE)
    CP (HL)
    JP NZ,mm_range
    INC HL
    INC DE
    DJNZ unit32_execution_match
    LD HL,(U32_CHECK_VIEW)
    XOR A
    RET
