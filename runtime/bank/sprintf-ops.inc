SP32_FLAGS EQU 0xCE00
SP32_KIND EQU 0xCE01
SP32_BASE EQU 0xCE02
SP32_SIGN EQU 0xCE03
SP32_WIDTH EQU 0xCE04
SP32_PREC EQU 0xCE08
SP32_PAD EQU 0xCE0C
SP32_ZEROS EQU 0xCE10
SP32_LENGTH EQU 0xCE14
SP32_NUMBER EQU 0xCE18
SP32_PTR EQU 0xCE1A
SP32_DIGITS EQU 0xCE1C
SP32_PREFIX EQU 0xCE1E
SP32_BUFFER EQU 0xCE20

sprintf32_run:
    CALL format32_args
    RET C
    CALL format32_init
    RET C
sprintf32_next:
    CALL format32_take
    RET C
    LD B,A
    LD A,(FM32_SEEN)
    OR A
    JP Z,format32_done
    LD A,B
    CP 37
    JR Z,sprintf32_conversion
    CALL format32_put
    RET C
    JR sprintf32_next
sprintf32_conversion:
    LD HL,SP32_FLAGS
    LD DE,SP32_FLAGS+1
    LD BC,31
    LD (HL),0
    LDIR
sprintf32_flags:
    CALL format32_peek
    RET C
    LD B,1
    CP 45
    JR Z,sprintf32_flag
    LD B,2
    CP 43
    JR Z,sprintf32_flag
    LD B,4
    CP 32
    JR Z,sprintf32_flag
    LD B,8
    CP 35
    JR Z,sprintf32_flag
    LD B,16
    CP 48
    JR NZ,sprintf32_width
sprintf32_flag:
    LD A,(SP32_FLAGS)
    OR B
    LD (SP32_FLAGS),A
    LD HL,FM32_POS
    CALL run32_inc_cell
    RET C
    JR sprintf32_flags
sprintf32_width:
    CALL sprintf32_count
    RET C
    LD HL,FM32_COUNT
    LD DE,SP32_WIDTH
    LD BC,4
    LDIR
    CALL format32_peek
    RET C
    CP 46
    JR NZ,sprintf32_kind
    LD A,(SP32_FLAGS)
    OR 32
    LD (SP32_FLAGS),A
    LD HL,FM32_POS
    CALL run32_inc_cell
    RET C
    CALL sprintf32_count
    RET C
    LD HL,FM32_COUNT
    LD DE,SP32_PREC
    LD BC,4
    LDIR
sprintf32_kind:
    CALL format32_take
    RET C
    LD (SP32_KIND),A
    CP 37
    JP Z,sprintf32_percent
    CP 115
    JP Z,sprintf32_string
    CP 99
    JP Z,sprintf32_char
    LD B,10
    CP 100
    JR Z,sprintf32_signed
    CP 105
    JR Z,sprintf32_signed
    CP 117
    JR Z,sprintf32_unsigned
    LD B,8
    CP 111
    JR Z,sprintf32_unsigned
    LD B,16
    CP 120
    JR Z,sprintf32_unsigned
    CP 88
    JR Z,sprintf32_unsigned
    LD B,2
    CP 98
    JP NZ,byte32_unsupported
sprintf32_unsigned:
    LD A,B
    LD (SP32_BASE),A
    CALL format32_arg
    RET C
    CALL n39_load
    RET C
    CALL sprintf39_special
    JP Z,sprintf39_special_output
    CALL n39_truncate
    RET C
    JR sprintf32_number
sprintf32_signed:
    LD A,B
    LD (SP32_BASE),A
    CALL format32_arg
    RET C
    CALL n39_load
    RET C
    CALL sprintf39_special
    JP Z,sprintf39_special_output
    CALL n39_truncate
    RET C
    LD A,(N39_R+7)
    BIT 7,A
    JR Z,sprintf32_plus
    LD HL,N39_R
    CALL u64_negate
    LD A,45
    JR sprintf32_sign
