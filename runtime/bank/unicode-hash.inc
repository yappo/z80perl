; Hash-key BUF flag bit 1 preserves the spelling used for keys(). Ordinary
; PV attributes remain on the SV: shared data is never reinterpreted.
U51_KEY_FLAG EQU 0xE970
U51_KEY_COMPARE_FLAG EQU 0xE971
U51_KEY_CHAR_STATUS EQU 0xE972
U51_KEY_A EQU 0xE980
U51_KEY_B EQU 0xE9A0
U51_KEY_CHAR EQU 0xE9C0

unicode51_key_capture:
    LD A,(S32_CACHE+3)
    AND V51_UTF8
    LD (U51_KEY_FLAG),A
    XOR A
    RET
unicode51_key_share:
    LD A,(BF_CACHE+20)
    AND V51_UTF8
    LD B,A
    LD A,(U51_KEY_FLAG)
    CP B
    RET
unicode51_key_publish:
    LD HL,(S32_NEW_BUFFER)
    LD DE,(S32_NEW_BUFFER+2)
    CALL buf_length
    RET C
    LD A,(U51_KEY_FLAG)
    LD B,A
    LD A,(BF_CACHE+20)
    AND 253
    OR B
    LD (BF_CACHE+20),A
    CALL buf_write_desc
    LD HL,(S32_KEY_RESULT)
    LD DE,(S32_KEY_RESULT+2)
    LD A,(U51_KEY_FLAG)
    OR A
    CALL NZ,unicode51_set_utf8
    RET
; Typed key BUF -> owned PV, preserving the key's UTF-8 attribute.
unicode51_key_pv:
    PUSH DE
    PUSH HL
    CALL buf_length
    LD A,(BF_CACHE+20)
    AND V51_UTF8
    PUSH AF
    POP BC
    POP HL
    POP DE
    PUSH BC
    CALL sv32_make_pv
    POP BC
    RET C
    LD A,B
    OR A
    CALL NZ,unicode51_set_utf8
    RET

; Compare key BUF IDs in H32_KEY/H32_OLD_KEY. Same representation keeps
; the allocation-free byte comparator. Mixed representation walks codepoints.
unicode51_key_match:
    LD HL,(H32_OLD_KEY)
    LD DE,(H32_OLD_KEY+2)
    CALL buf_length
    RET C
    LD A,(BF_CACHE+20)
    AND V51_UTF8
    LD B,A
    LD A,(H51_KEY_FLAGS)
    CP B
    JP NZ,unicode51_key_mixed
    LD BC,(H32_KEY_LENGTH)
    OR A
    SBC HL,BC
    JP NZ,unicode51_key_different
    EX DE,HL
    LD BC,(H32_KEY_LENGTH+2)
    OR A
    SBC HL,BC
    JP NZ,unicode51_key_different
    LD HL,H32_KEY
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,H32_OLD_KEY
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_SRC_POS),HL
    LD (BF_SRC_POS+2),HL
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    LD HL,H32_KEY_LENGTH
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    JP buf_compare
unicode51_key_mixed:
    LD HL,(H32_KEY)
    LD DE,(H32_KEY+2)
    CALL unicode51_key_range
    RET C
    LD HL,U51_RANGE
    LD DE,U51_KEY_A
    LD BC,20
    LDIR
    LD HL,(H32_OLD_KEY)
    LD DE,(H32_OLD_KEY+2)
    CALL unicode51_key_range
    RET C
    LD HL,U51_RANGE
    LD DE,U51_KEY_B
    LD BC,20
    LDIR
unicode51_key_loop:
    LD HL,U51_KEY_A
    LD DE,U51_RANGE
    LD BC,20
    LDIR
    LD HL,0
    LD (U51_READ_LEFT),HL
    CALL unicode51_next
    RET C
    LD (U51_KEY_CHAR_STATUS),A
    LD HL,U50_VALUE
    LD DE,U51_KEY_CHAR
    LD BC,8
    LDIR
    LD HL,U51_RANGE
    LD DE,U51_KEY_A
    LD BC,20
    LDIR
    LD HL,U51_KEY_B
    LD DE,U51_RANGE
    LD BC,20
    LDIR
    LD HL,0
    LD (U51_READ_LEFT),HL
    CALL unicode51_next
    RET C
    LD B,A
    LD A,(U51_KEY_CHAR_STATUS)
    CP B
    JR NZ,unicode51_key_different
    OR A
    RET Z
    LD HL,U50_VALUE
    LD DE,U51_KEY_CHAR
    LD B,8
unicode51_key_char_loop:
    LD A,(DE)
    CP (HL)
    JR NZ,unicode51_key_different
    INC HL
    INC DE
    DJNZ unicode51_key_char_loop
    LD HL,U51_RANGE
    LD DE,U51_KEY_B
    LD BC,20
    LDIR
    JR unicode51_key_loop
unicode51_key_different:
    LD A,1
    OR A
    RET
