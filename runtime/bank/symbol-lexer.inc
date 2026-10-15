; '&' is binary after a term; at the beginning of a term it introduces a
; sub call. The identical byte remains BITAND in arithmetic expressions.
symbollex32_amp:
    LD HL,TOK_AMP
    CALL parser32_token_position
    JP C,parser32_failed
    OR A
    JP Z,bytelex32_and
    CALL symbollex32_expect_name
    LD A,TOK_AMP
    JP lexer32_emit
symbollex32_expect_name:
    CALL lexer32_trivia
    CP 58
    JR Z,symbollex32_named
    CALL lexer32_identifier_start
    RET NC
symbollex32_named:
    LD A,1
    LD (CC32_LEX_EXPECT_NAME),A
    RET
symbollex32_glob:
    CALL source32_take
    RET C
    CALL symbollex32_expect_name
    LD A,TOK_GLOBSTAR
    JP lexer32_emit
