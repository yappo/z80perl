upper59_lookup:
    LD HL,F52_VALUE
    LD DE,F52_VALUE+1
    LD BC,23
    LD (HL),0
    LDIR
    LD HL,R52_VALUE
    LD DE,F52_VALUE
    LD BC,8
    LDIR
    LD A,1
    LD (F52_COUNT),A
upper59_lookup_table:
    LD HL,R52_VALUE+4
    LD B,4
    XOR A
upper59_lookup_upper:
    OR (HL)
    INC HL
    DJNZ upper59_lookup_upper
    RET NZ
    IN A,(0x9A)
    LD L,A
    IN A,(0x9B)
    LD H,A
    PUSH HL
    LD HL,0
    LD (F52_LOW),HL
    LD A,(X32_OP)
    CP 173
    LD HL,U59_TITLE_COUNT
    JR Z,upper59_lookup_count
    LD HL,U59_UPPER_COUNT
    LD A,(X32_OP)
    CP 168
    JR NZ,upper59_lookup_count
    LD HL,U59_LOWER_COUNT
upper59_lookup_count:
    LD (F52_HIGH),HL
upper59_lookup_search:
    LD HL,(F52_HIGH)
    LD DE,(F52_LOW)
    OR A
    SBC HL,DE
    JR Z,upper59_lookup_return
    SRL H
    RR L
    ADD HL,DE
    LD (F52_MID),HL
    LD A,H
    LD E,A
    LD D,0
    LD A,(X32_OP)
    CP 173
    LD HL,U59_TITLE_PAGE
    JR Z,upper59_lookup_page
    LD HL,U59_UPPER_PAGE
    LD A,(X32_OP)
    CP 168
    JR NZ,upper59_lookup_page
    LD HL,U59_LOWER_PAGE
upper59_lookup_page:
    ADD HL,DE
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,(F52_MID)
    LD H,0
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD DE,0xD000
    ADD HL,DE
    PUSH HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    LD HL,(R52_VALUE+2)
    OR A
    SBC HL,BC
    JR NZ,upper59_lookup_compared
    LD HL,(R52_VALUE)
    OR A
    SBC HL,DE
upper59_lookup_compared:
    POP DE
    JR Z,upper59_lookup_found
    LD HL,(F52_MID)
    JR C,upper59_lookup_lower
    INC HL
    LD (F52_LOW),HL
    JR upper59_lookup_search
upper59_lookup_lower:
    LD (F52_HIGH),HL
    JR upper59_lookup_search
upper59_lookup_found:
    EX DE,HL
    LD DE,4
    ADD HL,DE
    LD DE,F52_VALUE
    LD B,3
    XOR A
    LD (F52_COUNT),A
