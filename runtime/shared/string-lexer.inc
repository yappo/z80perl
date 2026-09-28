; Quotes are CPU-generated token streams. Double quotes / qq emit QSTART,
; STRING/VAR pieces and QEND; q/single quotes emit one STRING constant.
m2_string:
    LD (QUOTE_CHAR),A
    CALL m2_take
    XOR A
    LD (QUOTE_BRACED),A
    LD (QUOTE_PENDING),A
    LD A,(QUOTE_CHAR)
    CP 34
    LD A,2
    JR NZ,m10_quote_open
    LD A,1
m10_quote_open:
    LD (QUOTE_ACTIVE),A
    LD HL,(TOKEN_LINE)
    LD (QUOTE_LINE),HL
    CP 2
    JR Z,m10_quote_next
    LD A,TOK_QSTART
    JP m2_emit_raw
m10_q_open:
    LD B,2
    CP TOK_Q
    JR Z,m10_q_mode
    LD B,1
m10_q_mode:
    LD A,B
    LD (QUOTE_ACTIVE),A
    CALL m10_skip_space
    CP 123
    JP NZ,m2_error_unsupported
    CALL m2_take
    LD A,125
    LD (QUOTE_CHAR),A
    LD A,1
    LD (QUOTE_BRACED),A
    LD HL,1
    LD (QUOTE_DEPTH),HL
    XOR A
    LD (QUOTE_PENDING),A
    LD A,(QUOTE_ACTIVE)
    JR m10_quote_open
; Also used after print: next token '(' selects Perl's function-like form.
m10_skip_space:
    CALL m2_peek
    RET C
    CP 32
    JR Z,m10_skip_one
    CP 9
    JR Z,m10_skip_one
    CP 10
    JR Z,m10_skip_one
    CP 13
    RET NZ
m10_skip_one:
    CALL m2_take
    JR m10_skip_space
m10_print_token:
    CALL m10_skip_space
    CP 35
    JR NZ,m10_print_looked
m10_print_comment:
    CALL m2_take
    JR C,m10_print_looked
    CP 10
    JR NZ,m10_print_comment
    JR m10_print_token
m10_print_looked:
    CP 40
    LD A,TOK_PRINT
    JP NZ,m2_emit_raw
    LD A,TOK_PRINTP
    JP m2_emit_raw
m10_quote_next:
    LD HL,(QUOTE_LINE)
    LD (TOKEN_LINE),HL
    LD (ERROR_LINE),HL
    LD HL,(LEX_PTR)
    LD DE,SOURCE_BASE
    OR A
    SBC HL,DE
    LD (TOKEN_OFFSET),HL
    LD A,(QUOTE_PENDING)
    OR A
    JP NZ,m10_quote_end_token
    LD HL,(CONST_PTR)
    LD (STRING_START),HL
m10_quote_scan:
    CALL m2_peek
    JP C,m2_error_lexical
    LD B,A
    LD A,(QUOTE_ACTIVE)
    CP 1
    JR NZ,m10_quote_take
    LD A,B
    CP 64
    JP Z,m2_error_unsupported
    CP 36
    JP Z,m10_quote_variable_boundary
m10_quote_take:
    CALL m2_take
    LD B,A
    CP 92
    JR Z,m10_quote_escape
    LD A,(QUOTE_BRACED)
    OR A
    JR Z,m10_quote_simple_end
    LD A,B
    CP 123
    JR Z,m10_quote_open_brace
    CP 125
    JR NZ,m10_quote_append
    LD HL,(QUOTE_DEPTH)
    DEC HL
    LD (QUOTE_DEPTH),HL
    LD A,H
    OR L
    JP Z,m10_quote_closed
    LD A,B
    JR m10_quote_append
m10_quote_open_brace:
    LD HL,(QUOTE_DEPTH)
    INC HL
    LD (QUOTE_DEPTH),HL
    LD A,B
    JR m10_quote_append
m10_quote_simple_end:
    LD A,(QUOTE_CHAR)
    CP B
    JR Z,m10_quote_closed
    LD A,B
m10_quote_append:
    CALL m2_append_byte
    JR m10_quote_scan
