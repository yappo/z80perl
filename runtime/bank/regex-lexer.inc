; Regex quote pieces use the same scalar interpolation grammar as qq, but
; preserve regex escapes. The closing token carries i/m/s/x flags.
RL36_ACTIVE EQU 0xC580
RL36_PENDING EQU 0xC581
RL36_OPEN EQU 0xC582
RL36_CLOSE EQU 0xC583
RL36_DEPTH EQU 0xC584
RL36_KIND EQU 0xC588
RL36_FLAGS EQU 0xC589
regexlex36_slash:
    LD HL,TOK_MSTART
    CALL parser32_token_position
    JP C,parser32_failed
    OR A
    RET Z
    ; Perl's UNIDOR keywords accept an argument, but a following // ends
    ; the argumentless call. A single slash can still start its argument.
    LD A,(CC32_LEX_PREVIOUS)
    LD HL,regexlex36_unidor
    LD BC,regexlex36_unidor_end-regexlex36_unidor
    CPIR
    JR NZ,regexlex36_match_start
    CALL lexer32_ahead
    CP 47
    RET Z                       ; NC/Z: lexer32_op_47 handles // and //=
regexlex36_match_start:
    LD A,TOK_MSTART
    JP regexlex36_open
regexlex36_unidor:
    DB TOK_UNDEF,TOK_POS,TOK_READLINE,TOK_POP,TOK_SHIFT
regexlex36_unidor_end:
regexlex36_keyword:
    LD (RL36_KIND),A
    CALL lexer32_space
    JP C,source32_lexical_error
    LD A,(RL36_KIND)
regexlex36_open:
    LD (RL36_KIND),A
    CALL regex37_stage_init
regex37_delimiter_start:
    CALL source32_peek
    JP C,source32_lexical_error
    CALL lexer32_is_word
    JP C,lexer32_unsupported
    CP 32
    JP C,lexer32_unsupported
    LD (RL36_OPEN),A
    LD B,A
    CP 123
    LD A,125
    JR Z,regexlex36_delimiter
    LD A,B
    CP 91
    LD A,93
    JR Z,regexlex36_delimiter
    LD A,B
    CP 40
    LD A,41
    JR Z,regexlex36_delimiter
    LD A,B
    CP 60
    LD A,62
    JR Z,regexlex36_delimiter
    LD A,B
    LD B,0
regexlex36_delimiter:
    LD (RL36_CLOSE),A
    LD A,B
    LD (RL36_OPEN),A
    LD HL,1
    LD (RL36_DEPTH),HL
    DEC HL
    LD (RL36_DEPTH+2),HL
    XOR A
    LD (RL36_PENDING),A
    LD (RL36_FLAGS),A
    INC A
    LD (RL36_ACTIVE),A
    CALL source32_take
    JP C,parser32_failed
    JP regex37_stage_open
regexlex36_next:
    CALL quote59_pending
    RET C
    RET NZ
    LD A,(RL36_PENDING)
    OR A
    JP NZ,regexlex36_end
    CALL lexer32_clear
    JP C,parser32_failed
regexlex36_scan:
    CALL source32_peek
    JP C,source32_lexical_error
    LD B,A
    LD A,(RL36_KIND)
    CP TOK_TSTART
    LD A,B
    JP Z,regexlex36_take
    LD A,(RL37_SINGLE)
    OR A
    LD A,B
    JP NZ,regexlex36_take
    LD A,(RL36_CLOSE)
    CP 39
    LD A,B
    JP Z,regexlex36_take
    CP 36
    JP Z,regexlex36_dollar
    CP 64
    JP Z,quote32_variable
regexlex36_take:
    CP 128
    JP NC,regex52_source_character
    CALL source32_take
    JP C,parser32_failed
    LD (CC32_LEX_CHAR),A
    CP 92
    JR Z,regexlex36_escape
    LD B,A
    LD A,(RL36_OPEN)
    OR A
    JR Z,regexlex36_close_check
    CP B
    JR NZ,regexlex36_close_check
    LD HL,RL36_DEPTH
    CALL source32_increment
    JP C,parser32_failed
    JR regexlex36_append
regexlex36_close_check:
    LD A,(RL36_CLOSE)
    CP B
    JR NZ,regexlex36_append
    LD HL,(RL36_DEPTH)
    LD A,H
    OR L
    JR NZ,regexlex36_dec_low
    LD HL,(RL36_DEPTH+2)
    DEC HL
    LD (RL36_DEPTH+2),HL
    LD HL,0
