; Compiler-private scratch, disjoint from runtime byte processing.
BL32_BASE EQU 0xC560
BL32_DIGIT EQU 0xC561
BL32_SEEN EQU 0xC562
BL32_LIMIT EQU 0xC563
BL32_BRACED EQU 0xC564
BL32_VALUE EQU 0xC566
bytelex32_and:
    LD B,TOK_BITAND
    LD C,TOK_ABITAND
    JR bytelex32_assign
bytelex32_or:
    LD B,TOK_BITOR
    LD C,TOK_ABITOR
    JR bytelex32_assign
bytelex32_xor:
    CALL source32_take
    LD B,TOK_BITXOR
    LD C,TOK_ABITXOR
    JR bytelex32_assign
bytelex32_shl:
    CALL source32_take
    LD B,TOK_SHL
    LD C,TOK_ASHL
    JR bytelex32_assign
bytelex32_shr:
    CALL source32_take
    LD B,TOK_SHR
    LD C,TOK_ASHR
bytelex32_assign:
    PUSH BC
    CALL source32_peek
    POP BC
    CP 61
    LD A,B
    JP NZ,lexer32_emit
    PUSH BC
    CALL source32_take
    POP BC
    LD A,C
    JP lexer32_emit
bytelex32_not:
    CALL source32_take
    LD A,TOK_BITNOT
    JP lexer32_emit
; A -> 0..15, carry for non-digit.
bytelex32_digit:
    CP 48
    JR C,bytelex32_not_digit
    CP 58
    JR C,bytelex32_decimal_digit
    OR 32
    SUB 97
    CP 6
    JR NC,bytelex32_not_digit
    ADD A,10
    OR A
    RET
bytelex32_decimal_digit:
    SUB 48
    RET
bytelex32_not_digit:
    SCF
    RET
bytelex32_integer:
    LD HL,0
    LD (CC32_LEX_NUMBER),HL
    XOR A
    LD (BL32_SEEN),A
    LD A,10
    LD (BL32_BASE),A
    CALL source32_peek
    CP 48
    JR NZ,bytelex32_number_next
    CALL source32_take
    LD A,1
    LD (BL32_SEEN),A
    LD A,8
    LD (BL32_BASE),A
    CALL source32_peek
    OR 32
    CP 120
    LD B,16
    JR Z,bytelex32_prefix
    CP 98
    LD B,2
    JR Z,bytelex32_prefix
    CP 111
    LD B,8
    JR NZ,bytelex32_number_next
bytelex32_prefix:
    LD A,B
    LD (BL32_BASE),A
    CALL source32_take
    XOR A
    LD (BL32_SEEN),A
bytelex32_number_next:
    CALL source32_peek
    JR C,bytelex32_number_done
    CP 95
    JR Z,bytelex32_separator
    LD B,A
    LD A,(BL32_BASE)
    CP 10
    LD A,B
    JR NZ,bytelex32_number_digit
    OR 32
    CP 101
    JP Z,lexer32_unsupported
    LD A,B
bytelex32_number_digit:
    CALL bytelex32_digit
    JR C,bytelex32_number_done
    LD B,A
    LD A,(BL32_BASE)
    CP B
    JP Z,source32_lexical_error
    JP C,source32_lexical_error
    LD A,B
    LD (BL32_DIGIT),A
    CALL source32_take
    CALL bytelex32_accumulate
    LD A,1
    LD (BL32_SEEN),A
    JR bytelex32_number_next
bytelex32_separator:
    CALL source32_take
    JR bytelex32_number_next
bytelex32_number_done:
    LD A,(BL32_SEEN)
    OR A
    JP Z,source32_lexical_error
    XOR A
    LD (CC32_LEX_LEADING_ZERO),A
    JP lexer32_integer_suffix
bytelex32_accumulate:
    LD HL,(CC32_LEX_NUMBER)
    LD D,H
    LD E,L
    LD HL,0
    LD A,(BL32_BASE)
    LD B,A
bytelex32_multiply:
    ADD HL,DE
    DJNZ bytelex32_multiply
    LD A,(BL32_DIGIT)
    LD E,A
    LD D,0
    ADD HL,DE
    LD (CC32_LEX_NUMBER),HL
    RET

