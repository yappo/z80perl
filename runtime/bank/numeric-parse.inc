; Read a borrowed [buffer ID,start,length] at N39_ORIGINAL_A. Mode bit 0
; permits literal underscores; PV conversion deliberately does not.
; Up to 800 significant decimal digits determine every binary64 rounding
; boundary (including half of the smallest subnormal); discarded nonzero
; digits contribute sticky information. Source positions remain unsigned32.
N39_PARSE_MODE EQU 0xF0A8
N39_PARSE_VALID EQU 0xF0A9
B39_INPUT EQU 0xD820
B39_POSITION EQU 0xD824
B39_LIMIT EQU 0xD828
B39_FLAGS EQU 0xD82C
B39_SIGN EQU 0xD82D
B39_SIGNIFICANT EQU 0xD82E
B39_DEC_EXP EQU 0xD830
B39_EXPLICIT EQU 0xD838
B39_EXP_SIGN EQU 0xD840
B39_EXP_SEEN EQU 0xD841
B39_EXP_START EQU 0xD844
B39_STICKY EQU 0xD848
B39_ADJUSTED EQU 0xD850
B39_PARSE_BYTE EQU 0xD858

b39_peek:
    LD HL,(B39_POSITION)
    LD DE,(B39_LIMIT)
    OR A
    SBC HL,DE
    LD HL,(B39_POSITION+2)
    LD DE,(B39_LIMIT+2)
    SBC HL,DE
    JR C,b39_peek_byte
    XOR A
    SCF
    RET
b39_peek_byte:
    LD HL,B39_POSITION
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(B39_INPUT)
    LD DE,(B39_INPUT+2)
    CALL buf_page
    JR C,b39_peek_failed
    CALL byte32_map
    LD A,(HL)
    PUSH AF
    CALL b39_map
    POP AF
    OR A
    RET
b39_peek_failed:
    LD (N39_ERROR),A
    PUSH AF
    CALL b39_map
    POP AF
    RET
b39_advance:
    LD HL,B39_POSITION
    JP source32_increment
b39_space:
    CP 32
    RET Z
    CP 9
    RET C
    CP 14
    JR C,b39_space_yes
    OR 1
    RET
b39_space_yes:
    XOR A
    RET
b39_decimal_digit:
    CP 48
    RET C
    CP 58
    JR NC,b39_not_digit
    SUB 48
    RET
b39_not_digit:
    SCF
    RET
u64_increment:
    LD B,8
u64_increment_byte:
    INC (HL)
    RET NZ
    INC HL
    DJNZ u64_increment_byte
    RET
u64_decrement:
    LD B,8
u64_decrement_byte:
    LD A,(HL)
    DEC (HL)
    OR A
    RET NZ
    INC HL
    DJNZ u64_decrement_byte
    RET

n39_parse:
    CALL ni39_parse
    RET C
    OR A
    JR Z,n39_parse_general
    XOR A
    RET
n39_parse_general:
    PUSH IX
    PUSH IY
    XOR A
    LD (N39_ERROR),A
    LD (N39_PARSE_VALID),A
    CALL b39_begin
    JP C,n39_parse_return
    LD HL,8
    LD (B39_SIZE),HL
    LD HL,N39_ORIGINAL_A
    LD DE,B39_INPUT
    LD BC,8
    LDIR
    LD HL,(N39_ORIGINAL_A+4)
    LD DE,(N39_ORIGINAL_A+8)
    ADD HL,DE
    LD (B39_LIMIT),HL
    LD HL,(N39_ORIGINAL_A+6)
    LD DE,(N39_ORIGINAL_A+10)
    ADC HL,DE
    LD (B39_LIMIT+2),HL
n39_parse_space:
    CALL b39_peek
    JP C,n39_parse_finish_digits
    CALL b39_space
    JR NZ,n39_parse_sign
    CALL b39_advance
    JR n39_parse_space
