; Byte transliteration uses a private 4 KiB work page. The device only maps
; pages: range expansion, mapping, counting, deletion and squeezing are Z80.
TR37_INPUT EQU 0xEEC4
TR37_COUNT_OUT EQU 0xEED4
TR37_IDENTITY_OUT EQU 0xEED8
TR37_MODE EQU 0xC064
TR37_SOURCE EQU 0xC000
TR37_SEARCH EQU 0xC00C
TR37_REPLACE EQU 0xC018
TR37_SEARCH_VECTOR EQU 0xC024
TR37_REPLACE_VECTOR EQU 0xC028
TR37_OUTPUT EQU 0xC02C
TR37_PAGE EQU 0xC030
TR37_FLAGS EQU 0xC032
TR37_ERROR EQU 0xC033
TR37_VECTOR EQU 0xC034
TR37_RANGE EQU 0xC038
TR37_POS EQU 0xC044
TR37_LITERAL EQU 0xC048
TR37_CHAR EQU 0xC049
TR37_FIRST EQU 0xC04A
TR37_LAST EQU 0xC04B
TR37_REPLACE_INDEX EQU 0xC04C
TR37_REPLACE_LENGTH EQU 0xC050
TR37_INDEX EQU 0xC054
TR37_COUNT EQU 0xC058
TR37_WRITTEN EQU 0xC05C
TR37_PREVIOUS EQU 0xC060
TR37_SQUEEZING EQU 0xC061
TR37_HEX EQU 0xC062
TR37_DIGITS EQU 0xC063
TR37_READ_PAGE EQU 0xC068
TR37_WRITE_PAGE EQU 0xC06A
TR37_READ_VALID EQU 0xC06C
TR37_WRITE_VALID EQU 0xC06D
TR37_READ_OFFSET EQU 0xC06E
TR37_WRITE_OFFSET EQU 0xC070
TR37_TABLE EQU 0xC100
run37_translate:
    CALL run32_pop_right
    RET C
    LD A,(X32_OP+2)
    AND 1
    JR NZ,translate37_default
    CALL run32_pop_left
    RET C
    JR translate37_target
translate37_default:
    LD A,1
    CALL regex37_implicit_target
    RET C
    CALL sv32_retain
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
translate37_target:
    LD A,(X32_OP+24)
    AND 192
    LD A,1
    JR Z,translate37_target_mode
    INC A
translate37_target_mode:
    CALL alias32_resolve
    RET C
    CALL sv32_retain
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    RET C
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    CALL scalar32_string
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    LD HL,X32_LEFT
    LD DE,TR37_INPUT
    LD BC,4
    LDIR
    LD HL,X32_RIGHT
    LD BC,4
    LDIR
    XOR A
    LD (TR37_INPUT+13),A
    LD A,(X32_OP+24)
    LD (TR37_INPUT+12),A
    CALL translate37_bytes
    RET C
    PUSH DE
    PUSH HL
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    POP HL
    POP DE
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    RET C
    LD A,(X32_OP+24)
    BIT 6,A
    JR NZ,translate37_return_copy
    BIT 7,A
    JR NZ,translate37_return_count
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL pv32_capture
    RET C
    LD HL,(P32_LEFT+8)
    LD DE,(P32_LEFT+10)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,translate37_return_count
    LD HL,X32_RIGHT
    LD DE,V32_SOURCE_ID
    LD BC,4
    LDIR
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    CALL sv32_assign
    RET C
translate37_return_count:
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
    LD BC,(TR37_COUNT_OUT)
    LD A,(X32_OP+2)
    AND 2
    JR Z,translate37_number
    LD HL,(TR37_COUNT_OUT+2)
    LD A,H
    OR L
    OR B
    OR C
    LD BC,0
    JR NZ,translate37_boolean
    INC BC
translate37_boolean:
    CALL substitute37_count_value
    RET C
    JP run32_push_owned
translate37_number:
    LD HL,(TR37_COUNT_OUT)
    LD DE,(TR37_COUNT_OUT+2)
    CALL n39_from_u32
    CALL n39_make
    RET C
    JP run32_push_owned
