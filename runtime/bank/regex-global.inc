; SV byte3: bit0 position defined, bit3 previous global match was empty. Bits 1 and 2 hold UTF8 and v-string attributes.
; SV +28: u32 byte offset. Scalar copies do not inherit either attribute.
; The ordinary capture state remains dynamically scoped and independent.
regex37_prepare:
    LD HL,0
    LD (R37_FROM),HL
    LD (R37_FROM+2),HL
    LD (R37_GPOS),HL
    LD (R37_GPOS+2),HL
    XOR A
    LD (R37_SKIP),A
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL sv32_view
    RET C
    LD DE,3
    ADD HL,DE
    LD A,(HL)
    BIT 0,A
    RET Z
    LD B,A
    LD DE,25
    ADD HL,DE
    LD DE,R37_GPOS
    PUSH BC
    LD BC,4
    LDIR
    POP BC
    LD A,(X32_OP+2)
    AND 8
    RET Z
    LD A,B
    AND 8
    LD (R37_SKIP),A
    LD HL,R37_GPOS
    LD DE,R37_FROM
    LD BC,4
    LDIR
    XOR A
    RET
regex37_advance:
    LD A,(X32_OP+2)
    AND 8
    RET Z
    LD HL,0
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),HL
    LD HL,(RX36_MATCH)
    LD DE,(RX36_MATCH+2)
    CALL vec_get
    RET C
    LD DE,RX36_RANGE
    LD BC,8
    LDIR
    LD HL,RX36_RANGE+4
    LD DE,R37_FROM
    LD BC,4
    LDIR
    LD HL,R37_FROM
    LD DE,R37_GPOS
    LD BC,4
    LDIR
    LD HL,(RX36_RANGE)
    LD DE,(RX36_RANGE+4)
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,(RX36_RANGE+2)
    LD DE,(RX36_RANGE+6)
    SBC HL,DE
    LD A,H
    OR L
    OR B
    OR C
    LD A,0
    JR NZ,regex37_nonempty
    LD A,8
regex37_nonempty:
    LD (R37_SKIP),A
    OR 1
    PUSH AF
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL sv32_view
    POP BC
    RET C
    LD DE,3
    ADD HL,DE
    LD A,(HL)
    AND 246
    OR B
    LD (HL),A
    LD DE,25
    ADD HL,DE
    EX DE,HL
    LD HL,R37_FROM
    LD BC,4
    LDIR
    XOR A
    RET
regex37_failed:
    LD A,(X32_OP+2)
    AND 24
    CP 8
    JR Z,regex37_clear_position
    OR A
    RET
regex37_clear_position:
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL sv32_view
    RET C
    LD DE,3
    ADD HL,DE
    LD A,(HL)
    AND 246
    LD (HL),A
    XOR A
    RET

quote37_separator_key:
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_length
    RET C
    LD A,D
    OR E
    OR H
    JR NZ,quote37_not_separator
    LD A,L
    CP 2
    JR NZ,quote37_not_separator
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_page
    RET C
    CALL byte32_map
    LD A,(HL)
    CP 36
    JR NZ,quote37_not_separator
    INC HL
    LD A,(HL)
    CP 34
    JR NZ,quote37_not_separator
    LD A,1
    OR A
    RET
quote37_not_separator:
    XOR A
    RET
quote37_separator_new:
    LD A,32
    LD (S32_BYTES),A
    LD HL,1
    LD (S32_LOCAL_LENGTH),HL
    JP scalar32_local_pv

; Regex modifiers use bit 4; binding access uses that bit for local. Keep
; the operator flags out of the ordinary variable lookup interface.
regex37_implicit_target:
    PUSH IX
    PUSH IY
    ; These OPs use aux for replacement code / modifiers, not a GV.
    LD HL,(X32_OP+24)
    PUSH HL
    LD HL,(X32_OP+26)
    PUSH HL
    LD HL,0
    LD (X32_OP+24),HL
    LD (X32_OP+26),HL
    LD B,A
    LD A,(X32_OP+2)
    PUSH AF
    AND 239
    LD (X32_OP+2),A
    LD A,B
    CALL run32_binding
    PUSH HL
    POP IX
    PUSH DE
    POP IY
    PUSH AF
    POP BC
    POP AF
    LD (X32_OP+2),A
    PUSH BC
    POP AF
    POP HL
    LD (X32_OP+26),HL
    POP HL
    LD (X32_OP+24),HL
    PUSH IX
    POP HL
    PUSH IY
    POP DE
    POP IY
    POP IX
    RET

; Borrow a subject identity and read its current position without selecting a
; new start position. split and substitution give \G different lifetimes.
regex37_subject_gpos:
    PUSH DE
    PUSH HL
    LD A,2
    CALL alias32_resolve
    JR C,regex37_gpos_return
    CALL sv32_view
    JR C,regex37_gpos_return
    LD DE,3
    ADD HL,DE
    BIT 0,(HL)
    JR Z,regex37_gpos_zero
    LD DE,25
    ADD HL,DE
    LD DE,R37_GPOS
    LD BC,4
    LDIR
    XOR A
    JR regex37_gpos_return
regex37_gpos_zero:
    LD HL,0
    LD (R37_GPOS),HL
    LD (R37_GPOS+2),HL
    XOR A
regex37_gpos_return:
    POP HL
    POP DE
    RET
