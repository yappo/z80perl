; Quoted text is a Z80-generated token sequence. q/single quote -> STRING;
; double/qq -> QSTART, STRING/VAR pieces, QEND; qw -> (, words/commas, ).
quote32_open:
    LD (CC32_LEX_CLOSE),A
    CP 34
    LD A,2
    JR NZ,quote32_open_mode
    LD A,1
quote32_open_mode:
    LD (CC32_LEX_QUOTE),A
    XOR A
    LD (CC32_LEX_BRACED),A
    LD (CC32_LEX_PENDING),A
    CALL source32_take
    JP C,parser32_failed
quote32_started:
    LD A,(CC32_LEX_QUOTE)
    CP 2
    JP Z,quote32_next
    LD A,TOK_QSTART
    JP lexer32_emit
quote32_keyword:
    CP TOK_QSTART
    LD A,2
    JR Z,quote32_keyword_mode
    LD A,1
quote32_keyword_mode:
    LD (CC32_LEX_QUOTE),A
    CALL lexer32_space
    JP C,source32_lexical_error
    CALL lexer32_is_word
    JP C,lexer32_unsupported
    CP 32
    JP C,lexer32_unsupported
    LD B,A
    CP 123
    LD A,125
    JR Z,quote41_delimiter
    LD A,B
    CP 40
    LD A,41
    JR Z,quote41_delimiter
    LD A,B
    CP 91
    LD A,93
    JR Z,quote41_delimiter
    LD A,B
    CP 60
    LD A,62
    JR Z,quote41_delimiter
    LD A,B
    LD B,0
quote41_delimiter:
    LD (CC32_LEX_CLOSE),A
    LD A,B
    ; Zero for an unpaired delimiter; otherwise the actual opening byte.
    LD (CC32_LEX_BRACED),A
    CALL source32_take
    JP C,parser32_failed
    LD HL,1
    LD (CC32_LEX_DEPTH),HL
    LD HL,0
    LD (CC32_LEX_DEPTH+2),HL
    XOR A
    LD (CC32_LEX_PENDING),A
    JR quote32_started
quote32_next:
    CALL quote59_pending
    RET C
    RET NZ
    LD A,(CC32_LEX_PENDING)
    OR A
    JP NZ,quote32_end
    CALL lexer32_clear
    JP C,parser32_failed
quote32_scan:
    LD A,(HD59_ACTIVE)
    CP 1
    JR NZ,quote59_scan_body
    LD A,(CC32_LEX_CLOSE)
    OR A
    JR NZ,quote59_scan_body
    CALL heredoc59_quote_boundary
    JP Z,quote32_closed
quote59_scan_body:
    LD A,(RL36_ACTIVE)
    OR A
    JP NZ,regexlex36_scan
    CALL source32_peek
    JP C,source32_lexical_error
    BIT 7,A
    JP NZ,unicode51_quote_source
    LD A,(HD59_ACTIVE)
    OR A
    JR NZ,quote59_no_bulk
    CALL quote32_bulk
    JP C,parser32_failed
    JR NZ,quote32_scan
quote59_no_bulk:
    LD A,(CC32_BYTE)
    LD (CC32_LEX_CHAR),A
    LD A,(CC32_LEX_QUOTE)
    CP 1
    JR NZ,quote32_take
    LD A,(CC32_LEX_CHAR)
    CP 64
    JP Z,quote32_variable
    CP 36
    JP Z,quote32_variable
quote32_take:
    CALL source32_take
    JP C,parser32_failed
    LD (CC32_LEX_CHAR),A
    LD A,(HD59_ACTIVE)
    OR A
    JR Z,quote59_escape_ready
    LD A,(CC32_LEX_CLOSE)
    OR A
    JR NZ,quote59_escape_ready
    LD A,(CC32_LEX_QUOTE)
    CP 2
    JP Z,quote32_append_char
quote59_escape_ready:
    LD A,(CC32_LEX_CHAR)
    CP 92
    JR NZ,quote41_not_backslash
    LD A,(CC32_LEX_CLOSE)
    CP 92
    JP Z,quote32_closed
    JP quote32_escape
