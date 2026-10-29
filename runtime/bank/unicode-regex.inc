; M52: byte positions inside the regex graph, decoded characters at atoms.
; These cells belong to the compiler/matcher's private C page. Unicode's
; shared codec workspace is used synchronously and never held over callbacks.
R52_UTF8 EQU 0xC020
R52_WIDTH EQU 0xC021
R52_WIDE EQU 0xC022
R52_UNICODE EQU 0xC023
R52_VALUE EQU 0xC180
R52_PREVIOUS EQU 0xC188
R52_CLASS_START EQU 0xC190
R52_COMPARE EQU 0xC198
regex52_raw:
    XOR A
    LD (R52_WIDE),A
    LD A,1
    LD (R52_WIDTH),A
    LD A,(R52_UTF8)
    OR A
    JR NZ,regex52_decode
    CALL regex36_raw_byte
    RET C
    LD B,A
    LD HL,R52_VALUE
    LD DE,R52_VALUE+1
    LD BC,7
    LD (HL),0
    LDIR
    LD A,(R36_CHAR)
    LD (R52_VALUE),A
    OR A
    RET
regex52_decode:
    LD HL,R36_SOURCE
    LD DE,U51_RANGE
    LD BC,12
    LDIR
    LD HL,R36_POS
    LD DE,U51_POS
    LD BC,4
    LDIR
    LD HL,0
    LD (U51_READ_LEFT),HL
    LD A,V51_UTF8
    LD (U51_FLAGS),A
    CALL unicode51_next
    RET C
    LD (R36_SEEN),A
    OR A
    RET Z
    LD A,(U50_LENGTH)
    LD (R52_WIDTH),A
    LD HL,U50_VALUE
    LD DE,R52_VALUE
    LD BC,8
    LDIR
    LD HL,R52_VALUE+1
    LD B,7
    XOR A
regex52_high:
    OR (HL)
    INC HL
    DJNZ regex52_high
    JR Z,regex52_byte_value
    LD A,1
    LD (R52_WIDE),A
    LD A,255
    JR regex52_char_ready
regex52_byte_value:
    LD A,(R52_VALUE)
regex52_char_ready:
    LD (R36_CHAR),A
    OR A
    RET
regex52_take:
    LD A,(R52_WIDTH)
    LD E,A
    LD D,0
    LD HL,(R36_POS)
    ADD HL,DE
    LD (R36_POS),HL
    LD HL,(R36_POS+2)
    LD DE,0
    ADC HL,DE
    LD (R36_POS+2),HL
    RET NC
    JP buf_overflow
regex52_atom_emit:
    LD A,C
    CP 1
    JP NZ,regex36_atom_emit_byte
    LD A,(R52_WIDE)
    OR A
    JP Z,regex36_atom_emit_byte
    CALL regex36_clear_node
    LD A,20
    LD (R36_NODE),A
    LD HL,R52_VALUE
    LD DE,R36_NODE+24
    LD BC,8
    LDIR
    JP regex36_emit
regex52_class_start:
    LD HL,R52_CLASS_START
    LD DE,R52_CLASS_START+1
    LD BC,7
    LD (HL),0
    LDIR
    LD A,(R36_NODE)
    CP 20
    JR Z,regex52_class_wide_start
    LD A,(R36_NODE+2)
    LD (R52_CLASS_START),A
    RET
regex52_class_wide_start:
    LD HL,R36_NODE+24
    LD DE,R52_CLASS_START
    LD BC,8
    LDIR
    RET
; Range nodes use +24 for first code point and +12 for last. No repetition
; fields are needed on a range node. Keep right+8 for the class linked list.
regex52_class_range:
    LD A,(R36_NODE)
    CP 20
    JR Z,regex52_range_end_wide
    LD HL,R36_NODE+24
    LD DE,R36_NODE+25
    LD BC,7
    LD (HL),0
    LDIR
    LD A,(R36_NODE+2)
    LD (R36_NODE+24),A
