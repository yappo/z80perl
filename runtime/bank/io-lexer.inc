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