quote41_not_backslash:
    LD A,(CC32_LEX_BRACED)
    OR A
    JR Z,quote32_simple_close
    LD B,A
    LD A,(CC32_LEX_CHAR)
    CP B
    JR Z,quote32_open_brace
    LD B,A
    LD A,(CC32_LEX_CLOSE)
    CP B
    JR NZ,quote32_append_char
    CALL quote32_decrement
    JR Z,quote32_closed
    JR quote32_append_char
quote32_open_brace:
    LD HL,CC32_LEX_DEPTH
    CALL source32_increment
    JP C,parser32_failed
    JR quote32_append_char
quote32_simple_close:
    LD A,(CC32_LEX_CLOSE)
    LD B,A
    LD A,(CC32_LEX_CHAR)
    CP B
    JR Z,quote32_closed
quote32_append_char:
    LD A,(CC32_LEX_CHAR)
quote32_append:
    CALL lexer32_append
    JP C,parser32_failed
    JR quote32_scan
quote32_decrement:
    LD HL,(CC32_LEX_DEPTH)
    LD A,H
    OR L
    JR NZ,quote32_decrement_low
    LD HL,(CC32_LEX_DEPTH+2)
    DEC HL
    LD (CC32_LEX_DEPTH+2),HL
    LD HL,0
quote32_decrement_low:
    DEC HL
    LD (CC32_LEX_DEPTH),HL
    LD DE,(CC32_LEX_DEPTH+2)
    LD A,H
    OR L
    OR D
    OR E
    RET
quote32_closed:
    LD A,(CC32_LEX_QUOTE)
    CP 2
    JR Z,quote32_single_closed
    LD A,1
    LD (CC32_LEX_PENDING),A
    CALL quote32_has_bytes
    JR Z,quote32_end
    JR quote32_string
quote32_single_closed:
    XOR A
    LD (CC32_LEX_QUOTE),A
quote32_string:
    LD A,TOK_STRING
    JP lexer32_text_token
quote32_end:
    CALL quote59_close_pending
    RET C
    RET NZ
    XOR A
    LD (CC32_LEX_QUOTE),A
    LD (CC32_LEX_PENDING),A
    LD A,TOK_QEND
    JP lexer32_emit
quote32_has_bytes:
    LD A,(CC32_LEX_PREFIX_LENGTH)
    OR A
    RET
quote32_escape:
    CALL source32_take
    JP C,source32_lexical_error
    LD (CC32_LEX_CHAR),A
    BIT 7,A
    JP NZ,unicode59_quoted_escape
quote59_escape_ascii:
    LD B,A
    LD A,(RC38_ACTIVE_CLOSE)
    OR A
    JR Z,quote38_regular_escape
    CP B
    LD A,B
    JP Z,quote32_append
quote38_regular_escape:
    LD A,(CC32_LEX_QUOTE)
    CP 1
    JR Z,quote32_double_escape
    LD A,(CC32_LEX_CHAR)
    CP 92
    JR Z,quote32_append
    LD B,A
    LD A,(CC32_LEX_CLOSE)
    CP B
    JR Z,quote32_append_char
    LD A,(CC32_LEX_BRACED)
    OR A
    JR Z,quote32_preserve_escape
    CP B
    JR Z,quote32_append_char
quote32_preserve_escape:
    LD A,(CC32_LEX_CHAR)
    PUSH AF
    LD A,92
    CALL lexer32_append
    POP BC
    JP C,parser32_failed
    LD A,B
    JR quote32_append
quote32_double_escape:
    LD A,(CC32_LEX_CHAR)
    BIT 7,A
    JP NZ,unicode59_double_escape
    CP 81
    JP Z,quote59_escape_start
    CP 69
    JP Z,quote59_escape_end
    CP 110
    JR Z,quote32_lf
    CP 114
    JR Z,quote32_cr
    CP 116
    JR Z,quote32_tab
    CP 92
    JR Z,quote32_append
    CP 34
    JR Z,quote32_append
    CP 36
    JR Z,quote32_append
    CP 64
    JR Z,quote32_append
    LD B,A
    LD A,(CC32_LEX_BRACED)
    OR A
    JR Z,quote41_escape_close
    CP B
    JR Z,quote32_append_char
