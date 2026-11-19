PB32_MODE EQU 0xCE00
PB32_KIND EQU 0xCE01
PB32_NUMBER EQU 0xCE02
PB32_BITS EQU 0xCE04
PB32_BYTE EQU 0xCE05
PB32_SHIFT EQU 0xCE06
PB32_STOP EQU 0xCE07
PB32_WANT EQU 0xCE08
PB32_TARGET EQU 0xCE0C
PB32_LEFT EQU 0xCE10
PB32_NIBBLE EQU 0xCE14

pack32_run:
    LD A,(PW56_RESUME)
    OR A
    JR Z,pack56_start
    XOR A
    LD (PW56_RESUME),A
    CALL pack56_restore
    RET C
    JP pack56_numeric_output
pack56_start:
    CALL format32_args
    RET C
    CALL format32_init
    RET C
    XOR A
    LD (PB32_MODE),A
    JP pack32_next
unpack32_run:
    CALL run32_pop_right
    RET C
    CALL scalar32_string
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    RET C
    LD HL,X32_EXTRA
    LD DE,X32_RIGHT
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),HL
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL format32_item_range
    RET C
    CALL run32_pop_left
    RET C
    CALL scalar32_string
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    RET C
    LD HL,X32_EXTRA
    LD DE,X32_LEFT
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),HL
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL format32_template
    RET C
    CALL run32_list_context
    RET C
    LD (PB32_WANT),A
    LD A,1
    LD (PB32_MODE),A
pack32_next:
    CALL format32_take
    RET C
    LD B,A
    LD A,(FM32_SEEN)
    OR A
    JR NZ,pack32_have
    LD A,(PB32_MODE)
    OR A
    JP Z,format32_done
    LD A,(PB32_WANT)
    OR A
    RET NZ
    LD HL,0
    LD DE,0
    JP run32_push_borrowed
pack32_have:
    LD A,B
    CP 32
    JR Z,pack32_next
    CP 9
    JR Z,pack32_next
    CP 10
    JR Z,pack32_next
    CP 13
    JR Z,pack32_next
    CP 11
    JR Z,pack32_next
    CP 12
    JR Z,pack32_next
    CP 35
    JR Z,pack32_comment
    LD (PB32_KIND),A
    CALL format32_count
    RET C
    LD A,(PB32_KIND)
    CP 97
    JP Z,pack32_string
    CP 65
    JP Z,pack32_string
    CP 90
    JP Z,pack32_string
    CP 104
    JP Z,pack32_bits
    CP 72
    JP Z,pack32_bits
    CP 98
    JP Z,pack32_bits
    CP 66
    JP Z,pack32_bits
    CP 120
    JP Z,pack32_position
    CP 88
    JP Z,pack32_position
    CP 64
    JP Z,pack32_position
    CP 99
    JR Z,pack32_numeric
    CP 67
    JR Z,pack32_numeric
    CP 115
    JR Z,pack32_numeric
    CP 83
    JR Z,pack32_numeric
    CP 110
    JR Z,pack32_numeric
    CP 118
    JR Z,pack32_numeric
    CP 108
    JP Z,pack59_wide
    CP 76
    JP Z,pack59_wide
    CP 78
    JP Z,pack59_wide
    CP 86
    JP Z,pack59_wide
    CP 113
    JP Z,pack59_wide
    CP 81
    JP Z,pack59_wide
    JP byte32_unsupported
pack32_numeric:
    LD A,(PB32_MODE)
    OR A
    JP NZ,unpack32_numeric
pack32_numeric_loop:
    LD A,(FM32_STAR)
    CP 2
    JR NZ,pack32_numeric_count
    CALL format32_arg_end
    JP Z,pack32_next
    JR pack32_numeric_item
pack32_numeric_count:
    LD HL,FM32_COUNT
    CALL format32_dec
    JP Z,pack32_next