translate37_return_copy:
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    PUSH DE
    PUSH HL
    LD HL,0
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),HL
    POP HL
    POP DE
    JP run32_push_owned
translate37_bytes:
    PUSH IX
    PUSH IY
    CALL exec32_mapping
    PUSH HL
    CALL mm_page_alloc
    JP C,translate37_no_page
    LD (R36_ACTIVE_PAGE),HL
    LD A,3
    LD (R36_ACTIVE_MODE),A
    PUSH HL
    CALL exec32_map
    LD HL,0xC000
    LD DE,0xC001
    LD BC,0x2FF
    LD (HL),0
    LDIR
    POP HL
    LD (TR37_PAGE),HL
    LD A,(TR37_INPUT+12)
    LD (TR37_FLAGS),A
    LD A,(TR37_INPUT+13)
    LD (TR37_MODE),A
    LD HL,(TR37_INPUT)
    LD DE,(TR37_INPUT+2)
    CALL pv32_capture
    JP C,translate37_done
    LD HL,P32_LEFT
    LD DE,TR37_SOURCE
    LD BC,12
    LDIR
    LD HL,(TR37_INPUT+4)
    LD DE,(TR37_INPUT+6)
    CALL pv32_capture
    JP C,translate37_done
    LD HL,P32_LEFT
    LD DE,TR37_SEARCH
    LD BC,12
    LDIR
    LD A,(TR37_MODE)
    OR A
    JP Z,translate37_load_table
    LD HL,(TR37_INPUT+8)
    LD DE,(TR37_INPUT+10)
    CALL pv32_capture
    JP C,translate37_done
    LD HL,P32_LEFT
    LD DE,TR37_REPLACE
    LD BC,12
    LDIR
    LD BC,1
    CALL vec_new
    JP C,translate37_done
    LD (TR37_SEARCH_VECTOR),HL
    LD (TR37_SEARCH_VECTOR+2),DE
    LD (TR37_VECTOR),HL
    LD (TR37_VECTOR+2),DE
    LD HL,TR37_SEARCH
    LD DE,TR37_RANGE
    LD BC,12
    LDIR
    LD A,(TR37_FLAGS)
    AND 8
    LD (TR37_LITERAL),A
    CALL translate37_decode
    JP C,translate37_done
    LD BC,1
    CALL vec_new
    JP C,translate37_done
    LD (TR37_REPLACE_VECTOR),HL
    LD (TR37_REPLACE_VECTOR+2),DE
    LD (TR37_VECTOR),HL
    LD (TR37_VECTOR+2),DE
    LD HL,TR37_REPLACE
    LD DE,TR37_RANGE
    LD BC,12
    LDIR
    LD A,(TR37_FLAGS)
    AND 16
    LD (TR37_LITERAL),A
    CALL translate37_decode
    JP C,translate37_done
    LD HL,(TR37_REPLACE_VECTOR)
    LD DE,(TR37_REPLACE_VECTOR+2)
    CALL vec_length
    JP C,translate37_done
    LD (TR37_REPLACE_LENGTH),HL
    LD (TR37_REPLACE_LENGTH+2),DE
    CALL translate37_mapping
    JP C,translate37_done
    CALL translate37_identical
    LD (TR37_IDENTITY_OUT),A
    LD HL,512
    LD DE,0
    CALL buf_new
    JP C,translate37_done
    LD (TR37_OUTPUT),HL
    LD (TR37_OUTPUT+2),DE
    PUSH DE
    PUSH HL
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    POP HL
    POP DE
    CALL buf_page
    JP C,translate37_done
    CALL byte32_map
    EX DE,HL
    LD HL,TR37_TABLE
    LD BC,512
    LDIR
    LD HL,512
    LD (TR37_WRITTEN),HL
    LD HL,0
    LD (TR37_WRITTEN+2),HL
    JP translate37_make_result