regexlex36_dec_low:
    DEC HL
    LD (RL36_DEPTH),HL
    LD DE,(RL36_DEPTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,regexlex36_append
    LD A,1
    LD (RL36_PENDING),A
    CALL quote32_has_bytes
    JP NZ,quote32_string
    JP regexlex36_end
regexlex36_append:
    LD A,(CC32_LEX_CHAR)
regexlex36_byte:
    CALL lexer32_append
    JP C,parser32_failed
    JP regexlex36_scan
regexlex36_escape:
    LD A,(RL36_KIND)
    CP TOK_TSTART
    JP Z,regex37_escape
    LD A,(RL37_SINGLE)
    OR A
    JP NZ,regex37_escape
    LD A,(RL36_CLOSE)
    CP 39
    JP Z,regex37_escape
    JP quote59_regex_escape
regex36_escape_raw:
    LD A,92
    CALL lexer32_append
    JP C,parser32_failed
    CALL source32_peek
    JP C,source32_lexical_error
    BIT 7,A
    JP NZ,regex52_source_character
    CALL source32_take
    JP C,source32_lexical_error
    JP regexlex36_byte
regexlex36_dollar:
    CALL lexer32_mark
    CALL source32_take
    CALL source32_peek
    PUSH AF
    CALL lexer32_restore
    POP AF
    CP 48
    JR C,regexlex36_dollar_name
    CP 58
    JP C,quote32_variable
regexlex36_dollar_name:
    CP 36
    JP Z,quote32_variable
    CP 35
    JP Z,quote32_variable
    CP 38
    JP Z,quote32_variable
    CP 39
    JP Z,quote32_variable
    CP 96
    JP Z,quote32_variable
    CP 34
    JP Z,quote32_variable
    CP 123
    JP Z,quote32_variable
    CALL lexer32_identifier_start
    JP C,quote32_variable
    JP regexlex36_take
regexlex36_end:
    CALL quote59_close_pending
    RET C
    RET NZ
    LD A,(RL37_STAGE)
    CP 1
    JP Z,regex37_separator
regex37_end_flags:
    CALL source32_peek
    JR C,regexlex36_finish
    LD B,A
    LD A,(RL36_KIND)
    CP TOK_TSTART
    JP Z,regex37_trans_flags
    CP TOK_SSTART
    LD A,B
    JR NZ,regex37_match_flags
    LD B,16
    CP 103
    JR Z,regexlex36_modifier
    LD B,64
    CP 114
    JR Z,regexlex36_modifier
    JP regex37_normal_flags
regex37_match_flags:
    LD B,A
    LD A,(RL36_KIND)
    CP TOK_MSTART
    LD A,B
    JR NZ,regex37_normal_flags
    LD B,16
    CP 103
    JR Z,regexlex36_modifier
    LD B,32
    CP 99
    JR Z,regexlex36_modifier
regex37_normal_flags:
    LD B,1
    CP 105
    JR Z,regexlex36_modifier
    LD B,2
    CP 109
    JR Z,regexlex36_modifier
    LD B,4
    CP 115
    JR Z,regexlex36_modifier
    LD B,8
    CP 120
    JR Z,regexlex36_modifier
    CALL lexer32_is_word
    JP C,lexer32_unsupported
    JR regexlex36_finish
regexlex36_modifier:
    LD A,B
    CP 8
    JR NZ,regexlex36_modifier_store
    LD A,(RL36_FLAGS)
    AND 8
    JP NZ,lexer32_unsupported
regexlex36_modifier_store:
    LD A,(RL36_FLAGS)
    OR B
    LD (RL36_FLAGS),A
    CALL source32_take
    JP C,parser32_failed
    JP regex37_end_flags
regexlex36_finish:
    XOR A
    LD (RL36_ACTIVE),A
    LD (RL36_PENDING),A
    LD A,(RL37_LITERAL)
    LD B,A
    LD A,(RL36_FLAGS)
    OR B
    LD L,A
    LD H,0
    LD (CC32_TOKEN_VALUE),HL
    LD A,TOK_REND
    JP lexer32_emit
regexlex36_bind:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_BINDMATCH
    JP lexer32_emit
regexlex36_notbind:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_NOTMATCH
    JP lexer32_emit

; An adjacent # after m/qr is a delimiter, not a source comment. Other
; words retain the existing trivia/fat-comma rules.
regexlex36_hash_delimiter:
    CALL source32_peek
    CP 35
    JR NZ,regexlex36_not_hash
    LD A,(CC32_LEX_PREFIX_LENGTH)
    CP 1
    JR NZ,regexlex36_hash_qr
    LD A,(CC32_LEX_PREFIX)
    CP 115
    JR Z,regex37_hash_yes
    CP 121
    JR Z,regex37_hash_yes
    CP 109
    JR NZ,regexlex36_not_hash
regex37_hash_yes:
    LD A,1
    OR A
    RET
regexlex36_hash_qr:
    CP 2
    JR NZ,regexlex36_not_hash
    LD A,(CC32_LEX_PREFIX)
    CP 116
    JR Z,regex37_hash_second_r
    CP 113
    JR NZ,regexlex36_not_hash
regex37_hash_second_r:
    LD A,(CC32_LEX_PREFIX+1)
    CP 114
    JR NZ,regexlex36_not_hash
    LD A,1
    OR A
    RET
regexlex36_not_hash:
    XOR A
    RET

; Numeric capture names stop before following identifier characters.
regexlex36_number_name:
    LD A,(CC32_LEX_KIND)
    CP TOK_VAR
    JP NZ,lexer32_unsupported
    CALL regexlex36_number_scan
    JP C,parser32_failed
    LD A,TOK_VAR
    JP lexer32_name_token
regexlex36_quote_number:
    CALL regexlex36_number_scan
    JP C,parser32_failed
    JP quote32_variable_scanned
regexlex36_number_scan:
    CALL lexer32_clear
    RET C
regexlex36_number_next:
    CALL source32_peek
    JP C,lexer32_word_done
    CP 48
    JR C,regexlex36_number_done
    CP 58
    JR NC,regexlex36_number_done
    CALL source32_take
    RET C
    CALL lexer32_append
    RET C
    JR regexlex36_number_next
regexlex36_number_done:
    XOR A
    RET

regex52_source_character:
    CALL unicode51_literal_source
    JP C,parser32_failed
    JP regexlex36_scan
