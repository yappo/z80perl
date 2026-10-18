; Perl's ordinary NV stringification uses 15 significant decimal digits on
; the pinned double build. Generate those digits from an exact rational,
; round ties to even, then apply the %g fixed/scientific presentation rule.
B39_CURSOR EQU 0xD80A
B39_TEXT_END EQU 0xD80C
B39_DIGIT EQU 0xD80E
B39_DIGITS EQU 0xD80F

n39_format:
    PUSH IX
    PUSH IY
    LD HL,S32_BYTES
    LD (S32_CURSOR),HL
    LD A,(N39_A+8)
    CP 2
    JR Z,n39_format_float
    LD IX,N39_A
    CALL n39_magnitude
    LD HL,N39_R
    LD DE,N39_A
    CALL u64_copy
    LD HL,N39_TEXT+31
    LD (N39_W),HL
n39_format_integer_digit:
    LD HL,N39_R
    CALL u64_div10
    ADD A,48
    LD HL,(N39_W)
    DEC HL
    LD (HL),A
    LD (N39_W),HL
    LD HL,N39_R
    CALL u64_iszero
    JR NZ,n39_format_integer_digit
    LD A,(N39_A+9)
    OR A
    JR Z,n39_format_integer_copy
    LD A,45
    CALL scalar32_byte
n39_format_integer_copy:
    LD HL,(N39_W)
n39_format_integer_loop:
    LD A,L
    CP (N39_TEXT+31)&255
    JR Z,n39_format_done
    LD A,(HL)
    CALL scalar32_byte
    INC HL
    JR n39_format_integer_loop
n39_format_done:
    CALL scalar32_local_done
    POP IY
    POP IX
    RET
n39_format_failed:
    POP IY
    POP IX
    RET
n39_format_float:
    LD IX,N39_A
    CALL f64_unpack
    LD A,(N39_A+12)
    OR A
    JP NZ,n39_format_special
    LD HL,N39_A
    CALL u64_iszero
    JR NZ,n39_format_nonzero
    LD A,48
    CALL scalar32_byte
    JR n39_format_done
n39_format_nonzero:
    CALL b39_begin
    JR C,n39_format_failed
    LD HL,8
    LD (B39_SIZE),HL
    LD HL,N39_A
    LD DE,B39_N
    LD BC,8
    LDIR
    LD A,1
    LD (B39_D),A
    LD HL,(N39_A+10)
    LD DE,55
    OR A
    SBC HL,DE
    JP M,n39_format_fraction
    EX DE,HL
    LD HL,B39_N
    CALL b39_shift
    JR n39_format_scale
n39_format_fraction:
    CALL scalar32_negate
    EX DE,HL
    LD HL,B39_D
    CALL b39_shift
n39_format_scale:
    LD HL,B39_N
    LD DE,B39_D
    CALL b39_compare
    JR C,n39_format_scale_small
n39_format_scale_large:
    LD HL,B39_T
    LD DE,B39_D
    CALL b39_copy
    LD HL,B39_T
    CALL b39_times10
    LD HL,B39_N
    LD DE,B39_T
    CALL b39_compare
    JR C,n39_format_digits_ready
    LD HL,B39_D
    LD DE,B39_T
    CALL b39_copy
    LD HL,(B39_EXP)
    INC HL
    LD (B39_EXP),HL
    JR n39_format_scale_large
n39_format_scale_small:
    LD HL,B39_N
    CALL b39_times10
    LD HL,(B39_EXP)
    DEC HL
    LD (B39_EXP),HL
    LD HL,B39_N
    LD DE,B39_D
    CALL b39_compare
    JR C,n39_format_scale_small
n39_format_digits_ready:
    LD HL,N39_TEXT
    LD (B39_CURSOR),HL
    LD A,16
    LD (B39_DIGITS),A
n39_format_digit:
    XOR A
    LD (B39_DIGIT),A
n39_format_digit_subtract:
    LD HL,B39_N
    LD DE,B39_D
    CALL b39_compare
    JR C,n39_format_digit_ready
    LD HL,B39_N
    LD DE,B39_D
    CALL b39_sub
    LD A,(B39_DIGIT)
    INC A
    LD (B39_DIGIT),A
    JR n39_format_digit_subtract
n39_format_digit_ready:
    LD A,(B39_DIGIT)
    ADD A,48
    LD HL,(B39_CURSOR)
    LD (HL),A
    INC HL
    LD (B39_CURSOR),HL
    LD A,(B39_DIGITS)
    DEC A
    LD (B39_DIGITS),A
    JR Z,n39_format_round
    LD HL,B39_N
    CALL b39_times10
    JR n39_format_digit