translate37_load_table:
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    LD HL,(TR37_SEARCH)
    LD DE,(TR37_SEARCH+2)
    CALL buf_page
    JP C,translate37_done
    CALL byte32_map
    LD DE,TR37_TABLE
    LD BC,512
    LDIR
    LD HL,(TR37_SOURCE+8)
    LD DE,(TR37_SOURCE+10)
    CALL buf_new
    JP C,translate37_done
    LD (TR37_OUTPUT),HL
    LD (TR37_OUTPUT+2),DE
    CALL translate37_run
    JP C,translate37_done
translate37_make_result:
    LD HL,(TR37_OUTPUT)
    LD DE,(TR37_OUTPUT+2)
    CALL sv32_make_pv
    JP C,translate37_done
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD DE,16
    ADD HL,DE
    EX DE,HL
    LD HL,TR37_WRITTEN
    LD BC,4
    LDIR
    POP HL
    POP DE
    JR translate37_result
translate37_done:
    LD HL,0
    LD DE,0
translate37_result:
    PUSH DE
    PUSH HL
    PUSH AF
    LD HL,TR37_COUNT
    LD DE,TR37_COUNT_OUT
    LD BC,4
    LDIR
    LD HL,(TR37_SEARCH_VECTOR)
    LD DE,(TR37_SEARCH_VECTOR+2)
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,vec_delete
    LD HL,(TR37_REPLACE_VECTOR)
    LD DE,(TR37_REPLACE_VECTOR+2)
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,vec_delete
    LD HL,(TR37_OUTPUT)
    LD DE,(TR37_OUTPUT+2)
    CALL buf_release
    LD HL,(TR37_PAGE)
    CALL mm_page_free
    LD HL,0
    LD (R36_ACTIVE_PAGE),HL
    POP AF
    POP BC
    POP DE
    POP HL
    PUSH DE
    PUSH BC
    PUSH AF
    CALL exec32_map
    POP AF
    POP HL
    POP DE
    POP IY
    POP IX
    RET
translate37_no_page:
    POP HL
    POP IY
    POP IX
    RET
translate37_raw:
    LD HL,TR37_RANGE
    LD DE,TR37_POS
    JP format32_read
translate37_take:
    CALL translate37_raw
    RET C
    PUSH AF
    LD HL,TR37_POS
    CALL run32_inc_cell
    POP BC
    RET C
    LD A,B
    OR A
    RET
translate37_decode:
    LD HL,0
    LD (TR37_POS),HL
    LD (TR37_POS+2),HL
translate37_decode_next:
    CALL translate37_raw
    RET C
    LD A,(FM32_SEEN)
    OR A
    RET Z
    CALL translate37_character
    RET C
    LD (TR37_FIRST),A
    LD A,(TR37_LITERAL)
    OR A
    JR NZ,translate37_one
    CALL translate37_raw
    RET C
    CP 45
    JR NZ,translate37_one
    CALL translate37_take
    RET C
    CALL translate37_raw
    RET C
    LD A,(FM32_SEEN)
    OR A
    JR Z,translate37_trailing_hyphen
    CALL translate37_character
    RET C
    LD (TR37_LAST),A
    LD B,A
    LD A,(TR37_FIRST)
    CP B
    JP NC,translate37_range_equal
translate37_range_next:
    CALL translate37_emit
    RET C
    LD A,(TR37_FIRST)
    INC A
    LD (TR37_FIRST),A
    LD B,A
    LD A,(TR37_LAST)
    CP B
    LD A,B
    JR NZ,translate37_range_next
translate37_range_equal:
    JP C,regex36_syntax
    LD A,(TR37_FIRST)
    LD B,A
    LD A,(TR37_LAST)
    CP B
    JP C,regex36_syntax
translate37_one:
    LD A,(TR37_FIRST)
    CALL translate37_emit
    RET C
    JR translate37_decode_next
translate37_trailing_hyphen:
    LD A,(TR37_FIRST)
    CALL translate37_emit
    RET C
    LD A,45
    CALL translate37_emit
    RET C
    JR translate37_decode_next
translate37_emit:
    LD (VC_ITEM),A
    LD HL,(TR37_VECTOR)
    LD DE,(TR37_VECTOR+2)
    JP vec_append
translate37_character:
    CALL translate37_take
    RET C
    CP 92
    JR Z,translate37_backslash
    OR A
    RET