pack32_numeric_item:
    CALL format32_arg
    RET C
    CALL n39_integer
    RET C
    LD HL,(N39_R)
    LD (PB32_NUMBER),HL
    CALL pack56_warning
    RET C
    OR A
    RET NZ
pack56_numeric_output:
    LD HL,(PB32_NUMBER)
    LD A,(PB32_KIND)
    CP 110
    LD A,H
    JR Z,pack32_numeric_first
    LD A,L
pack32_numeric_first:
    CALL format32_put
    RET C
    LD A,(PB32_KIND)
    CP 99
    JR Z,pack32_numeric_loop
    CP 67
    JR Z,pack32_numeric_loop
    CP 110
    LD A,(PB32_NUMBER)
    JR Z,pack32_numeric_second
    LD A,(PB32_NUMBER+1)
pack32_numeric_second:
    CALL format32_put
    RET C
    JR pack32_numeric_loop
pack32_comment:
    CALL format32_take
    RET C
    CP 10
    JP Z,pack32_next
    LD A,(FM32_SEEN)
    OR A
    JR NZ,pack32_comment
    JP pack32_next
pack32_string:
    LD A,(PB32_MODE)
    OR A
    JP NZ,unpack32_string
    CALL format32_item
    RET C
    LD A,(FM32_STAR)
    CP 2
    JR NZ,pack32_string_loop
    LD HL,FM32_ITEM+8
    LD DE,FM32_COUNT
    LD BC,4
    LDIR
    LD A,(PB32_KIND)
    CP 90
    JR NZ,pack32_string_loop
    LD HL,FM32_COUNT
    CALL run32_inc_cell
    RET C
pack32_string_loop:
    LD HL,FM32_COUNT
    CALL format32_dec
    JP Z,pack32_next
    CALL format32_item_get
    RET C
    LD (PB32_BYTE),A
    LD A,(FM32_SEEN)
    OR A
    JR NZ,pack32_string_byte
    LD A,(PB32_KIND)
    CP 65
    LD A,32
    JR Z,pack32_string_emit
    XOR A
    JR pack32_string_emit
