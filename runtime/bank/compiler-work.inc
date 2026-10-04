; Borrowed compiler work records. Each header and first 256 data bytes live
; in the retained compiler page; overflow uses a growable managed vector.
; Header16: spill-vector ID0, inline count4:u16, width6:u8, reserved7,
; spill count8:u32, reserved12..15. No record owns an SV/OP reference.
; IY=header. push(A=4/8, VC_ITEM) / pop -> VC_ITEM,A=1 or empty A=0.
; Errors set carry and preserve all already published records.
compiler_work32_push:
    LD (IY+6),A
    LD L,(IY+8)
    LD H,(IY+9)
    LD E,(IY+10)
    LD D,(IY+11)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,compiler_work32_spill
    LD L,(IY+4)
    LD H,(IY+5)
    CALL compiler_work32_offset
    LD A,H
    OR A
    JR NZ,compiler_work32_spill
    CALL compiler_work32_address
    EX DE,HL
    LD HL,VC_ITEM
    LD C,(IY+6)
    LD B,0
    LDIR
    INC (IY+4)
    XOR A
    RET
compiler_work32_spill:
    LD L,(IY+0)
    LD H,(IY+1)
    LD E,(IY+2)
    LD D,(IY+3)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,compiler_work32_spill_ready
    LD C,(IY+6)
    LD B,0
    CALL vec_new
    RET C
    LD (IY+0),L
    LD (IY+1),H
    LD (IY+2),E
    LD (IY+3),D
compiler_work32_spill_ready:
    CALL vec_append
    RET C
    INC (IY+8)
    JR NZ,compiler_work32_ok
    INC (IY+9)
    JR NZ,compiler_work32_ok
    INC (IY+10)
    JR NZ,compiler_work32_ok
    INC (IY+11)
compiler_work32_ok:
    XOR A
    RET
compiler_work32_pop:
    LD L,(IY+8)
    LD H,(IY+9)
    LD E,(IY+10)
    LD D,(IY+11)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,compiler_work32_pop_spill
    LD L,(IY+4)
    LD H,(IY+5)
    LD A,H
    OR L
    RET Z
    DEC HL
    LD (IY+4),L
    LD (IY+5),H
    CALL compiler_work32_offset
    CALL compiler_work32_address
    LD DE,VC_ITEM
    LD C,(IY+6)
    LD B,0
    LDIR
compiler_work32_popped:
    LD A,1
    OR A
    RET
compiler_work32_pop_spill:
    LD A,H
    OR L
    DEC HL
    JR NZ,compiler_work32_spill_index
    DEC DE
compiler_work32_spill_index:
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD L,(IY+0)
    LD H,(IY+1)
    LD E,(IY+2)
    LD D,(IY+3)
    CALL vec_read
    RET C
    LD HL,VC_INDEX
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD L,(IY+0)
    LD H,(IY+1)
    LD E,(IY+2)
    LD D,(IY+3)
    CALL vec_resize
    RET C
    LD HL,VC_COUNT
    PUSH IY
    POP DE
    LD BC,8
    EX DE,HL
    ADD HL,BC
    EX DE,HL
    LD BC,4
    LDIR
    JR compiler_work32_popped
compiler_work32_offset:
    ADD HL,HL
    ADD HL,HL
    LD A,(IY+6)
    CP 4
    RET Z
    ADD HL,HL
    RET
compiler_work32_address:
    PUSH IY
    POP DE
    ADD HL,DE
    LD DE,16
    ADD HL,DE
    RET
compiler_work32_reset:
    LD (IY+4),0
    LD (IY+5),0
    LD (IY+8),0
    LD (IY+9),0
    LD (IY+10),0
    LD (IY+11),0
    LD L,(IY+0)
    LD H,(IY+1)
    LD E,(IY+2)
    LD D,(IY+3)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD BC,0
    LD (VC_COUNT),BC
    LD (VC_COUNT+2),BC
    JP vec_resize
