; Active pad descriptor/data location cache. Pad keys never move; generic
; updates and scope exit modify the same slots. Reload descriptor each time
; and key data pages by buffer ID and page index, so vector growth is visible.
X32_PAD_STORAGE EQU 0xC940
pad32_cached_slot:
    LD (PD32_ID),HL
    LD (PD32_ID+2),DE
    LD BC,(X32_PAD_STORAGE)
    OR A
    SBC HL,BC
    JR NZ,pad32_cached_resolve
    EX DE,HL
    LD BC,(X32_PAD_STORAGE+2)
    OR A
    SBC HL,BC
    JR NZ,pad32_cached_resolve
    LD HL,X32_PAD_STORAGE+40
    LD DE,C32_VECTOR
    LD BC,4
    LDIR
    JR pad32_cached_index
pad32_cached_resolve:
    LD HL,(PD32_ID)
    LD DE,(PD32_ID+2)
    CALL pad32_load
    RET C
    LD HL,C32_VECTOR
    LD DE,X32_PAD_STORAGE+40
    LD BC,4
    LDIR
    LD HL,(C32_VECTOR)
    LD DE,(C32_VECTOR+2)
    PUSH IX
    LD IX,VC_NAMESPACE
    CALL id_get
    POP IX
    RET C
    LD (X32_PAD_STORAGE+4),HL
    LD (X32_PAD_STORAGE+6),DE
    LD HL,PD32_ID
    LD DE,X32_PAD_STORAGE
    LD BC,4
    LDIR
    XOR A
    LD (X32_PAD_STORAGE+36),A
pad32_cached_index:
    LD HL,(X32_OP+24)
    LD DE,(X32_OP+26)
    LD A,H
    OR L
    DEC HL
    JR NZ,pad32_cached_index_ready
    DEC DE
pad32_cached_index_ready:
    LD (C32_INDEX),HL
    LD (C32_INDEX+2),DE
pad32_cached_descriptor:
    LD A,(X32_PAD_STORAGE+4)
    OUT (0x9A),A
    LD A,(X32_PAD_STORAGE+5)
    OUT (0x9B),A
    LD HL,(X32_PAD_STORAGE+6)
    LD DE,0xD000
    ADD HL,DE
    LD DE,X32_PAD_STORAGE+8
    LD BC,16
    LDIR
    LD HL,(C32_INDEX)
    LD DE,(X32_PAD_STORAGE+8)
    OR A
    SBC HL,DE
    LD HL,(C32_INDEX+2)
    LD DE,(X32_PAD_STORAGE+10)
    SBC HL,DE
    JP NC,mm_range
    LD HL,(C32_INDEX)
    LD DE,(C32_INDEX+2)
    ADD HL,HL
    RL E
    RL D
    JP C,buf_overflow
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
    LD HL,(C32_INDEX+1)
    LD A,(C32_INDEX+3)
    LD E,A
    LD D,0
    SRL E
    RR H
    RR L
    LD A,(X32_PAD_STORAGE+36)
    OR A
    JR Z,pad32_cached_data
    LD BC,(X32_PAD_STORAGE+28)
    OR A
    SBC HL,BC
    JR NZ,pad32_cached_data
    LD A,(X32_PAD_STORAGE+30)
    CP E
    JR NZ,pad32_cached_data
    LD HL,(X32_PAD_STORAGE+16)
    LD BC,(X32_PAD_STORAGE+24)
    OR A
    SBC HL,BC
    JR NZ,pad32_cached_data
    LD HL,(X32_PAD_STORAGE+18)
    LD BC,(X32_PAD_STORAGE+26)
    OR A
    SBC HL,BC
    JR Z,pad32_cached_read
pad32_cached_data:
    LD HL,(C32_INDEX+1)
    LD A,(C32_INDEX+3)
    LD E,A
    SRL E
    RR H
    RR L
    LD (X32_PAD_STORAGE+28),HL
    LD A,E
    LD (X32_PAD_STORAGE+30),A
    LD HL,(X32_PAD_STORAGE+16)
    LD DE,(X32_PAD_STORAGE+18)
    CALL buf_page
    RET C
    LD (X32_PAD_STORAGE+32),HL
    LD HL,(BF_POS)
    LD A,H
    AND 15
    LD H,A
    EX DE,HL
    OR A
    SBC HL,DE
    LD (X32_PAD_STORAGE+34),HL
    LD HL,X32_PAD_STORAGE+16
    LD DE,X32_PAD_STORAGE+24
    LD BC,4
    LDIR
    LD A,1
    LD (X32_PAD_STORAGE+36),A
pad32_cached_read:
    LD A,(X32_PAD_STORAGE+32)
    OUT (0x9A),A
    LD A,(X32_PAD_STORAGE+33)
    OUT (0x9B),A
    LD HL,(BF_POS)
    LD A,H
    AND 15
    LD H,A
    LD DE,(X32_PAD_STORAGE+34)
    ADD HL,DE
    LD DE,0xD000
    ADD HL,DE
    XOR A
    RET