pack32_string_byte:
    LD A,(PB32_KIND)
    CP 90
    JR NZ,pack32_string_original
    LD HL,(FM32_COUNT)
    LD DE,(FM32_COUNT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,pack32_string_emit
pack32_string_original:
    LD A,(PB32_BYTE)
pack32_string_emit:
    CALL format32_put
    RET C
    JR pack32_string_loop
pack32_bits:
    LD A,(PB32_KIND)
    LD B,4
    CP 104
    JR Z,pack32_bits_width
    CP 72
    JR Z,pack32_bits_width
    LD B,1
pack32_bits_width:
    LD A,B
    LD (PB32_BITS),A
    LD A,(PB32_MODE)
    OR A
    JP NZ,unpack32_bits
    CALL format32_item
    RET C
    LD A,(FM32_STAR)
    CP 2
    JR NZ,pack32_bits_start
    LD HL,FM32_ITEM+8
    LD DE,FM32_COUNT
    LD BC,4
    LDIR
pack32_bits_start:
    XOR A
    LD (PB32_BYTE),A
    LD (PB32_SHIFT),A
pack32_bits_loop:
    LD HL,FM32_COUNT
    CALL format32_dec
    JR Z,pack32_bits_done
    CALL format32_item_get
    RET C
    LD B,A
    LD A,(PB32_BITS)
    CP 1
    LD A,B
    JR Z,pack32_one_bit
    ; Perl h/H maps digits and letters by their low nibble (+9 for letters).
    CP 65
    JR C,pack32_hex_digit
    CP 91
    JR C,pack32_hex_alpha
    CP 97
    JR C,pack32_hex_digit
    CP 123
    JR NC,pack32_hex_digit
pack32_hex_alpha:
    ADD A,9
pack32_hex_digit:
    AND 15
    JR pack32_bits_value
pack32_one_bit:
    AND 1
pack32_bits_value:
    LD (PB32_NIBBLE),A
    LD A,(PB32_KIND)
    CP 72
    JR Z,pack32_high_first
    CP 66
    JR Z,pack32_high_first
    LD A,(PB32_SHIFT)
    JR pack32_bits_shift
pack32_high_first:
    LD A,(PB32_SHIFT)
    LD B,A
    LD A,(PB32_BITS)
    ADD A,B
    LD B,A
    LD A,8
    SUB B
pack32_bits_shift:
    LD B,A
    LD A,(PB32_NIBBLE)
    INC B
    JR pack32_bits_shift_test
pack32_bits_shift_loop:
    ADD A,A
pack32_bits_shift_test:
    DJNZ pack32_bits_shift_loop
    LD B,A
    LD A,(PB32_BYTE)
    OR B
    LD (PB32_BYTE),A
    LD A,(PB32_SHIFT)
    LD B,A
    LD A,(PB32_BITS)
    ADD A,B
    LD (PB32_SHIFT),A
    CP 8
    JR NZ,pack32_bits_loop
    LD A,(PB32_BYTE)
    CALL format32_put
    RET C
    JR pack32_bits_start
pack32_bits_done:
    LD A,(PB32_SHIFT)
    OR A
    JP Z,pack32_next
    LD A,(PB32_BYTE)
    CALL format32_put
    RET C
    JP pack32_next
; Cursor operations use a u32 target. Pack fills forward space with NUL;
; unpack checks source bounds. X and @ can reduce the current output length.
pack32_position:
    LD A,(FM32_STAR)
    CP 2
    JR NZ,pack32_position_count
    LD A,(PB32_MODE)
    OR A
    LD HL,0
    LD (FM32_COUNT),HL
    LD (FM32_COUNT+2),HL
    JR Z,pack32_position_count
    LD HL,FM32_ITEM+8
    LD DE,FM32_COUNT
    LD BC,4
    LDIR
pack32_position_count:
    LD HL,BY32_INDEX
    LD A,(PB32_MODE)
    OR A
    JR Z,pack32_position_base
    LD HL,FM32_ITEM_POS
pack32_position_base:
    LD DE,PB32_TARGET
    LD BC,4
    LDIR
    LD A,(PB32_KIND)
    CP 64
    JR Z,pack32_absolute
    CP 88
    JR Z,pack32_backward
    LD HL,(PB32_TARGET)
    LD DE,(FM32_COUNT)
    ADD HL,DE
    LD (PB32_TARGET),HL
    LD HL,(PB32_TARGET+2)
    LD DE,(FM32_COUNT+2)
    ADC HL,DE
    JP C,buf_overflow
    LD (PB32_TARGET+2),HL
    JR pack32_target_ready
pack32_backward:
    LD HL,(PB32_TARGET)
    LD DE,(FM32_COUNT)
    OR A
    SBC HL,DE
    LD (PB32_TARGET),HL
    LD HL,(PB32_TARGET+2)
    LD DE,(FM32_COUNT+2)
    SBC HL,DE
    JP C,byte32_unsupported
    LD (PB32_TARGET+2),HL
    JR pack32_target_ready
pack32_absolute:
    LD HL,FM32_COUNT
    LD DE,PB32_TARGET
    LD BC,4
    LDIR
pack32_target_ready:
    LD A,(PB32_MODE)
    OR A
    JR NZ,unpack32_position
    LD HL,(PB32_TARGET)
    LD DE,(BY32_INDEX)
    OR A
    SBC HL,DE
    LD HL,(PB32_TARGET+2)
    LD DE,(BY32_INDEX+2)
    SBC HL,DE
    JR NC,pack32_forward
    LD HL,PB32_TARGET
    LD DE,BY32_INDEX
    LD BC,4
    LDIR
    JP pack32_next
pack32_forward:
    LD HL,(PB32_TARGET)
    LD DE,(BY32_INDEX)
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,(PB32_TARGET+2)
    LD DE,(BY32_INDEX+2)
    SBC HL,DE
    LD A,H
    OR L
    OR B
    OR C
    JP Z,pack32_next
    XOR A
    CALL format32_put
    RET C
    JR pack32_forward
unpack32_position:
    LD HL,(FM32_ITEM+8)
    LD DE,(PB32_TARGET)
    OR A
    SBC HL,DE
    LD HL,(FM32_ITEM+10)
    LD DE,(PB32_TARGET+2)
    SBC HL,DE
    JP C,byte32_unsupported
    LD HL,PB32_TARGET
    LD DE,FM32_ITEM_POS
    LD BC,4
    LDIR
    JP pack32_next
unpack32_remaining:
    LD HL,(FM32_ITEM+8)
    LD DE,(FM32_ITEM_POS)
    OR A
    SBC HL,DE
    LD (PB32_LEFT),HL
    LD HL,(FM32_ITEM+10)
    LD DE,(FM32_ITEM_POS+2)
    SBC HL,DE
    LD (PB32_LEFT+2),HL
    RET
unpack32_numeric:
    CALL unpack32_remaining
    LD HL,(PB32_LEFT)
    LD DE,(PB32_LEFT+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,pack32_next
    LD A,(PB32_KIND)
    CP 99
    JR Z,unpack32_numeric_count
    CP 67
    JR Z,unpack32_numeric_count
    LD A,D
    OR E
    OR H
    JR NZ,unpack32_numeric_count
    LD A,L
    CP 2
    JP C,pack32_next
unpack32_numeric_count:
    LD A,(FM32_STAR)
    CP 2
    JR Z,unpack32_numeric_read
    LD HL,FM32_COUNT
    CALL format32_dec
    JP Z,pack32_next
unpack32_numeric_read:
    CALL format32_item_get
    RET C
    LD (PB32_NUMBER),A
    LD A,(PB32_KIND)
    CP 99
    JR Z,unpack32_signed_byte
    CP 67
    JR Z,unpack32_unsigned_byte
    CALL format32_item_get
    RET C
    LD H,A
    LD A,(PB32_NUMBER)
    LD L,A
    LD A,(PB32_KIND)
    CP 110
    JR NZ,unpack32_number
    LD A,H
    LD H,L
    LD L,A
    JR unpack32_number
unpack32_signed_byte:
    LD A,(PB32_NUMBER)
    LD L,A
    ADD A,A
    SBC A,A
    LD H,A
    JR unpack32_number
unpack32_unsigned_byte:
    LD A,(PB32_NUMBER)
    LD L,A
    LD H,0
unpack32_number:
    LD A,(PB32_KIND)
    CP 99
    JR Z,unpack39_signed
    CP 115
    JR Z,unpack39_signed
    LD DE,0
    CALL n39_from_u32
    JR unpack39_make
unpack39_signed:
    CALL n39_from_i16
unpack39_make:
    CALL n39_make
    RET C
    CALL run32_push_owned
    RET C
    LD A,(PB32_WANT)
    OR A
    RET Z
    JP unpack32_numeric
unpack32_string:
    CALL unpack32_remaining
    CALL unpack32_limit
    CALL format32_init
    RET C
    XOR A
    LD (PB32_STOP),A
unpack32_string_loop:
    LD HL,FM32_COUNT
    CALL format32_dec
    JR Z,unpack32_string_done
    CALL format32_item_get
    RET C
    LD B,A
    LD A,(PB32_KIND)
    CP 90
    LD A,B
    JR NZ,unpack32_string_emit
    OR A
    JR NZ,unpack32_string_not_nul
    LD A,1
    LD (PB32_STOP),A
    LD A,(FM32_STAR)
    CP 2
    JR Z,unpack32_string_done
unpack32_string_not_nul:
    LD A,(PB32_STOP)
    OR A
    JR NZ,unpack32_string_loop
    LD A,B
unpack32_string_emit:
    CALL format32_put
    RET C
    JR unpack32_string_loop
unpack32_string_done:
    LD A,(PB32_KIND)
    CP 65
    JR NZ,unpack32_string_publish
unpack32_trim:
    LD HL,(BY32_INDEX)
    LD DE,(BY32_INDEX+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,unpack32_string_publish
    LD HL,BY32_INDEX
    CALL format32_dec
    LD HL,BY32_INDEX
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(BY32_BUFFER)
    LD DE,(BY32_BUFFER+2)
    CALL buf_page
    RET C
    CALL byte32_map
    LD A,(HL)
    OR A
    JR Z,unpack32_trim
    CP 32
    JR Z,unpack32_trim
    CP 9
    JR C,unpack32_trim_done
    CP 14
    JR C,unpack32_trim
unpack32_trim_done:
    LD HL,BY32_INDEX
    CALL run32_inc_cell
    RET C
unpack32_string_publish:
    CALL format32_finish_pv
    RET C
    CALL byte32_output
    RET C
    LD HL,X32_EXTRA
    CALL sv32_clear_owner
    RET C
    LD A,(PB32_WANT)
    OR A
    RET Z
    JP pack32_next
; Clamp requested count to PB32_LEFT; * uses all remaining input.
unpack32_limit:
    LD A,(FM32_STAR)
    CP 2
    JR Z,unpack32_limit_all
    LD HL,(PB32_LEFT)
    LD DE,(FM32_COUNT)
    OR A
    SBC HL,DE
    LD HL,(PB32_LEFT+2)
    LD DE,(FM32_COUNT+2)
    SBC HL,DE
    RET NC
unpack32_limit_all:
    LD HL,PB32_LEFT
    LD DE,FM32_COUNT
    LD BC,4
    LDIR
    XOR A
    RET
unpack32_bits:
    CALL unpack32_remaining
    LD A,(PB32_BITS)
    LD B,1
    CP 4
    JR Z,unpack32_bits_capacity
    LD B,3
unpack32_bits_capacity:
    LD HL,PB32_LEFT
    SLA (HL)
    INC HL
    RL (HL)
    INC HL
    RL (HL)
    INC HL
    RL (HL)
    JP C,buf_overflow
    DJNZ unpack32_bits_capacity
    CALL unpack32_limit
    CALL format32_init
    RET C
    LD A,8
    LD (PB32_SHIFT),A
unpack32_bits_loop:
    LD HL,FM32_COUNT
    CALL format32_dec
    JP Z,unpack32_string_publish
    LD A,(PB32_SHIFT)
    CP 8
    JR NZ,unpack32_bits_have
    CALL format32_item_get
    RET C
    LD (PB32_BYTE),A
    XOR A
    LD (PB32_SHIFT),A
unpack32_bits_have:
    LD A,(PB32_KIND)
    CP 72
    JR Z,unpack32_bits_high
    CP 66
    JR Z,unpack32_bits_high
    LD A,(PB32_SHIFT)
    JR unpack32_bits_extract
unpack32_bits_high:
    LD A,(PB32_SHIFT)
    LD B,A
    LD A,(PB32_BITS)
    ADD A,B
    LD B,A
    LD A,8
    SUB B
unpack32_bits_extract:
    LD B,A
    INC B
    LD A,(PB32_BYTE)
    JR unpack32_bits_shift_test
unpack32_bits_shift:
    SRL A
unpack32_bits_shift_test:
    DJNZ unpack32_bits_shift
    LD B,A
    LD A,(PB32_BITS)
    CP 1
    LD A,B
    JR Z,unpack32_bit_ascii
    AND 15
    CP 10
    JR C,unpack32_digit_ascii
    ADD A,39
    JR unpack32_digit_ascii
unpack32_bit_ascii:
    AND 1
unpack32_digit_ascii:
    ADD A,48
    CALL format32_put
    RET C
    LD A,(PB32_SHIFT)
    LD B,A
    LD A,(PB32_BITS)
    ADD A,B
    LD (PB32_SHIFT),A
    JP unpack32_bits_loop