n39_format_round:
    LD A,(N39_TEXT+15)
    CP 53
    JR C,n39_format_trim
    JR NZ,n39_format_round_up
    LD HL,B39_N
    CALL b39_length
    LD A,H
    OR L
    JR NZ,n39_format_round_up
    LD A,(N39_TEXT+14)
    AND 1
    JR Z,n39_format_trim
n39_format_round_up:
    LD HL,N39_TEXT+14
    LD B,15
n39_format_round_digit:
    INC (HL)
    LD A,(HL)
    CP 58
    JR C,n39_format_trim
    LD (HL),48
    DEC HL
    DJNZ n39_format_round_digit
    LD A,49
    LD (N39_TEXT),A
    LD HL,(B39_EXP)
    INC HL
    LD (B39_EXP),HL
n39_format_trim:
    LD HL,N39_TEXT+14
    LD B,14
n39_format_trim_loop:
    LD A,(HL)
    CP 48
    JR NZ,n39_format_trim_done
    DEC HL
    DJNZ n39_format_trim_loop
n39_format_trim_done:
    INC HL
    LD (B39_TEXT_END),HL
    LD A,(N39_A+9)
    OR A
    JR Z,n39_format_style
    LD A,45
    CALL scalar32_byte
n39_format_style:
    LD HL,(B39_EXP)
    BIT 7,H
    JR NZ,n39_format_small
    LD A,H
    OR A
    JR NZ,n39_format_scientific
    LD A,L
    CP 15
    JR NC,n39_format_scientific
    INC A
    LD (B39_DIGITS),A
    LD HL,N39_TEXT
n39_format_fixed:
    CALL n39_format_next_digit
    LD A,(B39_DIGITS)
    DEC A
    LD (B39_DIGITS),A
    JR NZ,n39_format_fixed
    CALL n39_format_at_end
    JR Z,n39_format_finish
    LD A,46
    CALL scalar32_byte
    JR n39_format_tail
n39_format_small:
    LD DE,-4
    OR A
    SBC HL,DE
    JP M,n39_format_scientific
    LD A,48
    CALL scalar32_byte
    LD A,46
    CALL scalar32_byte
    LD HL,(B39_EXP)
    CALL scalar32_negate
    DEC HL
    LD B,L
    LD A,B
    OR A
    JR Z,n39_format_tail_start
n39_format_small_zero:
    LD A,48
    CALL scalar32_byte
    DJNZ n39_format_small_zero
n39_format_tail_start:
    LD HL,N39_TEXT
n39_format_tail:
    CALL n39_format_at_end
    JR Z,n39_format_finish
    CALL n39_format_next_digit
    JR n39_format_tail
n39_format_finish:
    XOR A
    CALL b39_end
    JP C,n39_format_failed
    JP n39_format_done
n39_format_at_end:
    PUSH HL
    LD DE,(B39_TEXT_END)
    OR A
    SBC HL,DE
    POP HL
    RET
n39_format_next_digit:
    CALL n39_format_at_end
    LD A,48
    JP Z,scalar32_byte
    LD A,(HL)
    CALL scalar32_byte
    INC HL
    RET
n39_format_scientific:
    LD HL,N39_TEXT
    CALL n39_format_next_digit
    CALL n39_format_at_end
    JR Z,n39_format_exponent
    LD A,46
    CALL scalar32_byte
n39_format_scientific_tail:
    CALL n39_format_next_digit
    CALL n39_format_at_end
    JR NZ,n39_format_scientific_tail
n39_format_exponent:
    LD A,101
    CALL scalar32_byte
    LD HL,(B39_EXP)
    BIT 7,H
    LD A,43
    JR Z,n39_format_exponent_positive
    CALL scalar32_negate
    LD A,45
n39_format_exponent_positive:
    CALL scalar32_byte
    XOR A
    LD (S32_STARTED),A
    LD DE,100
    CALL scalar32_digit
    LD A,1
    LD (S32_STARTED),A
    LD DE,10
    CALL scalar32_digit
    LD DE,1
    CALL scalar32_digit
    JR n39_format_finish
n39_format_special:
    CP 2
    LD HL,n39_nan_text
    JR Z,n39_format_special_text
    LD A,(N39_A+9)
    OR A
    JR Z,n39_format_inf_text
    LD A,45
    CALL scalar32_byte
n39_format_inf_text:
    LD HL,n39_inf_text
n39_format_special_text:
    LD B,3
n39_format_special_loop:
    LD A,(HL)
    CALL scalar32_byte
    INC HL
    DJNZ n39_format_special_loop
    JP n39_format_done
n39_nan_text:
    DB "NaN"
n39_inf_text:
    DB "Inf"
