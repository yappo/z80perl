; Scan literal boundaries on the Z80. Small/64-bit integer tokens avoid the
; temporary decimal page; fractional/exponent forms share PV conversion.
NL39_FLAGS EQU 0xC568
NL39_OVERFLOW EQU 0xC569
NL39_LEADING EQU 0xC56A
NL39_BAD_OCTAL EQU 0xC56B
NL39_EXP_SEEN EQU 0xC56C

lexer39_number:
    LD HL,N39_R
    CALL u64_zero
    XOR A
    LD (N39_R+8),A
    LD (NL39_FLAGS),A
    LD (NL39_OVERFLOW),A
    LD (NL39_LEADING),A
    LD (NL39_BAD_OCTAL),A
    LD (BL32_SEEN),A
    LD (NL39_EXP_SEEN),A
    LD A,10
    LD (BL32_BASE),A
    CALL source32_peek
    CP 48
    JR NZ,lexer39_digits
    LD A,1
    LD (NL39_LEADING),A
    CALL lexer32_ahead
    OR 32
    LD B,16
    CP 120
    JR Z,lexer39_base
    LD B,2
    CP 98
    JR Z,lexer39_base
    LD B,8
    CP 111
    JR NZ,lexer39_digits
lexer39_base:
    LD A,B
    LD (BL32_BASE),A
    CALL source32_take
    CALL source32_take
lexer39_digits:
    CALL source32_peek
    JP C,lexer39_done
    CP 95
    JR Z,lexer39_take
    LD B,A
    LD A,(BL32_BASE)
    CP 10
    LD A,B
    JR NZ,lexer39_base_digit
    CP 46
    JR Z,lexer39_dot
    OR 32
    CP 101
    JP Z,lexer39_exponent
    LD A,B
    CP 48
    JP C,lexer39_done
    CP 58
    JP NC,lexer39_done
lexer39_base_digit:
    CALL bytelex32_digit
    JP C,lexer39_done
    LD (BL32_DIGIT),A
    LD B,A
    LD A,(BL32_BASE)
    CP B
    JP C,source32_lexical_error
    JP Z,source32_lexical_error
    LD A,1
    LD (BL32_SEEN),A
    LD A,(NL39_FLAGS)
    OR A
    JR NZ,lexer39_accumulate
    LD A,(BL32_DIGIT)
    CP 8
    JR C,lexer39_accumulate
    LD A,1
    LD (NL39_BAD_OCTAL),A
lexer39_accumulate:
    LD HL,N39_T
    LD DE,N39_R
    CALL u64_copy
    LD HL,N39_R
    CALL u64_zero
    LD A,(BL32_BASE)
    LD (N39_COUNT),A
lexer39_multiply:
    LD HL,N39_R
    LD DE,N39_T
    CALL u64_add
    CALL C,lexer39_overflow
    LD A,(N39_COUNT)
    DEC A
    LD (N39_COUNT),A
    JR NZ,lexer39_multiply
    LD A,(BL32_DIGIT)
    LD HL,N39_R
    ADD A,(HL)
    LD (HL),A
    JR NC,lexer39_take
    LD B,7
lexer39_carry:
    INC HL
    INC (HL)
    JR NZ,lexer39_take
    DJNZ lexer39_carry
    CALL lexer39_overflow
lexer39_take:
    CALL source32_take
    JP lexer39_digits
lexer39_overflow:
    LD A,1
    LD (NL39_OVERFLOW),A
    RET
lexer39_dot:
    LD A,(NL39_FLAGS)
    AND 1
    JP NZ,lexer59_dotted_version
    CALL lexer32_ahead
    CP 46
    JP Z,lexer39_done
    LD A,1
    LD (NL39_FLAGS),A
    JP lexer39_take
lexer39_exponent:
    LD A,(BL32_SEEN)
    OR A
    JP Z,source32_lexical_error
    LD A,2
    LD (NL39_FLAGS),A
    CALL source32_take
    CALL source32_peek
    CP 43
    JR Z,lexer39_exponent_sign
    CP 45
    JR NZ,lexer39_exponent_digits
lexer39_exponent_sign:
    CALL source32_take
lexer39_exponent_digits:
    CALL source32_peek
    JR C,lexer39_exponent_done
    CP 95
    JR Z,lexer39_exponent_take
    CP 48
    JR C,lexer39_exponent_done
    CP 58
    JR NC,lexer39_exponent_done
    LD A,1
    LD (NL39_EXP_SEEN),A
lexer39_exponent_take:
    CALL source32_take
    JR lexer39_exponent_digits
lexer39_exponent_done:
    LD A,(NL39_EXP_SEEN)
    OR A
    JP Z,source32_lexical_error
lexer39_done:
    LD A,(NL39_LEADING)
    OR A
    JR Z,lexer39_done_base
    LD A,(BL32_BASE)
    CP 10
    JR NZ,lexer39_done_base
    LD A,(NL39_BAD_OCTAL)
    OR A
    JP NZ,source32_lexical_error
