; Bounded byte-buffer reuse for scalar32_local_pv. Each call still constructs
; a distinct mutable SV. Six unused bytes in each of 16 ID-cache slots hold
; one owned BUF ID and its length; ordinary ID caching touches only bytes 0..9.
; At most 16 buffers of 0..24 bytes are retained. No SV or Perl object is held.
SI53_SLOT EQU 0xE128
SI53_ID EQU 0xE12A

SI53_FIRST EQU 0xF10A

intern53_enable:
    LD HL,(MM_RAM_COUNT)
    LD DE,64
    OR A
    SBC HL,DE
    RET C
    LD HL,SI53_FIRST
    LD B,16
intern53_reset:
    LD (HL),0
    INC HL
    LD (HL),0
    INC HL
    LD (HL),0
    INC HL
    LD (HL),0
    LD DE,13
    ADD HL,DE
    DJNZ intern53_reset
    LD A,1
    LD (SI53_ENABLED),A
    XOR A
    RET
intern53_slot:
    LD HL,0
    LD (SI53_SLOT),HL
    LD A,(SI53_ENABLED)
    OR A
    JR Z,intern53_miss
    LD BC,(S32_LOCAL_LENGTH)
    LD A,B
    OR A
    JR NZ,intern53_miss
    LD A,C
    CP 25
    JR NC,intern53_miss
    LD HL,S32_BYTES
    LD A,C
    LD B,C
    INC B
    JR intern53_hash_next
intern53_hash:
    RLCA
    XOR (HL)
    INC HL
intern53_hash_next:
    DJNZ intern53_hash
    AND 15
    RLCA
    RLCA
    RLCA
    RLCA
    ADD A,10
    LD L,A
    LD H,0xF1
    LD (SI53_SLOT),HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    EX DE,HL
    LD D,B
    LD E,C
    LD (SI53_ID),HL
    LD (SI53_ID+2),DE
    LD A,H
    OR L
    OR D
    OR E
    JR Z,intern53_miss
    CALL buf_length
    RET C
    LD BC,(S32_LOCAL_LENGTH)
    OR A
    SBC HL,BC
    JR NZ,intern53_miss
    LD A,D
    OR E
    JR NZ,intern53_miss
    LD A,B
    OR C
    JR Z,intern53_hit
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    LD HL,(SI53_ID)
    LD DE,(SI53_ID+2)
    CALL buf_page
    RET C
    PUSH HL
    PUSH DE
    CALL mm_get5
    POP DE
    EX (SP),HL
    PUSH DE
    CALL mm_map5
    POP DE
    LD HL,0x5000
    ADD HL,DE
    LD DE,S32_BYTES
    LD BC,(S32_LOCAL_LENGTH)
intern53_compare:
    LD A,(DE)
    CP (HL)
    JR NZ,intern53_compared
    INC HL
    INC DE
    DEC BC
    LD A,B
    OR C
    JR NZ,intern53_compare
intern53_compared:
    PUSH AF
    POP BC
    POP HL
    CALL mm_map5
    PUSH BC
    POP AF
    JR NZ,intern53_miss
intern53_hit:
    LD HL,(SI53_ID)
    LD DE,(SI53_ID+2)
    CALL buf_retain
    RET C
    LD HL,(SI53_ID)
    LD DE,(SI53_ID+2)
    LD A,1
    OR A
    RET
intern53_miss:
    XOR A
    RET

; S32_NEW_BUFFER already owns a fully initialized buffer. Publication takes
; another owner before replacing the old entry, so a failed retain is safe.
intern53_publish:
    LD HL,(SI53_SLOT)
    LD A,H
    OR L
    RET Z
    LD HL,(S32_NEW_BUFFER)
    LD DE,(S32_NEW_BUFFER+2)
    CALL buf_retain
    RET C
    LD HL,(SI53_SLOT)
    PUSH HL
    CALL named32_read_id
    PUSH DE
    PUSH HL
    LD HL,4
    ADD HL,SP
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD HL,S32_NEW_BUFFER
    LD BC,4
    LDIR
    LD HL,S32_LOCAL_LENGTH
    LD BC,2
    LDIR
    POP HL
    POP DE
    POP BC
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP buf_release

intern53_close:
    LD A,(SI53_ENABLED)
    OR A
    RET Z
    XOR A
    LD (SI53_ENABLED),A
    PUSH IY
    LD IY,SI53_FIRST
    LD B,16
intern53_close_next:
    PUSH BC
    LD L,(IY+0)
    LD H,(IY+1)
    LD E,(IY+2)
    LD D,(IY+3)
    LD (IY+0),0
    LD (IY+1),0
    LD (IY+2),0
    LD (IY+3),0
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,buf_release
    POP BC
    JR C,intern53_close_done
    LD DE,16
    ADD IY,DE
    DJNZ intern53_close_next
intern53_close_done:
    POP IY
    RET