translate37_backslash:
    CALL translate37_raw
    RET C
    LD B,A
    LD A,(TR37_LITERAL)
    OR A
    LD A,B
    JR Z,translate37_escape
    CP 92
    JP Z,translate37_take
    LD A,92
    OR A
    RET
translate37_escape:
    CALL translate37_take
    RET C
    CP 120
    JP Z,translate37_hex
    CP 99
    JR Z,translate37_control
    CP 48
    JR C,translate37_escape_named
    CP 56
    JP C,translate37_octal
translate37_escape_named:
    LD B,A
    LD HL,translate37_escape_table
    LD C,7
translate37_escape_next:
    LD A,(HL)
    INC HL
    CP B
    JR Z,translate37_escape_found
    INC HL
    DEC C
    JR NZ,translate37_escape_next
    LD A,B
    OR A
    RET
translate37_escape_found:
    LD A,(HL)
    OR A
    RET
translate37_escape_table:
    DB 110,10,114,13,116,9,102,12,98,8,97,7,101,27
translate37_control:
    CALL translate37_take
    RET C
    AND 31
    RET
translate37_octal:
    SUB 48
    LD (TR37_HEX),A
    LD A,2
    LD (TR37_DIGITS),A
translate37_octal_next:
    CALL translate37_raw
    RET C
    CP 48
    JR C,translate37_number_ready
    CP 56
    JR NC,translate37_number_ready
    SUB 48
    PUSH AF
    CALL translate37_take
    POP BC
    RET C
    LD A,(TR37_HEX)
    ADD A,A
    ADD A,A
    ADD A,A
    OR B
    LD (TR37_HEX),A
    LD HL,TR37_DIGITS
    DEC (HL)
    JR NZ,translate37_octal_next
translate37_number_ready:
    LD A,(TR37_HEX)
    OR A
    RET
translate37_hex:
    XOR A
    LD (TR37_HEX),A
    CALL translate37_raw
    RET C
    CP 123
    LD A,2
    LD (TR37_DIGITS),A
    JR NZ,translate37_hex_next
    CALL translate37_take
    RET C
    LD A,255
    LD (TR37_DIGITS),A
translate37_hex_next:
    CALL translate37_raw
    RET C
    CP 48
    JR C,translate37_hex_end
    CP 58
    JR C,translate37_hex_decimal
    OR 32
    CP 97
    JR C,translate37_hex_end
    CP 103
    JR NC,translate37_hex_end
    SUB 87
    JR translate37_hex_digit
translate37_hex_decimal:
    SUB 48
translate37_hex_digit:
    PUSH AF
    CALL translate37_take
    POP BC
    RET C
    LD A,(TR37_HEX)
    AND 240
    JP NZ,regex36_syntax
    LD A,(TR37_HEX)
    ADD A,A
    ADD A,A
    ADD A,A
    ADD A,A
    OR B
    LD (TR37_HEX),A
    LD A,(TR37_DIGITS)
    CP 255
    JR Z,translate37_hex_next
    DEC A
    LD (TR37_DIGITS),A
    JR NZ,translate37_hex_next
    JR translate37_number_ready
translate37_hex_end:
    LD A,(TR37_DIGITS)
    CP 255
    JR NZ,translate37_number_ready
    CALL translate37_take
    RET C
    CP 125
    JP NZ,regex36_syntax
    JR translate37_number_ready
; Mark search bytes, and assign replacements in source-list order. Repeated
; search bytes keep their first mapping, but still consume replacement slots.
translate37_mapping:
    LD HL,0
    LD (TR37_INDEX),HL
    LD (TR37_INDEX+2),HL
    LD (TR37_REPLACE_INDEX),HL
    LD (TR37_REPLACE_INDEX+2),HL