n39_parse_sign:
    CALL b39_peek
    CP 43
    JR Z,n39_parse_sign_take
    CP 45
    JR NZ,n39_parse_special
    LD A,128
    LD (B39_SIGN),A
n39_parse_sign_take:
    CALL b39_advance
n39_parse_special:
    CALL b39_peek
    JP C,n39_parse_finish_digits
    OR 32
    CP 105
    JP Z,n39_parse_inf
    CP 110
    JP Z,n39_parse_nan
n39_parse_digits:
    CALL b39_peek
    JP C,n39_parse_finish_digits
    LD (B39_PARSE_BYTE),A
    CALL b39_decimal_digit
    JR NC,n39_parse_digit
    LD A,(B39_PARSE_BYTE)
    CP 95
    JR Z,n39_parse_separator
    CP 46
    JR Z,n39_parse_dot
    OR 32
    CP 101
    JP Z,n39_parse_exponent
    JP n39_parse_finish_digits
n39_parse_separator:
    LD A,(N39_PARSE_MODE)
    AND 1
    JP Z,n39_parse_finish_digits
    CALL b39_advance
    JR n39_parse_digits
n39_parse_dot:
    LD A,(B39_FLAGS)
    BIT 0,A
    JP NZ,n39_parse_finish_digits
    OR 1
    LD (B39_FLAGS),A
    CALL b39_advance
    JR n39_parse_digits
n39_parse_digit:
    LD (B39_PARSE_BYTE),A
    LD A,(B39_FLAGS)
    OR 4
    LD (B39_FLAGS),A
    BIT 0,A
    JR Z,n39_parse_significance
    LD HL,B39_DEC_EXP
    CALL u64_decrement
n39_parse_significance:
    LD HL,(B39_SIGNIFICANT)
    LD A,H
    OR L
    JR NZ,n39_parse_significant_digit
    LD A,(B39_PARSE_BYTE)
    OR A
    JR Z,n39_parse_digit_done
n39_parse_significant_digit:
    LD DE,800
    OR A
    SBC HL,DE
    JR NC,n39_parse_discard_digit
    LD HL,B39_N
    CALL b39_times10
    LD A,(B39_PARSE_BYTE)
    LD HL,B39_N
    ADD A,(HL)
    LD (HL),A
    JR NC,n39_parse_digit_count
n39_parse_digit_carry:
    INC HL
    INC (HL)
    JR Z,n39_parse_digit_carry
n39_parse_digit_count:
    LD HL,(B39_SIGNIFICANT)
    INC HL
    LD (B39_SIGNIFICANT),HL
    JR n39_parse_digit_done
n39_parse_discard_digit:
    LD HL,B39_DEC_EXP
    CALL u64_increment
    LD A,(B39_PARSE_BYTE)
    OR A
    JR Z,n39_parse_digit_done
    LD A,1
    LD (B39_STICKY),A
n39_parse_digit_done:
    CALL b39_advance
    JP n39_parse_digits
n39_parse_exponent:
    LD A,(B39_FLAGS)
    AND 4
    JP Z,n39_parse_finish_digits
    LD HL,B39_POSITION
    LD DE,B39_EXP_START
    LD BC,4
    LDIR
    CALL b39_advance
    CALL b39_peek
    JR C,n39_parse_exponent_done
    CP 43
    JR Z,n39_parse_exponent_sign_take
    CP 45
    JR NZ,n39_parse_exponent_digits
    LD A,1
    LD (B39_EXP_SIGN),A
n39_parse_exponent_sign_take:
    CALL b39_advance
n39_parse_exponent_digits:
    CALL b39_peek
    JR C,n39_parse_exponent_done
    CP 95
    JR NZ,n39_parse_exponent_digit
    LD A,(N39_PARSE_MODE)
    AND 1
    JR Z,n39_parse_exponent_done
    JR n39_parse_exponent_take
