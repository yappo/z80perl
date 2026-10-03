; A borrowed newest leaf for permanent record namespaces. Unlike the SV
; temporary leaf, these entries do not retain empty directory blocks.
; Any directory deletion invalidates the matching namespace before pruning.
; Cache collisions only discard a hint. Namespace IDs remain full u32 IDs.
ID_ALLOC_CACHE EQU 0xF600
; 32 entries, 16 bytes: namespace:2, upper key:3, spare:1, leaf page:2,
; leaf offset:2, spare:6. Window-switched roots never use this table.
id_alloc_slot:
    PUSH IX
    POP BC
    LD A,C
    RRCA
    RRCA
    RRCA
    RRCA
    XOR C
    XOR B
    AND 31
    LD L,A
    LD H,0
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD DE,ID_ALLOC_CACHE
    ADD HL,DE
    RET
id_alloc_insert:
    PUSH IY
    CALL id_alloc_slot
    LD A,B
    AND 0xF0
    CP 0xE0
    JR NZ,id_alloc_miss
    PUSH HL
    POP IY
    LD A,(IY+0)
    CP C
    JR NZ,id_alloc_miss
    LD A,(IY+1)
    CP B
    JR NZ,id_alloc_miss
    LD A,(ID_KEY+1)
    CP (IY+2)
    JR NZ,id_alloc_miss
    LD A,(ID_KEY+2)
    CP (IY+3)
    JR NZ,id_alloc_miss
    LD A,(ID_KEY+3)
    CP (IY+4)
    JR NZ,id_alloc_miss
    CALL mm_get5
    PUSH HL
    LD L,(IY+6)
    LD H,(IY+7)
    CALL mm_map5
    LD A,(ID_KEY)
    LD L,A
    LD H,0
    ADD HL,HL
    ADD HL,HL
    LD E,(IY+8)
    LD D,(IY+9)
    ADD HL,DE
    LD DE,MM_WINDOW
    ADD HL,DE
    LD A,(HL)
    INC HL
    AND (HL)
    DEC HL
    CP 255
    JR NZ,id_alloc_exists
    EX DE,HL
    LD HL,ID_VALUE
    LD BC,4
    LDIR
    POP HL
    CALL mm_map5
    POP IY
    JP id_new_increment
id_alloc_exists:
    POP HL
    CALL mm_map5
    POP IY
    LD A,MM_E_EXISTS
    SCF
    RET
id_alloc_miss:
    POP IY
    JP id_new
