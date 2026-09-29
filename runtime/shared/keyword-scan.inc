; Dispatch exact reserved words. Variables use the separate $ lexer path.
m2_word_end:
    LD HL,(LEX_PTR)
    LD DE,(WORD_START)
    OR A
    SBC HL,DE
    LD (NAME_LENGTH),HL
    LD A,(SUB_EXPECT_NAME)
    OR A
    JP NZ,m11_word_token
    JP m17_word_end
m17_keyword_scan:
    LD IX,m4_keywords
m4_keyword_next:
    LD A,(IX+0)
    OR A
    JP Z,m11_word_token
    LD E,A
    LD D,0
    LD HL,(NAME_LENGTH)
    OR A
    SBC HL,DE
    JR NZ,m4_keyword_skip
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
    JR NZ,m4_keyword_skip
    INC DE
    INC HL
    DEC BC
    LD A,B
    OR C
    JR NZ,m4_keyword_bytes
    LD A,(IX+1)
    JP m2_emit_token
m4_keyword_skip:
    LD E,(IX+0)
    LD D,0
    INC DE
    INC DE
    ADD IX,DE
    JR m4_keyword_next
