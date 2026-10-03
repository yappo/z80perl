; Compiler-owned unit vectors: borrowed physical descriptor/data locations.
; The compiler retains its unit, which keeps both vectors alive. Re-read the
; descriptor at every append: external unit helpers may append or clear slots.
; Data location is reusable only for the same buffer ID and page index.
; Cache64: valid0, vector4, descriptor page8/offset10, descriptor16..31,
; data page key32, physical page36/base38, buffer40, data-valid44.
CC32_OP_STORAGE EQU 0xC900
CC32_LOCATION_STORAGE EQU 0xC940

compiler32_new_op:
    XOR A
    JR compiler32_new_record
compiler32_new_location:
    LD A,1
compiler32_new_record:
    LD (U32_KIND),A
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    LD (U32_ID),HL
    LD (U32_ID+2),DE
    PUSH IY
    LD IY,CC32_OP_STORAGE
    OR A
    JR Z,compiler32_record_cache
    LD IY,CC32_LOCATION_STORAGE
compiler32_record_cache:
    LD A,(IY+0)
    OR A
    JR NZ,compiler32_record_ready
    CALL unit32_view
    JP C,compiler32_record_done
    LD DE,4
    LD A,(U32_KIND)
    OR A
    JR Z,compiler32_record_vector
    LD DE,8
compiler32_record_vector:
    ADD HL,DE
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (IY+4),C
    LD (IY+5),B
    LD (IY+6),E
    LD (IY+7),D
    LD H,B
    LD L,C
    PUSH IX
    LD IX,VC_NAMESPACE
    CALL id_get
    POP IX
    JP C,compiler32_record_done
    LD (IY+8),L
    LD (IY+9),H
    LD (IY+10),E
    LD (IY+11),D
    LD (IY+0),1
compiler32_record_ready:
    PUSH IX
    CALL unit32_new_namespace
    CALL record_new
    POP IX
    JR C,compiler32_record_done
    LD (U32_OBJECT),HL
    LD (U32_OBJECT+2),DE
    CALL compiler32_record_append
    JR NC,compiler32_record_owned
    CALL unit32_record_rollback
    JR compiler32_record_done
compiler32_record_owned:
    CALL unit32_record_owner
compiler32_record_done:
    POP IY
    RET

compiler32_storage_view:
    LD A,(IY+8)
    OUT (0x9A),A
    LD A,(IY+9)
    OUT (0x9B),A
    LD L,(IY+10)
    LD H,(IY+11)
    LD DE,0xD000
    ADD HL,DE
    RET
compiler32_record_append:
    CALL compiler32_storage_view
    PUSH IY
    POP DE
    LD BC,16
    EX DE,HL
    ADD HL,BC
    EX DE,HL
    LDIR
    LD L,(IY+16)
    LD H,(IY+17)
    LD E,(IY+18)
    LD D,(IY+19)
    LD (U32_SLOT),HL
    LD (U32_SLOT+2),DE
    LD C,(IY+20)
    LD B,(IY+21)
    OR A
    SBC HL,BC
    EX DE,HL
    LD C,(IY+22)
    LD B,(IY+23)
    SBC HL,BC
    JP NC,compiler32_record_grow
    ; Within capacity: full u32 element index -> checked byte offset.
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
    ; Four-byte entries: divide the element index by 1024.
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
    LD A,(IY+44)
    OR A
    JR Z,compiler32_storage_resolve
    LD A,(IY+32)
    CP L
    JR NZ,compiler32_storage_resolve
    LD A,(IY+33)
    CP H
    JR NZ,compiler32_storage_resolve
    LD A,(IY+34)
    CP E
    JR NZ,compiler32_storage_resolve
    ; The highest key byte is zero because vector byte length is u32.
    LD A,(IY+24)
    CP (IY+40)
    JR NZ,compiler32_storage_resolve
    LD A,(IY+25)
    CP (IY+41)
    JR NZ,compiler32_storage_resolve
    LD A,(IY+26)
    CP (IY+42)
    JR NZ,compiler32_storage_resolve
    LD A,(IY+27)
    CP (IY+43)
    JR Z,compiler32_storage_write
compiler32_storage_resolve:
    LD (IY+32),L
    LD (IY+33),H
    LD (IY+34),E
    LD L,(IY+24)
    LD H,(IY+25)
    LD E,(IY+26)
    LD D,(IY+27)
    CALL buf_page
    RET C
    LD (IY+36),L
    LD (IY+37),H
    LD HL,(BF_POS)
    LD A,H
    AND 15
    LD H,A
    EX DE,HL
    OR A
    SBC HL,DE
    LD (IY+38),L
    LD (IY+39),H
    LD A,(IY+24)
    LD (IY+40),A
    LD A,(IY+25)
    LD (IY+41),A
    LD A,(IY+26)
    LD (IY+42),A
    LD A,(IY+27)
    LD (IY+43),A
    LD (IY+44),1
compiler32_storage_write:
    LD A,(IY+36)
    OUT (0x9A),A
    LD A,(IY+37)
    OUT (0x9B),A
    LD HL,(BF_POS)
    LD A,H
    AND 15
    LD H,A
    LD E,(IY+38)
    LD D,(IY+39)
    ADD HL,DE
    LD DE,0xD000
    ADD HL,DE
    EX DE,HL
    LD HL,U32_OBJECT
    LD BC,4
    LDIR
    CALL compiler32_storage_view
    INC (HL)
    JR NZ,compiler32_storage_done
    INC HL
    INC (HL)
    JR NZ,compiler32_storage_done
    INC HL
    INC (HL)
    JR NZ,compiler32_storage_done
    INC HL
    INC (HL)
compiler32_storage_done:
    XOR A
    RET
compiler32_record_grow:
    LD (IY+44),0
    LD HL,U32_OBJECT
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD L,(IY+4)
    LD H,(IY+5)
    LD E,(IY+6)
    LD D,(IY+7)
    JP vec_append