sprintf32_plus:
    LD A,(SP32_FLAGS)
    BIT 1,A
    LD A,43
    JR NZ,sprintf32_sign
    LD A,(SP32_FLAGS)
    BIT 2,A
    LD A,32
    JR NZ,sprintf32_sign
    XOR A
sprintf32_sign:
    LD (SP32_SIGN),A
sprintf32_number:
    LD DE,SP32_BUFFER+64
    LD (SP32_PTR),DE
    LD HL,N39_R
    CALL u64_iszero
    JR NZ,sprintf32_digit_loop
    LD A,(SP32_FLAGS)
    BIT 5,A
    JR Z,sprintf32_digit_loop
    LD HL,(SP32_PREC)
    LD DE,(SP32_PREC+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,sprintf32_digits_done
sprintf32_digit_loop:
    CALL sprintf39_divide
    LD E,A
    CP 10
    JR C,sprintf32_decimal_digit
    LD B,87
    LD A,(SP32_KIND)
    CP 88
    JR NZ,sprintf32_hex_lower
    LD B,55
sprintf32_hex_lower:
    LD A,E
    ADD A,B
    JR sprintf32_digit_store
sprintf32_decimal_digit:
    ADD A,48
sprintf32_digit_store:
    LD HL,(SP32_PTR)
    DEC HL
    LD (HL),A
    LD (SP32_PTR),HL
    LD HL,(SP32_DIGITS)
    INC HL
    LD (SP32_DIGITS),HL
    LD HL,N39_R
    CALL u64_iszero
    JR NZ,sprintf32_digit_loop
sprintf32_digits_done:
    LD HL,(SP32_DIGITS)
    LD (SP32_LENGTH),HL
    LD A,(SP32_FLAGS)
    BIT 3,A
    JR Z,sprintf32_numeric_precision
    LD A,(SP32_KIND)
    CP 111
    JR Z,sprintf32_octal_prefix
    LD HL,(SP32_DIGITS)
    LD A,H
    OR L
    JR Z,sprintf32_numeric_precision
    LD HL,(SP32_PTR)
    LD A,(HL)
    CP 48
    JR Z,sprintf32_numeric_precision
    LD A,(SP32_KIND)
    CP 120
    JR Z,sprintf32_prefix
    CP 88
    JR Z,sprintf32_prefix
    CP 98
    JR NZ,sprintf32_numeric_precision
sprintf32_prefix:
    LD (SP32_PREFIX),A
    JR sprintf32_numeric_precision
sprintf32_octal_prefix:
    LD HL,(SP32_PTR)
    LD A,(SP32_DIGITS)
    OR A
    JR Z,sprintf32_octal_add
    LD A,(HL)
    CP 48
    JR Z,sprintf32_numeric_precision
sprintf32_octal_add:
    ; #o is a minimum precision, not an extra prefix after zero padding.
    LD HL,(SP32_DIGITS)
    INC HL
    LD DE,(SP32_PREC)
    OR A
    SBC HL,DE
    JR C,sprintf32_numeric_precision
    LD HL,(SP32_PREC+2)
    LD A,H
    OR L
    JR NZ,sprintf32_numeric_precision
    LD HL,(SP32_DIGITS)
    INC HL
    LD (SP32_PREC),HL
sprintf32_numeric_precision:
    LD HL,(SP32_PREC)
    LD DE,(SP32_DIGITS)
    OR A
    SBC HL,DE
    LD (SP32_ZEROS),HL
    LD HL,(SP32_PREC+2)
    LD DE,0
    SBC HL,DE
    LD (SP32_ZEROS+2),HL
    JR NC,sprintf32_precision_length
    LD HL,0
    LD (SP32_ZEROS),HL
    LD (SP32_ZEROS+2),HL
    JR sprintf32_prefix_length
sprintf32_precision_length:
    LD HL,SP32_PREC
    LD DE,SP32_LENGTH
    LD BC,4
    LDIR
sprintf32_prefix_length:
    LD A,(SP32_PREFIX)
    OR A
    JR Z,sprintf32_sign_length
    LD HL,SP32_LENGTH
    CALL run32_inc_cell
    RET C
    LD HL,SP32_LENGTH
    CALL run32_inc_cell
    RET C
sprintf32_sign_length:
    LD A,(SP32_SIGN)
    OR A
    JR Z,sprintf32_number_padding
    LD HL,SP32_LENGTH
    CALL run32_inc_cell
    RET C
sprintf32_number_padding:
    CALL sprintf32_padding
    RET C
    LD A,(SP32_FLAGS)
    AND 49
    CP 16
    JR NZ,sprintf32_number_spaces
    ; Numeric zero flag pads after sign and base prefix.
    LD HL,(SP32_ZEROS)
    LD DE,(SP32_PAD)
    ADD HL,DE
    LD (SP32_ZEROS),HL
    LD HL,(SP32_ZEROS+2)
    LD DE,(SP32_PAD+2)
    ADC HL,DE
    LD (SP32_ZEROS+2),HL
    LD HL,0
    LD (SP32_PAD),HL
    LD (SP32_PAD+2),HL
sprintf32_number_spaces:
    CALL sprintf32_left_pad
    RET C
    LD A,(SP32_SIGN)
    OR A
    CALL NZ,format32_put
    RET C
    LD A,(SP32_PREFIX)
    OR A
    JR Z,sprintf32_zero_loop
    LD A,48
    CALL format32_put
    RET C
    LD A,(SP32_PREFIX)
    CALL format32_put
    RET C
sprintf32_zero_loop:
    LD HL,SP32_ZEROS
    CALL format32_dec
    JR Z,sprintf32_emit_digits
    LD A,48
    CALL format32_put
    RET C
    JR sprintf32_zero_loop
sprintf32_emit_digits:
    LD HL,(SP32_DIGITS)
    LD A,H
    OR L
    JR Z,sprintf32_right_pad
    DEC HL
    LD (SP32_DIGITS),HL
    LD HL,(SP32_PTR)
    LD A,(HL)
    INC HL
    LD (SP32_PTR),HL
    CALL format32_put
    RET C
    JR sprintf32_emit_digits
sprintf32_percent:
    LD A,37
    CALL format32_put
    RET C
    JP sprintf32_next
sprintf32_char:
    CALL format32_arg
    RET C
    CALL scalar32_number
    RET C
    LD A,H
    OR A
    JP NZ,byte32_unsupported
    LD A,L
    LD (SP32_BUFFER),A
    LD HL,SP32_BUFFER
    LD (SP32_PTR),HL
    LD HL,1
    LD (SP32_DIGITS),HL
    LD (SP32_LENGTH),HL
    CALL sprintf32_padding
    RET C
    CALL sprintf32_left_pad
    RET C
    JR sprintf32_emit_digits
sprintf32_string:
    CALL format32_item
    RET C
    LD HL,FM32_ITEM+8
    LD DE,SP32_LENGTH
    LD BC,4
    LDIR
    LD A,(SP32_FLAGS)
    BIT 5,A
    JR Z,sprintf32_string_padding
    LD HL,(SP32_PREC)
    LD DE,(SP32_LENGTH)
    OR A
    SBC HL,DE
    LD HL,(SP32_PREC+2)
    LD DE,(SP32_LENGTH+2)
    SBC HL,DE
    JR NC,sprintf32_string_padding
    LD HL,SP32_PREC
    LD DE,SP32_LENGTH
    LD BC,4
    LDIR
sprintf32_string_padding:
    CALL sprintf32_padding
    RET C
    CALL sprintf32_left_pad
    RET C
sprintf32_string_loop:
    LD HL,SP32_LENGTH
    CALL format32_dec
    JR Z,sprintf32_right_pad
    CALL format32_item_get
    RET C
    CALL format32_put
    RET C
    JR sprintf32_string_loop
sprintf32_padding:
    LD HL,(SP32_WIDTH)
    LD DE,(SP32_LENGTH)
    OR A
    SBC HL,DE
    LD (SP32_PAD),HL
    LD HL,(SP32_WIDTH+2)
    LD DE,(SP32_LENGTH+2)
    SBC HL,DE
    LD (SP32_PAD+2),HL
    RET NC
    LD HL,0
    LD (SP32_PAD),HL
    LD (SP32_PAD+2),HL
    XOR A
    RET
sprintf32_left_pad:
    LD A,(SP32_FLAGS)
    BIT 0,A
    RET NZ
    JR sprintf32_pad_loop
sprintf32_right_pad:
    CALL sprintf32_pad_loop
    RET C
    JP sprintf32_next
sprintf32_pad_loop:
    LD HL,SP32_PAD
    CALL format32_dec
    RET Z
    LD A,32
    CALL format32_put
    RET C
    JR sprintf32_pad_loop
; Width/precision missing =0; * consumes an IV, negative width aligns left
; and negative precision acts as if precision was omitted.
sprintf32_count:
    CALL format32_count
    RET C
    LD A,(FM32_STAR)
    CP 2
    JR Z,sprintf32_star
    OR A
    RET NZ
    LD HL,0
    LD (FM32_COUNT),HL
    RET
sprintf32_star:
    CALL format32_arg
    RET C
    CALL n39_magnitude32
    RET C
    OR A
    JR Z,sprintf32_star_store
    LD A,(SP32_FLAGS)
    BIT 5,A
    JR NZ,sprintf32_negative_precision
    OR 1
    LD (SP32_FLAGS),A
    JR sprintf32_star_store
sprintf32_negative_precision:
    AND 223
    LD (SP32_FLAGS),A
    LD HL,0
    LD DE,0
sprintf32_star_store:
    LD (FM32_COUNT),HL
    LD (FM32_COUNT+2),DE
    XOR A
    RET
; Unsigned 16-bit division by C (2/8/10/16). Returns HL quotient, A/E remainder.
format32_divide:
    LD E,0
    LD B,16
format32_divide_loop:
    ADD HL,HL
    RL E
    LD A,E
    CP C
    JR C,format32_divide_next
    SUB C
    LD E,A
    INC L
format32_divide_next:
    DJNZ format32_divide_loop
    LD A,E
    OR A
    RET

; sprintf integer conversions preserve the spelling of Inf/NaN. They do
; not apply the saturating conversion used by bit and pack operations.
sprintf39_special:
    LD A,(N39_R+8)
    CP 2
    RET NZ
    LD A,(N39_R+7)
    AND 127
    CP 127
    RET NZ
    LD A,(N39_R+6)
    AND 240
    CP 240
    RET
sprintf39_special_output:
    LD HL,N39_A
    LD DE,N39_R
    CALL n39_copy_slot
    CALL n39_format
    RET C
    LD HL,S32_BYTES
    LD DE,SP32_BUFFER
    LD BC,(S32_LOCAL_LENGTH)
    LD (SP32_DIGITS),BC
    LD (SP32_LENGTH),BC
    LD (SP32_PTR),DE
    LDIR
    LD A,(SP32_BUFFER)
    CP 45
    JR Z,sprintf39_special_padding
    LD A,(SP32_FLAGS)
    BIT 1,A
    LD A,43
    JR NZ,sprintf39_special_sign
    LD A,(SP32_FLAGS)
    BIT 2,A
    LD A,32
    JR Z,sprintf39_special_padding
sprintf39_special_sign:
    LD (SP32_SIGN),A
    LD HL,(SP32_LENGTH)
    INC HL
    LD (SP32_LENGTH),HL
sprintf39_special_padding:
    JP sprintf32_number_padding
