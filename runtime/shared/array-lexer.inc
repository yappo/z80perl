m14_variable_kind:
    LD A,(ARRAY_TOKEN)
    CP TOK_VAR
    RET NZ
    CALL m11_skip_trivia
    CP 123
    JP Z,m17_element_kind
    CP 91
    RET NZ
    LD A,1
    LD (NAME_SIGIL),A
    LD A,TOK_ELEMVAR
    LD (ARRAY_TOKEN),A
    RET
m14_lbracket:
    CALL m2_take
    LD A,TOK_LBRACKET
    JP m2_emit_raw
m14_rbracket:
    CALL m2_take
    LD A,TOK_RBRACKET
    JP m2_emit_raw
m14_scalar_keyword:
    LD BC,TOK_SCALAR*256+TOK_SCALARP
    JP m14_paren_keyword
m14_push_keyword:
    LD BC,TOK_PUSH*256+TOK_PUSHP
    JP m14_paren_keyword
m14_unshift_keyword:
    LD BC,TOK_UNSHIFT*256+TOK_UNSHIFTP
m14_paren_keyword:
    PUSH BC
    CALL m11_skip_trivia
    POP BC
    CP 40
    LD A,B
    JP NZ,m2_emit_raw
    LD A,C
    JP m2_emit_raw
m14_qw_open:
    CALL m10_skip_space
    LD B,41
    CP 40
    JP Z,m14_qw_opened
    LD B,125
    CP 123
    JP NZ,m2_error_unsupported
m14_qw_opened:
    LD (QW_OPEN),A
    LD A,B
    LD (QW_CLOSE),A
    CALL m2_take
    LD A,1
    LD (QW_ACTIVE),A
    XOR A
    LD (QW_COMMA),A
    LD HL,0
    LD (QW_DEPTH),HL
    LD A,TOK_LPAREN
    JP m2_emit_raw
m14_qw_next:
    CALL m10_skip_space
    JP C,m2_error_lexical
    LD B,A
    LD A,(QW_CLOSE)
    CP B
    JP NZ,m14_qw_not_closed
    LD HL,(QW_DEPTH)
    LD A,H
    OR L
    JP Z,m14_qw_closed
m14_qw_not_closed:
    LD A,(QW_COMMA)
    OR A
    JP Z,m14_qw_word
    XOR A
    LD (QW_COMMA),A
    LD A,TOK_COMMA
    JP m2_emit_raw
m14_qw_word:
    LD HL,(CONST_PTR)
    LD (STRING_START),HL
m14_qw_scan:
    CALL m2_peek
    JP C,m2_error_lexical
    LD B,A
    CP 32
    JP Z,m14_qw_word_end
    CP 9
    JP Z,m14_qw_word_end
    CP 10
    JP Z,m14_qw_word_end
    CP 13
    JP Z,m14_qw_word_end
    LD A,(QW_CLOSE)
    CP B
    JP Z,m14_qw_close_inner
    LD A,(QW_OPEN)
    CP B
    JP NZ,m14_qw_take
    LD HL,(QW_DEPTH)
    INC HL
    LD (QW_DEPTH),HL
m14_qw_take:
    CALL m2_take
    CP 92
    JP NZ,m14_qw_append
    CALL m2_peek
    JP C,m2_error_lexical
    LD B,A
    CP 92
    JP Z,m14_qw_escaped
    LD A,(QW_CLOSE)
    CP B
    JP Z,m14_qw_escaped
    LD A,(QW_OPEN)
    CP B
    JP Z,m14_qw_escaped
    LD A,92
    JP m14_qw_append
m14_qw_escaped:
    CALL m2_take
m14_qw_append:
    CALL m2_append_byte
    JP m14_qw_scan
m14_qw_close_inner:
    LD HL,(QW_DEPTH)
    LD A,H
    OR L
    JP Z,m14_qw_word_end
    DEC HL
    LD (QW_DEPTH),HL
    JP m14_qw_take
m14_qw_word_end:
    LD A,1
    LD (QW_COMMA),A
    JP m2_string_end
m14_qw_closed:
    CALL m2_take
    XOR A
    LD (QW_ACTIVE),A
    LD A,TOK_RPAREN
    JP m2_emit_raw