quote41_escape_close:
    LD A,(CC32_LEX_CLOSE)
    CP B
    JR Z,quote32_append_char
    LD A,B
    CALL lexer32_is_word
    JP NC,quote32_append
    JP bytelex32_escape
quote32_lf:
    LD A,10
    JR quote32_append
quote32_cr:
    LD A,13
    JR quote32_append
quote32_tab:
    LD A,9
    JR quote32_append
quote32_variable:
    CALL source32_peek
    CP 64
    JR NZ,quote59_variable_token
    CALL quote59_array_interpolation
    JR C,quote59_variable_token
    CALL source32_take
    LD A,64
    JP quote32_append
quote59_variable_token:
    CALL quote32_has_bytes
    JP NZ,quote32_string
    CALL source32_take
    CP 64
    LD A,TOK_VAR
    JR NZ,quote37_scalar
    LD A,TOK_AVAR
quote37_scalar:
    LD (CC32_LEX_KIND),A
    XOR A
    LD (CC32_LEX_INTERP),A
    CALL source32_peek
    JP C,source32_lexical_error
    CP 36
    JP Z,quote59_indirect_dollar
    CP 35
    JP Z,quote59_array_last
    CP 123
    JR NZ,quote32_variable_first
    CALL quote59_braced_expression
    JP C,parser32_failed
    CP 2
    JP Z,quote59_braced_element
    OR A
    JP NZ,quote59_expression
    CALL source32_take
    LD A,1
    LD (CC32_LEX_INTERP),A
    CALL lexer32_space
    JP C,source32_lexical_error
quote32_variable_first:
    CP 63
    JR Z,quote37_special
    CP 33
    JR Z,quote37_special
    CP 93
    JR Z,quote37_special
    CP 47
    JR Z,quote37_special
    CP 94
    JP Z,quote39_control_name
    CP 34
    JR Z,quote37_special
    CP 38
    JR Z,quote37_special
    CP 39
    JR Z,quote37_special
    CP 96
    JR Z,quote37_special
    CP 43
    JR Z,quote37_special
    CP 45
    JR Z,quote37_special
    CP 64
    JR NZ,quote32_regular_name
quote37_special:
    CALL lexer32_clear
    RET C
    CALL source32_take
    CALL lexer32_append
    RET C
    JR quote32_variable_scanned
quote32_regular_name:
    CP 48
    JR C,quote32_identifier
    CP 58
    JP C,regexlex36_quote_number
quote32_identifier:
    CP 58
    JR Z,quote32_variable_scan
    CALL lexer32_identifier_start
    JP NC,lexer32_unsupported
quote32_variable_scan:
    CALL lexer32_scan_word
    JP C,parser32_failed
quote32_variable_scanned:
    LD A,(CC32_LEX_INTERP)
    OR A
    JR Z,quote32_variable_unbraced
    CALL lexer32_space
    JP C,source32_lexical_error
    CALL source32_take
    JP C,source32_lexical_error
    CP 125
    JP NZ,lexer32_unsupported
    JR quote32_variable_done
quote32_variable_unbraced:
    CALL source32_peek
    JP C,source32_lexical_error
    CP 91
    JP Z,quote42_array
    CP 123
    JP Z,quote42_hash
    CP 58
    JR Z,quote32_variable_colon
    CP 45
    JR NZ,quote32_variable_done
    CALL lexer32_ahead
    CP 62
    JP Z,quote59_arrow_reference
    JR quote32_variable_done
quote32_variable_colon:
    CALL lexer32_ahead
    CP 58
    JP Z,lexer32_unsupported
quote32_variable_done:
    LD A,(CC32_LEX_KIND)
    JP lexer32_name_token