unicode51_key_range:
    LD (U51_RANGE),HL
    LD (U51_RANGE+2),DE
    CALL buf_length
    RET C
    LD (U51_RANGE+8),HL
    LD (U51_RANGE+10),DE
    LD A,(BF_CACHE+20)
    AND V51_UTF8
    LD (U51_FLAGS),A
    LD HL,0
    LD (U51_RANGE+4),HL
    LD (U51_RANGE+6),HL
    JP unicode51_rewind

; Replace the stored representation as well as the value. Both new owners
; are retained before publication; old owners are dropped afterwards.
unicode51_key_replace:
    LD HL,(H32_KEY)
    LD DE,(H32_KEY+2)
    CALL buf_retain
    JP C,hv32_value_rollback
    LD HL,H32_KEY
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,H32_VALUE
    LD DE,VC_ITEM+4
    LD BC,4
    LDIR
    CALL hv32_write_entry
    JP C,hv32_key_rollback
    LD HL,(H32_OLD_KEY)
    LD DE,(H32_OLD_KEY+2)
    CALL buf_release
    RET C
    LD HL,(H32_OLD_VALUE)
    LD DE,(H32_OLD_VALUE+2)
    JP sv32_release

unicode51_key_ensure:
    LD HL,(H32_KEY)
    LD DE,(H32_OLD_KEY)
    OR A
    SBC HL,DE
    JR NZ,unicode51_key_update
    LD HL,(H32_KEY+2)
    LD DE,(H32_OLD_KEY+2)
    OR A
    SBC HL,DE
    RET Z
unicode51_key_update:
    LD HL,(H32_KEY)
    LD DE,(H32_KEY+2)
    CALL buf_retain
    RET C
    LD HL,H32_KEY
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,H32_OLD_VALUE
    LD DE,VC_ITEM+4
    LD BC,4
    LDIR
    CALL hv32_write_entry
    JR C,unicode51_key_update_failed
    LD HL,(H32_OLD_KEY)
    LD DE,(H32_OLD_KEY+2)
    JP buf_release
unicode51_key_update_failed:
    PUSH AF
    LD HL,(H32_KEY)
    LD DE,(H32_KEY+2)
    CALL buf_release
    POP AF
    RET

; Print's indirect handle must be followed by a term. Word operators are
; operators here, not the first word of an output expression.
U51_WORDOP_TEXT EQU 0xE9D0
U51_WORDOP_LENGTH EQU 0xE9D8
U51_WORDOP_MARK EQU 0xE9E0
unicode51_print_word:
    LD HL,CC32_POSITION
    LD DE,U51_WORDOP_MARK
    LD BC,12
    LDIR
    XOR A
    LD (U51_WORDOP_LENGTH),A
unicode51_print_scan:
    CALL source32_peek
    JR C,unicode51_print_scan_done
    CP 97
    JR C,unicode51_print_scan_done
    CP 123
    JR NC,unicode51_print_scan_done
    PUSH AF
    LD A,(U51_WORDOP_LENGTH)
    CP 8
    JR NC,unicode51_print_long
    LD E,A
    LD D,0
    LD HL,U51_WORDOP_TEXT
    ADD HL,DE
    POP AF
    LD (HL),A
    LD A,(U51_WORDOP_LENGTH)
    INC A
    LD (U51_WORDOP_LENGTH),A
    CALL source32_take
    JR unicode51_print_scan
unicode51_print_long:
    POP AF
unicode51_print_term:
    LD A,1
    JR unicode51_print_restore
unicode51_print_scan_done:
    ; Digits, underscores, high bytes and colons make a longer identifier.
    CP 95
    JR Z,unicode51_print_term
    CP 58
    JR Z,unicode51_print_term
    CP 128
    JR NC,unicode51_print_term
    CP 48
    JR C,unicode51_print_compare
    CP 58
    JR C,unicode51_print_term
unicode51_print_compare:
    LD IX,unicode51_print_operators
unicode51_print_operator:
    LD A,(IX+0)
    OR A
    JR Z,unicode51_print_term
    LD B,A
    LD A,(U51_WORDOP_LENGTH)
    CP B
    JR NZ,unicode51_print_skip
    PUSH IX
    POP DE
    INC DE
    LD HL,U51_WORDOP_TEXT
unicode51_print_equal:
    LD A,(DE)
    CP (HL)
    JR NZ,unicode51_print_skip
    INC HL
    INC DE
    DJNZ unicode51_print_equal
    XOR A
    JR unicode51_print_restore
unicode51_print_skip:
    LD E,(IX+0)
    LD D,0
    INC DE
    ADD IX,DE
    JR unicode51_print_operator
unicode51_print_restore:
    PUSH AF
    LD HL,U51_WORDOP_MARK
    LD DE,CC32_POSITION
    LD BC,12
    LDIR
    XOR A
    LD (CC32_CACHE_VALID),A
    POP AF
    OR A
    RET
unicode51_print_operators:
    DB 2,"eq",2,"ne",2,"lt",2,"le",2,"gt",2,"ge",3,"cmp",1,"x",3,"and",2,"or",3,"xor"
    DB 2,"if",6,"unless",5,"while",5,"until",3,"for",7,"foreach",0
