; Dispatch exact reserved words. Variables use the separate $ lexer path.
m2_word_end:
    LD HL,(LEX_PTR)
    LD DE,(WORD_START)
    OR A
    SBC HL,DE
    LD (NAME_LENGTH),HL
    LD IX,m4_keywords
m4_keyword_next:
    LD A,(IX+0)
    OR A
    JP Z,m2_error_unsupported
    LD E,A
    LD D,0
    LD HL,(NAME_LENGTH)
    OR A
    SBC HL,DE
    JP NZ,m4_keyword_skip
    LD C,E
    LD B,0
    PUSH IX
    POP DE
    INC DE
    INC DE
    LD HL,(WORD_START)
m4_keyword_bytes:
    LD A,(DE)
    CP (HL)
    JP NZ,m4_keyword_skip
    INC DE
    INC HL
    DEC BC
    LD A,B
    OR C
    JP NZ,m4_keyword_bytes
    LD A,(IX+1)
    JP m2_emit_token
m4_keyword_skip:
    LD E,(IX+0)
    LD D,0
    INC DE
    INC DE
    ADD IX,DE
    JP m4_keyword_next
m4_keywords:
    DB 2,TOK_MY,"my"
    DB 5,TOK_PRINT,"print"
    DB 2,TOK_IF,"if"
    DB 5,TOK_ELSIF,"elsif"
    DB 4,TOK_ELSE,"else"
    DB 0
m4_lbrace:
    CALL m2_take
    LD A,TOK_LBRACE
    JP m2_emit_token
m4_rbrace:
    CALL m2_take
    LD A,TOK_RBRACE
    JP m2_emit_token
m4_equal_token:
    CALL m2_take
    CALL m2_peek
    JP C,m4_assign_token
    CP 61
    JP NZ,m4_assign_token
    CALL m2_take
    LD A,TOK_EQ
    JP m2_emit_token
m4_assign_token:
    LD A,TOK_EQUAL
    JP m2_emit_token
m4_not_token:
    CALL m2_take
    CALL m2_peek
    JP C,m2_error_unsupported
    CP 61
    JP NZ,m2_error_unsupported
    CALL m2_take
    LD A,TOK_NE
    JP m2_emit_token
m4_less_token:
    CALL m2_take
    CALL m2_peek
    JP C,m4_lt_token
    CP 61
    JP NZ,m4_lt_token
    CALL m2_take
    LD A,TOK_LE
    JP m2_emit_token
m4_lt_token:
    LD A,TOK_LT
    JP m2_emit_token
m4_greater_token:
    CALL m2_take
    CALL m2_peek
    JP C,m4_gt_token
    CP 61
    JP NZ,m4_gt_token
    CALL m2_take
    LD A,TOK_GE
    JP m2_emit_token
m4_gt_token:
    LD A,TOK_GT
    JP m2_emit_token