m10_quote_escape:
    CALL m2_take
    JP C,m2_error_lexical
    LD B,A
    LD A,(QUOTE_ACTIVE)
    CP 1
    JR Z,m10_quote_double_escape
    LD A,B
    CP 92
    JR Z,m10_quote_append
    LD A,(QUOTE_CHAR)
    CP B
    LD A,B
    JR Z,m10_quote_append
    LD A,(QUOTE_BRACED)
    OR A
    LD A,B
    JR Z,m10_quote_preserve_escape
    CP 123
    JR Z,m10_quote_append
m10_quote_preserve_escape:
    PUSH AF
    LD A,92
    CALL m2_append_byte
    POP AF
    JR m10_quote_append
m10_quote_double_escape:
    LD A,B
    CP 110
    JR Z,m10_quote_lf
    CP 114
    JR Z,m10_quote_cr
    CP 116
    JR Z,m10_quote_tab
    CP 92
    JR Z,m10_quote_append
    CP 34
    JR Z,m10_quote_append
    CP 36
    JR Z,m10_quote_append
    CP 64
    JR Z,m10_quote_append
    LD A,(QUOTE_BRACED)
    OR A
    JP Z,m2_error_lexical
    LD A,B
    CP 123
    JR Z,m10_quote_append
    CP 125
    JR Z,m10_quote_append
    JP m2_error_lexical
m10_quote_lf:
    LD A,10
    JR m10_quote_append
m10_quote_cr:
    LD A,13
    JR m10_quote_append
m10_quote_tab:
    LD A,9
    JR m10_quote_append
m10_quote_closed:
    LD A,(QUOTE_ACTIVE)
    CP 2
    JR Z,m10_quote_single_closed
    LD A,1
    LD (QUOTE_PENDING),A
    CALL m10_quote_has_bytes
    JR Z,m10_quote_end_token
    JP m2_string_end
m10_quote_single_closed:
    XOR A
    LD (QUOTE_ACTIVE),A
    JP m2_string_end
m10_quote_end_token:
    XOR A
    LD (QUOTE_ACTIVE),A
    LD (QUOTE_PENDING),A
    LD A,TOK_QEND
    JP m2_emit_raw
m10_quote_has_bytes:
    LD HL,(CONST_PTR)
    LD DE,(STRING_START)
    OR A
    SBC HL,DE
    RET
m10_quote_variable_boundary:
    CALL m10_quote_has_bytes
    JP NZ,m2_string_end
    CALL m2_take
    XOR A
    LD (INTERP_BRACED),A
    CALL m2_peek
    JP C,m2_error_unsupported
    CP 123
    JR NZ,m10_interp_first
    CALL m2_take
    LD A,1
    LD (INTERP_BRACED),A
    CALL m2_peek
    JP C,m2_error_unsupported
m10_interp_first:
    CP 48
    JR C,m10_interp_word
    CP 58
    JP C,m2_error_unsupported
m10_interp_word:
    CALL m2_is_word
    JP NC,m2_error_unsupported
    LD HL,(LEX_PTR)
    LD (WORD_START),HL
m10_interp_scan:
    CALL m2_take
    CALL m2_peek
    JP C,m2_error_lexical
    CALL m2_is_word
    JR C,m10_interp_scan
    LD HL,(LEX_PTR)
    LD DE,(WORD_START)
    OR A
    SBC HL,DE
    LD (NAME_LENGTH),HL
    LD A,(INTERP_BRACED)
    OR A
    JR Z,m10_interp_unbraced
    CALL m2_take
    CP 125
    JP NZ,m2_error_unsupported
    JR m10_interp_ready
m10_interp_unbraced:
    CALL m2_peek
    CP 91
    JP Z,m2_error_unsupported
    CP 123
    JP Z,m2_error_unsupported
    CP 58
    JR Z,m13_interp_colon
    CP 39
    JP Z,m2_error_unsupported
    CP 45
    JR NZ,m10_interp_ready
    LD HL,(LEX_PTR)
    INC HL
    LD A,(HL)
    CP 62
    JP Z,m2_error_unsupported
m10_interp_ready:
    XOR A
    LD (NAME_SIGIL),A
    CALL m3_intern_name
    LD (TOKEN_VALUE),HL
    LD A,TOK_VAR
    JP m2_emit_raw
m10_dot:
    CALL m2_take
    CALL m2_peek
    CP 61
    JP Z,m13_acat_token
    LD A,TOK_DOT
    JP m2_emit_raw

m13_interp_colon:
    LD HL,(LEX_PTR)
    INC HL
    LD A,(HL)
    CP 58
    JP Z,m2_error_unsupported
    JR m10_interp_ready