lexer39_done_base:
    LD A,(BL32_SEEN)
    OR A
    JP Z,source32_lexical_error
    LD A,(NL39_FLAGS)
    OR A
    JR NZ,lexer39_parse
    LD A,(BL32_BASE)
    CP 10
    JR NZ,lexer39_integer
    LD A,(NL39_LEADING)
    OR A
    JR Z,lexer39_integer
    LD A,(NL39_BAD_OCTAL)
    OR A
    JP NZ,source32_lexical_error
    ; Leading-zero integer literals use octal, not decimal accumulation.
    LD A,8
    LD (BL32_BASE),A
    JR lexer39_parse
lexer39_integer:
    LD A,(NL39_OVERFLOW)
    OR A
    JR NZ,lexer39_parse
    LD A,(N39_R+7)
    RLCA
    AND 1
    LD (N39_R+8),A
    JR lexer39_publish
lexer39_parse:
    LD HL,CC32_SOURCE
    LD DE,N39_ORIGINAL_A
    LD BC,4
    LDIR
    LD HL,CC32_LEX_START
    LD DE,N39_ORIGINAL_A+4
    LD BC,4
    LDIR
    LD HL,(CC32_POSITION)
    LD DE,(CC32_LEX_START)
    OR A
    SBC HL,DE
    LD (N39_ORIGINAL_A+8),HL
    LD HL,(CC32_POSITION+2)
    LD DE,(CC32_LEX_START+2)
    SBC HL,DE
    LD (N39_ORIGINAL_A+10),HL
    LD A,1
    LD (N39_PARSE_MODE),A
    LD A,(BL32_BASE)
    CP 10
    JR Z,lexer39_parse_decimal
    LD A,(NL39_FLAGS)
    OR A
    JR NZ,lexer39_parse_decimal
    CALL n39_parse_base
    JR lexer39_parsed
lexer39_parse_decimal:
    CALL n39_parse
lexer39_parsed:
    JP C,parser32_failed
lexer39_publish:
    CALL lexer39_overflow_warning
    JP C,parser32_failed
    CALL lexer56_portable_warning
    JP C,parser32_failed
    CALL source32_peek
    JR C,lexer39_emit
    CP 120
    JR Z,lexer39_emit
    CALL lexer32_is_word
    JP C,source32_lexical_error
lexer39_emit:
    CALL n39_small
    JR NZ,lexer39_wide
    LD HL,(N39_R)
    LD (CC32_LEX_NUMBER),HL
    JP lexer32_integer_ready
lexer39_wide:
    CALL n39_make
    JP C,parser32_failed
    CALL lexer32_constant
    JP C,parser32_failed
    LD A,TOK_NUMBER
    JP lexer32_emit

lexer39_overflow_warning:
    LD A,(NL39_OVERFLOW)
    OR A
    RET Z
    LD A,(BL32_BASE)
    CP 10
    RET Z
    XOR A
    LD (NL56_WARNING_KIND),A
    LD A,30
    LD B,1
lexer56_number_warning:
    CALL warning41_compile_enabled
    RET C
    LD HL,(CC32_TOKEN_LOCATION)
    LD DE,(CC32_TOKEN_LOCATION+2)
    CALL warning41_compile_begin
    RET C
    OR A
    RET Z
    LD HL,N39_R
    LD DE,CC41_SAVED_NUMBER
    LD BC,9
    LDIR
    LD HL,CC32_SEM
    LD DE,CC41_SAVED_SEM
    LD BC,28
    LDIR
    LD A,(NL56_WARNING_KIND)
    OR A
    JR NZ,lexer56_portable_text
    LD HL,lexer39_overflow_prefix
    CALL lexer39_warning_text
    LD A,(BL32_BASE)
    LD HL,lexer39_hex_name
    CP 16
    JR Z,lexer39_overflow_name
    LD HL,lexer39_binary_name
    CP 2
    JR Z,lexer39_overflow_name
    LD HL,lexer39_octal_name
lexer39_overflow_name:
    CALL lexer39_warning_text
lexer56_warning_location:
    LD HL,(CC32_TOKEN_LOCATION)
    LD DE,(CC32_TOKEN_LOCATION+2)
    CALL fold32_warning_location
    RET C
    CALL warning41_compile_finish
    RET C
    LD HL,CC41_SAVED_SEM
    LD DE,CC32_SEM
    LD BC,28
    LDIR
    LD HL,CC41_SAVED_NUMBER
    LD DE,N39_R
    LD BC,9
    LDIR
    XOR A
    RET
NL56_WARNING_KIND EQU 0xC56D
lexer56_portable_warning:
    LD A,(BL32_BASE)
    CP 10
    RET Z
    LD A,(NL39_FLAGS)
    OR A
    RET NZ
    LD A,(NL39_OVERFLOW)
    LD B,A
    LD A,(N39_R+4)
    OR B
    LD HL,N39_R+5
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    RET Z
    LD A,1
    LD (NL56_WARNING_KIND),A
    LD A,34
    LD B,0
    JP lexer56_number_warning
