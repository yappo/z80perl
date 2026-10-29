; Recognize a scalar output handle only when another term follows it.
; Commas/operators keep ordinary print-expression parsing. The parser's
; current position also covers parenthesized print without a global flag.
lexer46_print_variable:
    LD A,(CC32_LEX_KIND)
    CP TOK_VAR
    JR Z,lexer46_print_check
    OR A
    RET
lexer46_print_check:
    LD HL,TOK_PRINTVAR
    CALL parser32_token_position
    RET C
    OR A
    RET Z
    CALL lexer32_trivia
    CP 34
    JR Z,lexer46_print_yes
    CP 39
    JR Z,lexer46_print_yes
    CP 36
    JR Z,lexer46_print_yes
    CP 64
    JR Z,lexer46_print_yes
    CP 92
    JR Z,lexer46_print_yes
    CALL lexer32_is_word
    JR C,lexer46_print_yes
    OR A
    RET
lexer46_print_yes:
    LD A,TOK_PRINTVAR
    LD (CC32_LEX_KIND),A
    XOR A
    RET

CC47_WORD_FOLLOW EQU 0xC9ED
lexer48_safe_diamond:
    CALL source32_take
    CALL source32_take
    CP 62
    JP NZ,lexer32_unsupported
    CALL source32_take
    CP 62
    JP NZ,lexer32_unsupported
    LD A,TOK_SAFEDIAMOND
    JP lexer32_emit

lexer47_handle_parenthesis:
    LD A,(CC47_WORD_FOLLOW)
    CP 40
    JP Z,lexer32_identifier
    LD HL,TOK_FHNAME
    CALL parser32_token_position
    JP C,parser32_failed
    OR A
    JP Z,lexer32_identifier
    CALL lexer32_text_value
    JP C,parser32_failed
    LD HL,(CC32_TOKEN_VALUE)
    LD DE,(CC32_TOKEN_VALUE+2)
    XOR A
    CALL compiler32_function
    JP C,parser32_failed
    CALL fold32_visible_definition
    JP C,parser32_failed
    LD A,(FN32_CACHE+24)
    AND 10
    LD A,TOK_IDENT
    JP NZ,lexer32_emit
    LD A,TOK_FHNAME
    JP lexer32_emit