translate37_search_next:
    LD HL,TR37_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(TR37_SEARCH_VECTOR)
    LD DE,(TR37_SEARCH_VECTOR+2)
    CALL vec_length
    RET C
    LD BC,(TR37_INDEX)
    OR A
    SBC HL,BC
    LD BC,(TR37_INDEX+2)
    EX DE,HL
    SBC HL,BC
    JP C,mm_range
    LD A,H
    OR L
    OR D
    OR E
    JR Z,translate37_complement
    LD HL,(TR37_SEARCH_VECTOR)
    LD DE,(TR37_SEARCH_VECTOR+2)
    CALL vec_get
    RET C
    LD A,(HL)
    LD (TR37_CHAR),A
    CALL translate37_table
    INC HL
    LD A,(HL)
    OR A
    JR NZ,translate37_duplicate
    LD (HL),1
    LD A,(TR37_FLAGS)
    AND 1
    CALL Z,translate37_select
    RET C
translate37_duplicate:
    LD HL,TR37_REPLACE_INDEX
    CALL run32_inc_cell
    RET C
    LD HL,TR37_INDEX
    CALL run32_inc_cell
    RET C
    JR translate37_search_next
translate37_complement:
    LD A,(TR37_FLAGS)
    AND 1
    RET Z
    LD HL,0
    LD (TR37_REPLACE_INDEX),HL
    LD (TR37_REPLACE_INDEX+2),HL
    XOR A
    LD (TR37_CHAR),A
translate37_complement_next:
    CALL translate37_table
    INC HL
    LD A,(HL)
    OR A
    JR Z,translate37_complement_select
    LD (HL),0
    JR translate37_complement_done
translate37_complement_select:
    CALL translate37_select
    RET C
    LD HL,TR37_REPLACE_INDEX
    CALL run32_inc_cell
    RET C
translate37_complement_done:
    LD HL,TR37_CHAR
    INC (HL)
    JR NZ,translate37_complement_next
    XOR A
    RET
translate37_table:
    LD A,(TR37_CHAR)
    LD L,A
    LD H,0
    ADD HL,HL
    LD DE,TR37_TABLE
    ADD HL,DE
    RET