lexer56_portable_text:
    LD A,(BL32_BASE)
    LD HL,lexer56_portable_hex
    CP 16
    JR Z,lexer56_portable_emit
    LD HL,lexer56_portable_binary
    CP 2
    JR Z,lexer56_portable_emit
    LD HL,lexer56_portable_octal
lexer56_portable_emit:
    CALL lexer39_warning_text
    JR lexer56_warning_location
lexer56_portable_hex:
    DB 'Hexadecimal number > 0xffffffff non-portable',0
lexer56_portable_binary:
    DB 'Binary number > 0b11111111111111111111111111111111 non-portable',0
lexer56_portable_octal:
    DB 'Octal number > 037777777777 non-portable',0
CC41_SAVED_NUMBER EQU 0xC9DC
lexer39_overflow_prefix:
    DB "Integer overflow in ",0
lexer39_hex_name:
    DB "hexadecimal number",0
lexer39_binary_name:
    DB "binary number",0
lexer39_octal_name:
    DB "octal number",0

lexer39_warning_text:
    LD A,(HL)
    OR A
    RET Z
    CALL exception32_emit_byte
    INC HL
    JR lexer39_warning_text

NL39_VTOKEN EQU 0xC56E
lexer39_version_token:
    LD B,TOK_VERSION
    JR lexer39_version_kind
lexer39_module_version_token:
    LD B,TOK_MODVERSION
lexer39_version_kind:
    PUSH AF
    LD A,B
    LD (NL39_VTOKEN),A
    POP AF
    CP TOK_INT
    JR NZ,lexer39_version_ready
    LD BC,(CC32_TOKEN_VALUE)
    CALL sv32_make_iv
    JP C,parser32_failed
    CALL lexer32_constant
    JP C,parser32_failed
lexer39_version_ready:
    XOR A
    LD (CC32_USE_HEAD),A
    LD A,(NL39_VTOKEN)
    JP lexer32_emit_ready

; V-strings retain their byte contents and a lexical v-string flag. The
; current ASCII/byte language accepts components 0..255; larger Unicode
; code points are rejected until the Unicode string representation exists.
lexer39_vstring:
    CALL lexer32_clear
    RET C
    CALL source32_take
lexer39_vpart:
    LD HL,0
    LD (CC32_LEX_NUMBER),HL
    XOR A
    LD (NL39_EXP_SEEN),A
lexer39_vdigit:
    CALL source32_peek
    JR C,lexer39_vpart_done
    CP 48
    JR C,lexer39_vpart_done
    CP 58
    JR NC,lexer39_vpart_done
    SUB 48
    LD C,A
    LD HL,(CC32_LEX_NUMBER)
    ADD HL,HL
    LD D,H
    LD E,L
    ADD HL,HL
    ADD HL,HL
    ADD HL,DE
    LD E,C
    LD D,0
    ADD HL,DE
    LD A,H
    OR A
    JP NZ,lexer32_unsupported
    LD (CC32_LEX_NUMBER),HL
    LD A,1
    LD (NL39_EXP_SEEN),A
    CALL source32_take
    JR lexer39_vdigit
lexer39_vpart_done:
    LD A,(NL39_EXP_SEEN)
    OR A
    JP Z,source32_lexical_error
    LD A,(CC32_LEX_NUMBER)
    CALL lexer32_append
    RET C
    CALL source32_peek
    JR C,lexer39_vdone
    CP 46
    JR NZ,lexer39_vdone
    CALL lexer32_ahead
    CP 48
    JR C,lexer39_vdone
    CP 58
    JR NC,lexer39_vdone
    CALL source32_take
    JR lexer39_vpart
lexer39_vdone:
    CALL lexer32_pv
    RET C
    PUSH DE
    PUSH HL
    CALL sv32_view
    INC HL
    INC HL
    INC HL
    SET 2,(HL)
    POP HL
    POP DE
    CALL lexer32_constant
    JP C,parser32_failed
    LD A,TOK_VSTRING
    JP lexer32_emit

lexer39_control_name:
    CALL lexer41_control_first
    RET C
    JP lexer32_variable_classify

; Keep ${expr} dereferences intact; only ^ immediately after { selects the
; control-variable spelling. The token name uses Perl's control byte.
lexer41_braced_sigil:
    PUSH BC
    CALL lexer32_ahead
    POP BC
    CP 94
    JP NZ,lexer59_braced_sigil
    CALL source32_take
    CALL lexer41_control_first
    RET C
    CALL lexer41_control_tail
    RET C
    CALL source32_take
    JP lexer32_variable_classify
lexer41_control_first:
    CALL source32_take
    CALL source32_peek
    JP C,source32_lexical_error
    CP 65
    JP C,lexer32_unsupported
    CP 91
    JP NC,lexer32_unsupported
    AND 31
    PUSH AF
    CALL source32_take
    CALL lexer32_clear
    POP BC
    RET C
    LD A,B
    JP lexer32_append
lexer41_control_tail:
    CALL source32_peek
    JP C,source32_lexical_error
    CP 125
    RET Z
    CALL lexer32_is_word
    JP NC,lexer32_unsupported
    CALL source32_take
    CALL lexer32_append
    RET C
    JR lexer41_control_tail
