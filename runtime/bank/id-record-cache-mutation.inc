id_alloc_reset:
    LD HL,ID_ALLOC_CACHE
    LD B,32
id_alloc_reset_next:
    LD (HL),0
    INC HL
    LD (HL),0
    LD A,L
    ADD A,15
    LD L,A
    JR NC,id_alloc_reset_advance
    INC H
id_alloc_reset_advance:
    DJNZ id_alloc_reset_next
    RET
; Preserve arguments to raw directory operations.
id_alloc_forget:
    PUSH HL
    PUSH DE
    PUSH BC
    CALL id_alloc_slot
    LD A,(HL)
    CP C
    JR NZ,id_alloc_forget_done
    INC HL
    LD A,(HL)
    CP B
    JR NZ,id_alloc_forget_done
    LD (HL),0
    DEC HL
    LD (HL),0
id_alloc_forget_done:
    POP BC
    POP DE
    POP HL
    RET
id_alloc_publish:
    LD A,(ID_START)
    CP 4
    RET Z
    CALL id_temp_namespace
    RET Z
    PUSH IY
    CALL id_alloc_slot
    LD A,B
    AND 0xF0
    CP 0xE0
    JR NZ,id_alloc_publish_done
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    EX DE,HL
    LD HL,ID_KEY+1
    LD BC,3
    LDIR
    INC DE
    LD HL,ID_PATH+18
    LD BC,4
    LDIR
id_alloc_publish_done:
    POP IY
    RET