translate37_select:
    LD HL,(TR37_REPLACE_INDEX)
    LD DE,(TR37_REPLACE_LENGTH)
    OR A
    SBC HL,DE
    LD HL,(TR37_REPLACE_INDEX+2)
    LD DE,(TR37_REPLACE_LENGTH+2)
    SBC HL,DE
    JR C,translate37_replacement_at
    LD A,(TR37_FLAGS)
    AND 2
    JR NZ,translate37_delete
    LD HL,(TR37_REPLACE_LENGTH)
    LD DE,(TR37_REPLACE_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,translate37_identity
    CALL caller32_depth_decrement
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    JR translate37_replacement_read
translate37_replacement_at:
    LD HL,TR37_REPLACE_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
translate37_replacement_read:
    LD HL,(TR37_REPLACE_VECTOR)
    LD DE,(TR37_REPLACE_VECTOR+2)
    CALL vec_get
    RET C
    LD A,(HL)
    JR translate37_selected
translate37_identity:
    LD A,(TR37_CHAR)
translate37_selected:
    PUSH AF
    CALL translate37_table
    POP AF
    LD (HL),A
    INC HL
    LD (HL),1
    XOR A
    RET
translate37_delete:
    CALL translate37_table
    INC HL
    LD (HL),2
    XOR A
    RET
translate37_run:
    LD HL,0
    LD (TR37_INDEX),HL
    LD (TR37_INDEX+2),HL
translate37_run_next:
    CALL translate37_read
    RET C
    LD (TR37_CHAR),A
    LD A,(FM32_SEEN)
    OR A
    RET Z
    CALL translate37_table
    LD B,(HL)
    INC HL
    LD A,(HL)
    OR A
    JR Z,translate37_unchanged
    PUSH AF
    PUSH BC
    LD HL,TR37_COUNT
    CALL run32_inc_cell
    POP BC
    POP AF
    CP 2
    JR Z,translate37_next_byte
    LD A,(TR37_FLAGS)
    AND 4
    JR Z,translate37_translated
    LD A,(TR37_SQUEEZING)
    OR A
    JR Z,translate37_translated
    LD A,(TR37_PREVIOUS)
    CP B
    JR Z,translate37_next_byte
translate37_translated:
    LD A,1
    LD (TR37_SQUEEZING),A
    LD A,B
    LD (TR37_PREVIOUS),A
    JR translate37_write
translate37_unchanged:
    XOR A
    LD (TR37_SQUEEZING),A
    LD A,(TR37_CHAR)
translate37_write:
    PUSH AF
    LD HL,TR37_WRITTEN
    LD DE,BF_POS
    LD BC,4
    LDIR
    CALL translate37_write_page
    POP BC
    RET C
    PUSH BC
    CALL byte32_map
    POP BC
    LD (HL),B
    LD HL,TR37_WRITTEN
    CALL run32_inc_cell
    RET C
translate37_next_byte:
    LD HL,TR37_INDEX
    CALL run32_inc_cell
    RET C
    JR translate37_run_next

; Each range is sequential and stable for this operation. Resolve its physical
; page once per 4 KiB boundary; the input and output must have separate caches.
; Both caches live in the saved work page, so arbitrary instruction resume works.
translate37_read:
    LD HL,(TR37_INDEX)
    LD DE,(TR37_SOURCE+8)
    OR A
    SBC HL,DE
    LD HL,(TR37_INDEX+2)
    LD DE,(TR37_SOURCE+10)
    SBC HL,DE
    LD A,0
    LD (FM32_SEEN),A
    RET NC
    INC A
    LD (FM32_SEEN),A
    LD HL,(TR37_INDEX)
    LD DE,(TR37_SOURCE+4)
    ADD HL,DE
    LD (BF_POS),HL
    LD HL,(TR37_INDEX+2)
    LD DE,(TR37_SOURCE+6)
    ADC HL,DE
    LD (BF_POS+2),HL
    LD A,(TR37_READ_VALID)
    OR A
    JR Z,translate37_read_resolve
    LD HL,(TR37_READ_PAGE)
    LD DE,(TR37_READ_OFFSET)
    JR translate37_read_byte
translate37_read_resolve:
    LD HL,(TR37_SOURCE)
    LD DE,(TR37_SOURCE+2)
    CALL buf_page
    RET C
    LD (TR37_READ_PAGE),HL
    LD A,1
    LD (TR37_READ_VALID),A
translate37_read_byte:
    INC DE
    LD (TR37_READ_OFFSET),DE
    LD A,D
    AND 16
    JR Z,translate37_read_mapped
    XOR A
    LD (TR37_READ_VALID),A
translate37_read_mapped:
    DEC DE
    CALL byte32_map
    LD A,(HL)
    OR A
    RET
translate37_write_page:
    LD A,(TR37_WRITE_VALID)
    OR A
    JR Z,translate37_write_resolve
    LD HL,(TR37_WRITE_PAGE)
    LD DE,(TR37_WRITE_OFFSET)
    JR translate37_write_mapped
translate37_write_resolve:
    LD HL,(TR37_OUTPUT)
    LD DE,(TR37_OUTPUT+2)
    CALL buf_page
    RET C
    LD (TR37_WRITE_PAGE),HL
    LD A,1
    LD (TR37_WRITE_VALID),A
translate37_write_mapped:
    INC DE
    LD (TR37_WRITE_OFFSET),DE
    LD A,D
    AND 16
    JR Z,translate37_write_ready
    XOR A
    LD (TR37_WRITE_VALID),A
translate37_write_ready:
    DEC DE
    OR A
    RET

; OPpTRANS_IDENTICAL: no delete/squeeze and every selected byte maps to itself.
translate37_identical:
    LD A,(TR37_FLAGS)
    AND 6
    JR NZ,translate37_not_identical
    LD HL,TR37_TABLE
    LD B,0
    LD C,0
translate37_identical_next:
    LD E,(HL)
    INC HL
    LD A,(HL)
    INC HL
    OR A
    JR Z,translate37_identical_advance
    CP 1
    JR NZ,translate37_not_identical
    LD A,E
    CP C
    JR NZ,translate37_not_identical
translate37_identical_advance:
    INC C
    DJNZ translate37_identical_next
    LD A,128
    OR A
    RET
translate37_not_identical:
    XOR A
    RET