n39_parse_exponent_digit:
    CALL b39_decimal_digit
    JR C,n39_parse_exponent_done
    LD (B39_PARSE_BYTE),A
    LD A,1
    LD (B39_EXP_SEEN),A
    ; Saturate above 2^33, beyond cancellation by any unsigned32 source.
    LD A,(B39_EXPLICIT+4)
    CP 2
    JR NC,n39_parse_exponent_take
    LD HL,N39_T
    LD DE,B39_EXPLICIT
    CALL u64_copy
    LD HL,B39_EXPLICIT
    CALL u64_left
    CALL n39_parse_exponent_twice
    CALL n39_parse_exponent_twice
    LD HL,B39_EXPLICIT
    LD DE,N39_T
    CALL u64_add
    LD HL,B39_EXPLICIT
    LD DE,N39_T
    CALL u64_add
    LD HL,B39_EXPLICIT
    LD A,(B39_PARSE_BYTE)
    ADD A,(HL)
    LD (HL),A
    JR NC,n39_parse_exponent_take
n39_parse_exponent_carry:
    INC HL
    INC (HL)
    JR Z,n39_parse_exponent_carry
n39_parse_exponent_take:
    CALL b39_advance
    JR n39_parse_exponent_digits
n39_parse_exponent_twice:
    LD HL,B39_EXPLICIT
    JP u64_left
n39_parse_exponent_done:
    LD A,(B39_EXP_SEEN)
    OR A
    JR NZ,n39_parse_exponent_valid
    LD HL,B39_EXP_START
    LD DE,B39_POSITION
    LD BC,4
    LDIR
    JR n39_parse_finish_digits
n39_parse_exponent_valid:
    LD A,(B39_FLAGS)
    OR 2
    LD (B39_FLAGS),A
    LD A,(B39_EXP_SIGN)
    OR A
    JR Z,n39_parse_exponent_add
    LD HL,B39_EXPLICIT
    CALL u64_negate
n39_parse_exponent_add:
    LD HL,B39_DEC_EXP
    LD DE,B39_EXPLICIT
    CALL u64_add
n39_parse_finish_digits:
    LD A,(N39_ERROR)
    OR A
    JP NZ,n39_parse_error
    LD A,(B39_FLAGS)
    AND 4
    JP Z,n39_parse_no_number
    CALL n39_parse_trailing
    LD HL,(B39_SIGNIFICANT)
    LD A,H
    OR L
    JP Z,n39_parse_zero
    LD A,(B39_FLAGS)
    AND 3
    JR NZ,n39_parse_decimal
    LD HL,B39_N
    CALL b39_length
    LD A,H
    OR A
    JR NZ,n39_parse_decimal
    LD A,L
    CP 65
    JR NC,n39_parse_decimal
    LD A,(B39_SIGN)
    OR A
    JR Z,n39_parse_integer_positive
    LD A,(B39_N+7)
    CP 128
    JR C,n39_parse_integer_negative
    JR NZ,n39_parse_decimal
    LD HL,B39_N
    LD B,7
    XOR A
n39_parse_integer_min:
    OR (HL)
    INC HL
    DJNZ n39_parse_integer_min
    JR NZ,n39_parse_decimal
n39_parse_integer_negative:
    LD HL,N39_R
    LD DE,B39_N
    CALL u64_copy
    LD HL,N39_R
    CALL u64_negate
    XOR A
    JR n39_parse_integer_kind
n39_parse_integer_positive:
    LD HL,N39_R
    LD DE,B39_N
    CALL u64_copy
    LD A,(N39_R+7)
    RLCA
    AND 1
n39_parse_integer_kind:
    LD (N39_R+8),A
    JP n39_parse_finish
n39_parse_decimal:
    LD HL,B39_ADJUSTED
    LD DE,B39_DEC_EXP
    CALL u64_copy
    LD HL,N39_T
    CALL u64_zero
    LD HL,(B39_SIGNIFICANT)
    DEC HL
    LD (N39_T),HL
    LD HL,B39_ADJUSTED
    LD DE,N39_T
    CALL u64_add
    LD A,(B39_SIGN)
    LD (N39_R+9),A
    LD A,(B39_ADJUSTED+7)
    BIT 7,A
    JR NZ,n39_parse_adjusted_negative
    LD HL,B39_ADJUSTED+2
    LD B,6
    XOR A
