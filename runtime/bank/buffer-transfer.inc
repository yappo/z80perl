; General checked multi-page transfer. Short contiguous buffers use the resident entry.
buf_transfer_general:
    XOR A
    LD (BF_BACKWARD),A
    LD HL,BF_COUNT
    LD DE,BF_LEFT
    LD BC,4
    LDIR
    LD HL,BF_DST_POS
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,BF_DST_POS
    LD DE,BF_WORK_DST
    LD BC,4
    LDIR
    LD HL,(BF_DST_ID)
    LD DE,(BF_DST_ID+2)
    CALL buf_lookup
    RET C
    CALL buf_range
    RET C
    LD HL,BF_DESC
    LD DE,BF_DST_DESC
    LD BC,4
    LDIR
    LD A,(BF_MODE)
    CP 1
    JP Z,buf_transfer_loop
    LD HL,BF_SRC_POS
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,BF_SRC_POS
    LD DE,BF_WORK_SRC
    LD BC,4
    LDIR
    LD HL,(BF_SRC_ID)
    LD DE,(BF_SRC_ID+2)
    CALL buf_lookup
    RET C
    CALL buf_range
    RET C
    LD HL,BF_DESC
    LD DE,BF_SRC_DESC
    LD BC,4
    LDIR
    LD A,(BF_MODE)
    CP 2
    JR Z,buf_transfer_loop
    LD HL,(BF_SRC_ID)
    LD DE,(BF_DST_ID)
    OR A
    SBC HL,DE
    JR NZ,buf_transfer_loop
    LD HL,(BF_SRC_ID+2)
    LD DE,(BF_DST_ID+2)
    OR A
    SBC HL,DE
    JR NZ,buf_transfer_loop
    LD HL,(BF_SRC_POS)
    LD DE,(BF_DST_POS)
    OR A
    SBC HL,DE
    LD HL,(BF_SRC_POS+2)
    LD DE,(BF_DST_POS+2)
    SBC HL,DE
    JR NC,buf_transfer_loop
    LD A,1
    LD (BF_BACKWARD),A
    ; Use exclusive end positions when copying backwards.
    LD HL,BF_WORK_SRC
    CALL buf_add_count
    LD HL,BF_WORK_DST
    CALL buf_add_count
buf_transfer_loop:
    LD HL,(BF_LEFT)
    LD DE,(BF_LEFT+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,4096
    LD (BF_CHUNK),HL
    LD A,(BF_MODE)
    CP 1
    JR Z,buf_transfer_dest
    LD HL,BF_SRC_DESC
    LD DE,BF_DESC
    LD BC,4
    LDIR
    LD HL,BF_WORK_SRC
    CALL buf_transfer_pos
    CALL buf_locate
    RET C
    LD (BF_SRC_PAGE),HL
    LD (BF_SRC_OFFSET),DE
    CALL buf_limit_chunk
buf_transfer_dest:
    LD HL,BF_DST_DESC
    LD DE,BF_DESC
    LD BC,4
    LDIR
    LD HL,BF_WORK_DST
    CALL buf_transfer_pos
    CALL buf_locate
    RET C
    LD (BF_DST_PAGE),HL
    LD (BF_DST_OFFSET),DE
    CALL buf_limit_chunk
    LD HL,(BF_LEFT+2)
    LD A,H
    OR L
    JR NZ,buf_transfer_bytes
    LD DE,(BF_LEFT)
    CALL buf_chunk_min
buf_transfer_bytes:
    LD A,(BF_MODE)
    CP 1
    JR Z,buf_transfer_map_dest
    LD HL,(BF_SRC_PAGE)
    LD A,L
    OUT (0x8C),A
    LD A,H
    OUT (0x8D),A
buf_transfer_map_dest:
    LD HL,(BF_DST_PAGE)
    LD A,L
    OUT (0x8E),A
    LD A,H
    OUT (0x8F),A
    LD HL,(BF_DST_OFFSET)
    LD DE,0x7000
    ADD HL,DE
    EX DE,HL
    LD HL,(BF_SRC_OFFSET)
    LD BC,0x6000
    ADD HL,BC
    LD BC,(BF_CHUNK)
    LD A,(BF_MODE)
    CP 1
    JR Z,buf_fill_bytes
    CP 2
    JR Z,buf_compare_bytes
    LD A,(BF_BACKWARD)
    OR A
    JR NZ,buf_copy_backward
    LDIR
    JR buf_transfer_advance
buf_copy_backward:
    LDDR
    JR buf_transfer_advance
buf_fill_bytes:
    EX DE,HL
    LD A,(BF_FILL)
    LD (HL),A
    DEC BC
    LD A,B
    OR C
    JR Z,buf_transfer_advance
    LD D,H
    LD E,L
    INC DE
    LDIR
    JR buf_transfer_advance
buf_compare_bytes:
    LD A,(DE)
    CP (HL)
    JR C,buf_compare_greater
    JR NZ,buf_compare_less
    INC HL
    INC DE
    DEC BC
    LD A,B
    OR C
    JR NZ,buf_compare_bytes
    JR buf_transfer_advance
buf_compare_greater:
    LD A,1
    OR A
    RET
buf_compare_less:
    LD A,255
    OR A
    RET
buf_transfer_advance:
    LD HL,(BF_LEFT)
    LD DE,(BF_CHUNK)
    OR A
    SBC HL,DE
    LD (BF_LEFT),HL
    LD HL,(BF_LEFT+2)
    LD DE,0
    SBC HL,DE
    LD (BF_LEFT+2),HL
    LD HL,BF_WORK_SRC
    CALL buf_step
    LD HL,BF_WORK_DST
    CALL buf_step
    JP buf_transfer_loop

; HL -> position: copy to BF_POS; backwards uses exclusive_end-1.
buf_transfer_pos:
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD A,(BF_BACKWARD)
    OR A
    RET Z
    LD HL,(BF_POS)
    LD A,H
    OR L
    DEC HL
    LD (BF_POS),HL
    RET NZ
    LD HL,(BF_POS+2)
    DEC HL
    LD (BF_POS+2),HL
    RET
buf_limit_chunk:
    LD A,(BF_BACKWARD)
    OR A
    JR NZ,buf_limit_back
    LD HL,4096
    OR A
    SBC HL,DE
    EX DE,HL
    JR buf_chunk_min
buf_limit_back:
    INC DE
buf_chunk_min:
    LD HL,(BF_CHUNK)
    OR A
    SBC HL,DE
    RET C
    LD (BF_CHUNK),DE
    RET

; Advance a resident u32 by the chunk, in the selected direction.
buf_step:
    PUSH HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    PUSH DE
    LD H,B
    LD L,C
    LD BC,(BF_CHUNK)
    LD A,(BF_BACKWARD)
    OR A
    JR NZ,buf_step_back
    ADD HL,BC
    POP DE
    JR NC,buf_step_store
    INC DE
    JR buf_step_store
buf_step_back:
    OR A
    SBC HL,BC
    POP DE
    JR NC,buf_step_store
    DEC DE
buf_step_store:
    LD B,H
    LD C,L
    POP HL
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    LD (HL),E
    INC HL
    LD (HL),D
    RET
buf_add_count:
    PUSH HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    PUSH DE
    LD H,B
    LD L,C
    LD BC,(BF_COUNT)
    ADD HL,BC
    LD B,H
    LD C,L
    POP HL
    LD DE,(BF_COUNT+2)
    ADC HL,DE
    EX DE,HL
    POP HL
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    LD (HL),E
    INC HL
    LD (HL),D
    RET