regex52_range_end_wide:
    LD HL,R36_NODE+24
    LD DE,R36_NODE+12
    LD BC,8
    LDIR
    LD HL,R52_CLASS_START+7
    LD DE,R36_NODE+19
    CALL regex52_compare64
    JR C,regex52_range_valid
    JP NZ,regex36_syntax
regex52_range_valid:
    LD HL,R52_CLASS_START
    LD DE,R36_NODE+24
    LD BC,8
    LDIR
    LD A,21
    LD (R36_NODE),A
    XOR A
    RET
; Unsigned eight-byte comparison, HL/DE point at high bytes. Z equality,
; carry means HL's integer is smaller. Only the pointer registers and B change.
regex52_compare64:
    LD B,8
regex52_compare_next:
    LD A,(DE)
    LD C,A
    LD A,(HL)
    CP C
    RET NZ
    DEC HL
    DEC DE
    DJNZ regex52_compare_next
    RET
regex52_character:
    LD A,(R52_UNICODE)
    OR A
    JR Z,regex52_character_plain
    LD A,(RM36_NODE+1)
    AND 1
    JR Z,regex52_character_plain
    LD A,(RM36_NODE)
    CP 1
    JP Z,regex52_class_fold
    CP 20
    JP Z,regex52_class_fold
    CP 21
    JP Z,regex52_class_fold
regex52_character_plain:
    LD A,(RM36_NODE)
    CP 20
    JR Z,regex52_wide_literal
    CP 21
    JR Z,regex52_range
    CP 1
    JR NZ,regex52_nonliteral
    LD A,(R52_WIDE)
    OR A
    JP Z,match36_character_byte
    JP match36_false
regex52_nonliteral:
    CP 18
    JR NZ,regex52_character_old
    LD A,(R52_WIDE)
    OR A
    JP NZ,match36_false
regex52_character_old:
    JP match36_character_byte
regex52_wide_literal:
    LD HL,R52_VALUE+7
    LD DE,RM36_NODE+31
    CALL regex52_compare64
    JP Z,match36_true
    JP match36_false
regex52_range:
    ; Preserve the existing ASCII /i range semantics after widening nodes.
    LD A,(RM36_NODE+1)
    AND 1
    JR Z,regex52_range_plain
    LD HL,R52_VALUE+1
    LD B,7
    XOR A
regex52_range_subject_high:
    OR (HL)
    INC HL
    DJNZ regex52_range_subject_high
    JR NZ,regex52_range_plain
    LD HL,RM36_NODE+25
    LD B,7
    XOR A
regex52_range_first_high:
    OR (HL)
    INC HL
    DJNZ regex52_range_first_high
    JR NZ,regex52_range_plain
    LD HL,RM36_NODE+13
    LD B,7
    XOR A
regex52_range_last_high:
    OR (HL)
    INC HL
    DJNZ regex52_range_last_high
    JR NZ,regex52_range_plain
    LD A,(RM36_NODE+24)
    CP 128
    JR NC,regex52_range_plain
    LD (RM36_NODE+2),A
    LD A,(RM36_NODE+12)
    CP 128
    JR NC,regex52_range_plain
    LD (RM36_NODE+3),A
    JP match36_range
regex52_range_plain:
    LD HL,R52_VALUE+7
    LD DE,RM36_NODE+31
    CALL regex52_compare64
    JP C,match36_false
    LD HL,R52_VALUE+7
    LD DE,RM36_NODE+19
    CALL regex52_compare64
    JP C,match36_true
    JP Z,match36_true
    JP match36_false
regex52_predicate:
    LD A,(R52_UNICODE)
    OR A
    RET Z
    LD A,(RM36_NODE+2)
    OR 32
    CP 100
    LD HL,U51_DECIMAL_NUMBER_PAGE
    LD DE,U51_DECIMAL_NUMBER_COUNT
    JR Z,regex52_property
    CP 115
    LD HL,U51_WHITE_SPACE_PAGE
    LD DE,U51_WHITE_SPACE_COUNT
    JR Z,regex52_property