n39_parse_adjusted_positive_loop:
    OR (HL)
    INC HL
    DJNZ n39_parse_adjusted_positive_loop
    JP NZ,n39_parse_infinity
    LD HL,(B39_ADJUSTED)
    LD DE,309
    OR A
    SBC HL,DE
    JP NC,n39_parse_infinity
    JR n39_parse_rational
n39_parse_adjusted_negative:
    LD HL,B39_ADJUSTED+2
    LD B,6
    LD A,255
n39_parse_adjusted_negative_loop:
    AND (HL)
    INC HL
    DJNZ n39_parse_adjusted_negative_loop
    CP 255
    JP NZ,n39_parse_tiny
    LD HL,(B39_ADJUSTED)
    LD DE,-324
    OR A
    SBC HL,DE
    JP C,n39_parse_tiny
n39_parse_rational:
    LD A,1
    LD (B39_D),A
    LD HL,(B39_DEC_EXP)
    BIT 7,H
    JR NZ,n39_parse_denominator
    LD (B39_EXP),HL
    LD HL,B39_N
    LD (B39_CURSOR),HL
    JR n39_parse_power10
n39_parse_denominator:
    CALL scalar32_negate
    LD (B39_EXP),HL
    LD HL,B39_D
    LD (B39_CURSOR),HL
n39_parse_power10:
    LD HL,(B39_EXP)
    LD A,H
    OR L
    JR Z,n39_parse_float
    DEC HL
    LD (B39_EXP),HL
    LD HL,(B39_CURSOR)
    CALL b39_times10
    JR n39_parse_power10
n39_parse_float:
    CALL b39_float
    LD A,(N39_PARSE_MODE)
    OR A
    JP NZ,n39_parse_finish
    LD A,(N39_PARSE_VALID)
    CP 2
    JP NZ,n39_parse_finish
    LD A,(B39_FLAGS)
    AND 2
    JP Z,n39_parse_finish
    LD IX,N39_R
    CALL n39_try_integer64
    JP n39_parse_finish
n39_parse_no_number:
    XOR A
    LD (N39_PARSE_VALID),A
    LD (B39_SIGN),A
    LD (B39_FLAGS),A
n39_parse_zero:
    LD HL,N39_R
    CALL u64_zero
    LD A,(B39_FLAGS)
    AND 3
    LD B,A
    LD A,(B39_SIGN)
    OR B
    JR Z,n39_parse_integer_kind
    LD A,(B39_SIGN)
    LD (N39_R+9),A
n39_parse_tiny:
    CALL f64_zero
    JP n39_parse_finish
n39_parse_infinity:
    CALL f64_infinity
    JP n39_parse_finish
n39_parse_trailing:
    LD A,1
    LD (N39_PARSE_VALID),A
n39_parse_trailing_loop:
    CALL b39_peek
    JR C,n39_parse_all
    CALL b39_space
    RET NZ
    CALL b39_advance
    JR n39_parse_trailing_loop
n39_parse_all:
    LD A,2
    LD (N39_PARSE_VALID),A
    RET
n39_parse_error:
    SCF
    JR n39_parse_cleanup
n39_parse_finish:
    LD A,(N39_ERROR)
    OR A
    JR NZ,n39_parse_error
    XOR A
n39_parse_cleanup:
    CALL b39_end
n39_parse_return:
    POP IY
    POP IX
    RET

n39_parse_inf:
    LD HL,n39_inf_suffix
    CALL n39_parse_special_suffix
    JP C,n39_parse_no_number
    CALL b39_peek
    OR 32
    CP 105
    JR NZ,n39_parse_inf_ready
    LD HL,B39_POSITION
    LD DE,B39_EXP_START
    LD BC,4
    LDIR
    LD HL,n39_infinity_suffix
    CALL n39_parse_special_suffix
    JR NC,n39_parse_inf_ready
    LD HL,B39_EXP_START
    LD DE,B39_POSITION
    LD BC,4
    LDIR