upper59_lookup_copy:
    PUSH BC
    PUSH HL
    LD C,(HL)
    INC HL
    LD A,(HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    OR C
    POP HL
    JR Z,upper59_lookup_copied
    LD BC,4
    LDIR
    LD A,0
    LD (DE),A
    INC DE
    LD (DE),A
    INC DE
    LD (DE),A
    INC DE
    LD (DE),A
    INC DE
    PUSH HL
    LD HL,F52_COUNT
    INC (HL)
    POP HL
    POP BC
    DJNZ upper59_lookup_copy
    JR upper59_lookup_return
upper59_lookup_copied:
    POP BC
upper59_lookup_return:
    POP HL
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    XOR A
    RET

; pp_uc/pp_lc: bytes use ASCII; flagged PVs use full Unicode case mappings.
; Input remains owned by LEFT/RIGHT. A two-pass traversal sizes the output
; before allocation. No Perl callback is invoked while raw ranges are live.
UC59_INDEX EQU 0xC100
UC59_BYTE EQU 0xC101
semantic32_59_uc:
    CALL upper59_sem_kind
    RET C
    JP semantic32_unary
semantic32_59_uc_call:
    CALL upper59_sem_kind
    RET C
    LD HL,2
    JP semantic59_unary_call
semantic32_59_uc_default:
    CALL upper59_sem_kind
    RET C
    JP semantic32_byte_default
semantic32_59_lc:
    LD A,168
    JP semantic32_unary
semantic32_59_lc_call:
    LD HL,2
    LD A,168
    JP semantic59_unary_call
semantic32_59_lc_default:
    LD A,168
    JP semantic32_byte_default
upper59_sem_kind:
    LD HL,0
    CALL compile32_rhs
    RET C
    LD A,(CC32_FRAME+4)
    OR A
    RET
upper59_run:
    CALL warning41_numeric_pair
    RET C
    OR A
    RET NZ
    CALL run32_pop_left
    RET C
    CALL scalar32_string
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    CALL unicode51_capture
    RET C
    CALL unicode51_bytes
    RET C
    OR A
    JR Z,upper59_mode_ready
    XOR A
    LD (U51_FLAGS),A
upper59_mode_ready:
    XOR A
    LD (U51_PASS),A
    LD HL,0
    LD (U51_OUT),HL
    LD (U51_OUT+2),HL
    LD (U51_NEWBUF),HL
    LD (U51_NEWBUF+2),HL
upper59_next:
    CALL unicode51_next
    JP C,unicode51_transform_failed
    OR A
    JP Z,upper59_end
    LD A,(X32_OP)
    CP 172
    JP Z,quotemeta59_piece
    CP 173
    JR NZ,upper59_character
    LD HL,(U51_BEFORE)
    LD DE,(U51_BEFORE+2)
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,upper59_unmapped
upper59_character:
    LD A,(U51_FLAGS)
    OR A
    JR NZ,upper59_unicode
    LD A,(X32_OP)
    CP 168
    JR Z,lower59_ascii
    LD A,(U50_VALUE)
    CP 97
    JR C,upper59_byte
    CP 123
    JR NC,upper59_byte
    SUB 32
    JR upper59_byte
lower59_ascii:
    LD A,(U50_VALUE)
    CP 65
    JR C,upper59_byte
    CP 91
    JR NC,upper59_byte
    ADD A,32
upper59_byte:
    LD (U50_ENCODED),A
    LD A,1
    LD (U50_LENGTH),A
    CALL upper59_piece
    JP C,unicode51_transform_failed
    JR upper59_next
upper59_unicode:
    LD HL,U50_VALUE
    LD DE,R52_VALUE
    LD BC,8
    LDIR
    CALL upper59_lookup
    XOR A
    LD (UC59_INDEX),A
upper59_mapped:
    LD A,(UC59_INDEX)
    LD L,A
    LD H,0
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD DE,F52_VALUE
    ADD HL,DE
    LD DE,U50_VALUE
    LD BC,8
    LDIR
    XOR A
    LD (U50_MODE),A
    CALL u50_encode
    JP C,unicode51_transform_invalid
    CALL upper59_piece
    JP C,unicode51_transform_failed
    LD A,(UC59_INDEX)
    INC A
    LD (UC59_INDEX),A
    LD B,A
    LD A,(F52_COUNT)
    CP B
    JR NZ,upper59_mapped
    JR upper59_next
upper59_piece:
    LD A,(U51_PASS)
    OR A
    JR NZ,upper59_write
    LD A,(U50_LENGTH)
    LD E,A
    LD D,0
    LD HL,(U51_OUT)
    ADD HL,DE
    LD (U51_OUT),HL
    LD HL,(U51_OUT+2)
    LD DE,0
    ADC HL,DE
    JP C,buf_overflow
    LD (U51_OUT+2),HL
    XOR A
    RET
upper59_write:
    XOR A
    LD (UC59_BYTE),A
upper59_write_byte:
    LD HL,U51_OUT
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(U51_NEWBUF)
    LD DE,(U51_NEWBUF+2)
    CALL buf_page
    RET C
    CALL byte32_map
    PUSH HL
    LD A,(UC59_BYTE)
    LD E,A
    LD D,0
    LD HL,U50_ENCODED
    ADD HL,DE
    LD A,(HL)
    POP HL
    LD (HL),A
    LD HL,U51_OUT
    CALL unicode51_increment
    RET C
    LD A,(UC59_BYTE)
    INC A
    LD (UC59_BYTE),A
    LD B,A
    LD A,(U50_LENGTH)
    CP B
    JR NZ,upper59_write_byte
    XOR A
    RET
upper59_end:
    LD A,(U51_PASS)
    OR A
    JR NZ,upper59_finish
    LD HL,(U51_OUT)
    LD DE,(U51_OUT+2)
    CALL buf_new
    RET C
    LD (U51_NEWBUF),HL
    LD (U51_NEWBUF+2),DE
    CALL unicode51_rewind
    LD HL,0
    LD (U51_OUT),HL
    LD (U51_OUT+2),HL
    LD A,1
    LD (U51_PASS),A
    JP upper59_next
upper59_finish:
    LD A,(X32_OP)
    CP 172
    JR NZ,upper59_finish_value
    LD HL,(U51_OUT)
    LD DE,(U51_OUT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,upper59_finish_value
    LD (U51_FLAGS),A
upper59_finish_value:
    LD HL,(U51_NEWBUF)
    LD DE,(U51_NEWBUF+2)
    CALL sv32_make_pv
    JP C,unicode51_transform_failed
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD A,(U51_FLAGS)
    OR A
    CALL NZ,unicode51_set_utf8
    LD HL,U51_NEWBUF
    CALL unicode51_clear_buf
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    JP run32_push_borrowed

upper59_unmapped:
    LD A,(U51_FLAGS)
    OR A
    LD A,(U50_VALUE)
    JP Z,upper59_byte
    XOR A
    LD (U50_MODE),A
    CALL u50_encode
    JP C,unicode51_transform_invalid
    CALL upper59_piece
    JP C,unicode51_transform_failed
    JP upper59_next