regex52_word:
    LD A,(R36_SEEN)
    OR A
    RET Z
    LD HL,U51_WORD_PAGE
    LD DE,U51_WORD_COUNT
regex52_property:
    LD (U50_PROP_PAGE),HL
    LD (U50_PROP_COUNT),DE
    LD HL,R52_VALUE+4
    LD B,4
    XOR A
regex52_property_high:
    OR (HL)
    INC HL
    DJNZ regex52_property_high
    JR NZ,regex52_property_no
    LD HL,R52_VALUE
    LD DE,U50_PROP_VALUE
    LD BC,4
    LDIR
    JP u50_property
regex52_property_no:
    XOR A
    RET
regex52_next_start:
    LD HL,RM36_START
    LD DE,R36_POS
    LD BC,4
    LDIR
    CALL regex52_raw
    RET C
    CALL regex52_take
    RET C
    LD HL,R36_POS
    LD DE,RM36_START
    LD BC,4
    LDIR
    XOR A
    RET
regex52_decrement:
    CALL match36_decrement_byte
    LD A,(R52_UTF8)
    OR A
    RET Z
regex52_previous_byte:
    CALL regex36_raw_byte
    RET C
    AND 0xC0
    CP 0x80
    RET NZ
    CALL match36_decrement_byte
    JR regex52_previous_byte
R52_HEX EQU 0xC1A0
regex52_hex:
    LD HL,R52_HEX
    CALL u64_zero
    XOR A
    LD (R36_HEX_BRACE),A
    LD (R36_HEX_COUNT),A
    CALL regex36_raw
    RET C
    CP 123
    JR NZ,regex52_hex_next
    LD A,1
    LD (R36_HEX_BRACE),A
    CALL regex36_take
    RET C
regex52_hex_next:
    CALL regex36_raw
    RET C
    CP 48
    JR C,regex52_hex_end
    CP 58
    JR C,regex52_hex_decimal
    OR 32
    CP 97
    JR C,regex52_hex_end
    CP 103
    JR NC,regex52_hex_end
    SUB 87
    JR regex52_hex_digit
regex52_hex_decimal:
    SUB 48
regex52_hex_digit:
    PUSH AF
    LD C,4
regex52_hex_shift:
    PUSH BC
    LD HL,R52_HEX
    CALL u64_left
    POP BC
    JR C,regex52_hex_overflow
    DEC C
    JR NZ,regex52_hex_shift
    POP AF
    LD HL,R52_HEX
    OR (HL)
    LD (HL),A
    LD A,(R36_HEX_COUNT)
    CP 2
    JR NC,regex52_hex_counted
    INC A
    LD (R36_HEX_COUNT),A
regex52_hex_counted:
    CALL regex36_take
    RET C
    LD A,(R36_HEX_BRACE)
    OR A
    JR NZ,regex52_hex_next
    LD A,(R36_HEX_COUNT)
    CP 2
    JR C,regex52_hex_next
    JR regex52_hex_emit
regex52_hex_end:
    LD A,(R36_HEX_BRACE)
    OR A
    JR Z,regex52_hex_emit
    LD A,(R36_HEX_COUNT)
    OR A
    JP Z,regex36_syntax
    LD A,(R36_CHAR)
    CP 125
    JP NZ,regex36_syntax
    CALL regex36_take
    RET C
regex52_hex_emit:
    LD A,(R52_HEX+7)
    BIT 7,A
    JP NZ,regex36_syntax
    LD HL,R52_HEX
    LD DE,R52_VALUE
    LD BC,8
    LDIR
    LD HL,R52_VALUE+1
    LD B,7
    XOR A
regex52_hex_high:
    OR (HL)
    INC HL
    DJNZ regex52_hex_high
    LD (R52_WIDE),A
    LD A,(R52_VALUE)
    LD B,A
    LD C,1
    JP regex36_atom_emit
regex52_hex_overflow:
    POP AF
    JP regex36_syntax