n39_parse_inf_ready:
    CALL n39_parse_trailing
    LD A,(B39_SIGN)
    LD (N39_R+9),A
    JP n39_parse_infinity
n39_parse_nan:
    LD HL,n39_nan_suffix
    CALL n39_parse_special_suffix
    JP C,n39_parse_no_number
    CALL n39_parse_trailing
    CALL f64_nan
    JP n39_parse_finish
; Compare the complete word at HL, starting at current source position.
n39_parse_special_suffix:
    LD A,(HL)
    OR A
    RET Z
    PUSH HL
    CALL b39_peek
    POP HL
    RET C
    OR 32
    CP (HL)
    JR NZ,n39_parse_special_bad
    PUSH HL
    CALL b39_advance
    POP HL
    INC HL
    JR n39_parse_special_suffix
n39_parse_special_bad:
    SCF
    RET
n39_inf_suffix:
    DB "inf",0
n39_infinity_suffix:
    DB "inity",0
n39_nan_suffix:
    DB "nan",0

; Base 2/8/16 literal conversion. The lexer validated the complete range.
; At most 1025 significant binary bits matter: larger positive values are
; infinite in binary64. No host parser or modulo reduction is used.
n39_parse_base:
    PUSH IX
    PUSH IY
    XOR A
    LD (N39_ERROR),A
    CALL b39_begin
    JP C,n39_parse_return
    LD HL,N39_ORIGINAL_A
    LD DE,B39_INPUT
    LD BC,8
    LDIR
    LD HL,(N39_ORIGINAL_A+4)
    LD DE,(N39_ORIGINAL_A+8)
    ADD HL,DE
    LD (B39_LIMIT),HL
    LD HL,(N39_ORIGINAL_A+6)
    LD DE,(N39_ORIGINAL_A+10)
    ADC HL,DE
    LD (B39_LIMIT+2),HL
    CALL b39_peek
    CP 48
    JR NZ,n39_base_loop
    CALL b39_advance
    CALL b39_peek
    OR 32
    CP 120
    JR Z,n39_base_prefix
    CP 98
    JR Z,n39_base_prefix
    CP 111
    JR NZ,n39_base_loop
n39_base_prefix:
    CALL b39_advance
n39_base_loop:
    CALL b39_peek
    JR C,n39_base_done
    CP 95
    JR Z,n39_base_take
    CALL bytelex32_digit
    JP C,n39_parse_error
    LD (B39_PARSE_BYTE),A
    LD A,(BL32_BASE)
    LD B,1
    CP 2
    JR Z,n39_base_shift_count
    LD B,3
    CP 8
    JR Z,n39_base_shift_count
    INC B
n39_base_shift_count:
    LD A,B
    LD (B39_LOOP),A
n39_base_shift:
    LD HL,B39_N
    CALL b39_left
    LD A,(B39_LOOP)
    DEC A
    LD (B39_LOOP),A
    JR NZ,n39_base_shift
    LD A,(B39_PARSE_BYTE)
    LD HL,B39_N
    OR (HL)
    LD (HL),A
    CALL b39_length
    LD DE,1025
    OR A
    SBC HL,DE
    JR C,n39_base_take
    XOR A
    LD (N39_R+9),A
    JP n39_parse_infinity
n39_base_take:
    CALL b39_advance
    JR n39_base_loop
n39_base_done:
    LD A,(N39_ERROR)
    OR A
    JP NZ,n39_parse_error
    LD HL,B39_N
    CALL b39_length
    LD DE,65
    OR A
    SBC HL,DE
    JP C,n39_parse_integer_positive
    LD A,1
    LD (B39_D),A
    XOR A
    LD (N39_R+9),A
    JP n39_parse_float