quote32_qw_open:
    CALL lexer32_space
    JP C,source32_lexical_error
    CALL lexer32_is_word
    JP C,lexer32_unsupported
    CP 32
    JP C,lexer32_unsupported
    LD (CC32_LEX_OPEN),A
    CP 40
    LD A,41
    JR Z,quote32_qw_opened
    LD A,(CC32_LEX_OPEN)
    CP 123
    LD A,125
    JR Z,quote32_qw_opened
    LD A,(CC32_LEX_OPEN)
    CP 91
    LD A,93
    JR Z,quote32_qw_opened
    LD A,(CC32_LEX_OPEN)
    CP 60
    LD A,62
    JR Z,quote32_qw_opened
    ; Unpaired punctuation terminates at the same byte and never nests.
    LD A,(CC32_LEX_OPEN)
    LD B,A
    XOR A
    LD (CC32_LEX_OPEN),A
    LD A,B
quote32_qw_opened:
    LD (CC32_LEX_CLOSE),A
    CALL source32_take
    LD A,1
    LD (CC32_LEX_QW),A
    XOR A
    LD (CC32_LEX_QW_COMMA),A
    LD HL,0
    LD (CC32_LEX_DEPTH),HL
    LD (CC32_LEX_DEPTH+2),HL
    LD A,TOK_LPAREN
    JP lexer32_emit
quote32_qw_next:
    CALL lexer32_space
    JP C,source32_lexical_error
    LD B,A
    LD A,(CC32_LEX_CLOSE)
    CP B
    JR NZ,quote32_qw_comma
    LD HL,(CC32_LEX_DEPTH)
    LD DE,(CC32_LEX_DEPTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,quote32_qw_closed
quote32_qw_comma:
    LD A,(CC32_LEX_QW_COMMA)
    OR A
    JR Z,quote32_qw_word
    XOR A
    LD (CC32_LEX_QW_COMMA),A
    LD A,TOK_COMMA
    JP lexer32_emit
quote32_qw_word:
    CALL lexer32_clear
    JP C,parser32_failed
quote32_qw_scan:
    CALL source32_peek
    JP C,source32_lexical_error
    BIT 7,A
    JP NZ,unicode51_qw_source
    LD (CC32_LEX_CHAR),A
    CP 32
    JR Z,quote32_qw_word_end
    CP 9
    JR Z,quote32_qw_word_end
    CP 10
    JR Z,quote32_qw_word_end
    CP 13
    JR Z,quote32_qw_word_end
    LD B,A
    LD A,(CC32_LEX_CLOSE)
    CP B
    JR Z,quote32_qw_close_inner
    LD A,(CC32_LEX_OPEN)
    CP B
    JR NZ,quote32_qw_take
    LD HL,CC32_LEX_DEPTH
    CALL source32_increment
    JP C,parser32_failed
quote32_qw_take:
    CALL source32_take
    JP C,parser32_failed
    CP 92
    JR NZ,quote32_qw_append
    CALL source32_peek
    JP C,source32_lexical_error
    LD B,A
    CP 92
    JR Z,quote32_qw_escaped
    LD A,(CC32_LEX_CLOSE)
    CP B
    JR Z,quote32_qw_escaped
    LD A,(CC32_LEX_OPEN)
    CP B
    JR Z,quote32_qw_escaped
    LD A,92
    JR quote32_qw_append
quote32_qw_escaped:
    CALL source32_take
    JP C,parser32_failed
quote32_qw_append:
    CALL lexer32_append
    JP C,parser32_failed
    JR quote32_qw_scan
quote32_qw_close_inner:
    LD HL,(CC32_LEX_DEPTH)
    LD DE,(CC32_LEX_DEPTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,quote32_qw_word_end
    CALL quote32_decrement
    JR quote32_qw_take
quote32_qw_word_end:
    LD A,1
    LD (CC32_LEX_QW_COMMA),A
    JP quote32_string
quote32_qw_closed:
    CALL source32_take
    XOR A
    LD (CC32_LEX_QW),A
    LD A,TOK_RPAREN
    JP lexer32_emit
