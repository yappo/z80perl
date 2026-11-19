; Less frequent lexer cleanup/control-name entries kept outside the full lexer ROM.
quote42_destroy:
    LD HL,(QI42_STACK)
    LD DE,(QI42_STACK+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP vec_delete

quote39_control_name:
    CALL lexer41_control_first
    RET C
    LD A,(CC32_LEX_INTERP)
    OR A
    JR Z,quote41_control_ready
    CALL lexer41_control_tail
    RET C
quote41_control_ready:
    JP quote32_variable_scanned


lexer32_assign_ador:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_ADOR
    JP lexer32_emit

lexer32_assign_aand:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_AAND
    JP lexer32_emit

lexer32_assign_aor:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_AOR
    JP lexer32_emit


lexer32_pair_45_62:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_ARROW
    JP lexer32_emit

lexer32_pair_43_43:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_INC
    JP lexer32_emit
lexer32_pair_45_45:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_DEC
    JP lexer32_emit

; Reference-token entry shares no ROM-local data pointers.
lexer32_refgen:
    CALL source32_take
    CALL source32_peek
    LD B,A
    LD A,(RC38_ACTIVE_CLOSE)
    OR A
    JR Z,lexer38_reference
    CP B
    LD A,B
    JP Z,lexer38_character
lexer38_reference:
    LD A,B
    CP 38
    LD A,TOK_REFGEN
    JP NZ,lexer32_emit
    CALL source32_take
    CALL symbollex32_expect_name
    LD A,TOK_CODEREF
    JP lexer32_emit

; Like Perl's UNI(OP_CHOP/OP_CHOMP), share syntax and carry the OP kind.
; A is its length, read before switching away from the keyword ROM.
lexer59_chop_keyword:
    CP 4
    LD HL,160
    JR NZ,lexer59_chop_kind
    LD L,169
lexer59_chop_kind:
    LD (CC32_TOKEN_VALUE),HL
    LD A,TOK_CHOMP
    JP lexer32_keyword_regular

lexer32_eof:
    JP regex38_eof
lexer38_plain_eof:
    LD A,(CC32_ERRNO)
    OR A
    JP NZ,parser32_sticky_error
    XOR A
    JP lexer32_emit

lexer59_word_or:
    CP 3
    LD HL,36
    JR NZ,lexer59_word_or_value
    LD L,170
lexer59_word_or_value:
    LD (CC32_TOKEN_VALUE),HL
    LD A,TOK_WOR
    JP lexer32_emit

lexer59_upper_keyword:
    LD HL,164
    CP 9
    JR NZ,lexer59_upper_first
    LD L,172
    JR lexer59_upper_value
lexer59_upper_first:
    CP 7
    JR NZ,lexer59_upper_value
    LD L,173
lexer59_upper_value:
    LD (CC32_TOKEN_VALUE),HL
    LD A,TOK_UC
    JP lexer32_keyword_regular