bytelex32_escape:
    XOR A
    LD (U51_LITERAL_FORCE),A
    LD A,(CC32_LEX_CHAR)
    CP 97
    LD B,7
    JR Z,bytelex32_escape_single
    CP 98
    LD B,8
    JR Z,bytelex32_escape_single
    CP 102
    LD B,12
    JR Z,bytelex32_escape_single
    CP 101
    LD B,27
    JR Z,bytelex32_escape_single
    CP 99
    JR Z,bytelex32_control
    CP 120
    JR Z,bytelex32_hex_escape
    CP 111
    JR Z,bytelex32_oct_braced
    CP 48
    JP C,source32_lexical_error
    CP 56
    JP NC,source32_lexical_error
    SUB 48
    LD L,A
    LD H,0
    LD (CC32_LEX_NUMBER),HL
    PUSH HL
    LD HL,U51_LITERAL_VALUE
    CALL u64_zero
    POP HL
    LD (U51_LITERAL_VALUE),HL
    LD A,8
    LD (BL32_BASE),A
    LD A,2
    LD (BL32_LIMIT),A
    XOR A
    LD (BL32_BRACED),A
    LD A,1
    LD (BL32_SEEN),A
    JR bytelex32_escape_loop
bytelex32_escape_single:
    LD A,B
    JP quote32_append
bytelex32_control:
    CALL source32_take
    JP C,source32_lexical_error
    CP 97
    JR C,bytelex32_control_ready
    CP 123
    JR NC,bytelex32_control_ready
    SUB 32
bytelex32_control_ready:
    XOR 64
    JP quote32_append
bytelex32_oct_braced:
    LD B,8
    LD C,1
    JR bytelex32_escape_start
bytelex32_hex_escape:
    LD B,16
    LD C,0
bytelex32_escape_start:
    LD A,B
    LD (BL32_BASE),A
    LD A,C
    LD (BL32_BRACED),A
    LD HL,0
    LD (CC32_LEX_NUMBER),HL
    LD HL,U51_LITERAL_VALUE
    CALL u64_zero
    XOR A
    LD (BL32_SEEN),A
    LD A,2
    LD (BL32_LIMIT),A
    CALL source32_peek
    CP 123
    JR Z,bytelex32_escape_brace
    LD A,(BL32_BRACED)
    OR A
    JP NZ,source32_lexical_error
    JR bytelex32_escape_loop
bytelex32_escape_brace:
    CALL source32_take
    LD A,1
    LD (BL32_BRACED),A
bytelex32_escape_loop:
    CALL source32_peek
    JP C,source32_lexical_error
    CP 95
    JR Z,bytelex32_escape_separator
    CALL bytelex32_digit
    JR C,bytelex32_escape_end
    LD B,A
    LD A,(BL32_BASE)
    CP B
    JR C,bytelex32_escape_end
    JR Z,bytelex32_escape_end
    LD A,B
    LD (BL32_DIGIT),A
    CALL source32_take
    CALL unicode51_escape_accumulate
    JP C,parser32_failed
    LD A,1
    LD (BL32_SEEN),A
    LD A,(BL32_BRACED)
    OR A
    JR NZ,bytelex32_escape_loop
    LD HL,BL32_LIMIT
    DEC (HL)
    JR NZ,bytelex32_escape_loop
    JR bytelex32_escape_emit
bytelex32_escape_separator:
    LD A,(BL32_BRACED)
    OR A
    JR Z,bytelex32_escape_end
    CALL source32_take
    JR bytelex32_escape_loop
bytelex32_escape_end:
    LD A,(BL32_BRACED)
    OR A
    JR Z,bytelex32_escape_emit
    CALL source32_peek
    CP 125
    JP NZ,source32_lexical_error
    CALL source32_take
    LD A,(BL32_SEEN)
    OR A
    JP Z,source32_lexical_error
bytelex32_escape_emit:
    CALL unicode51_literal_append
    JP C,parser32_failed
    JP quote32_scan
