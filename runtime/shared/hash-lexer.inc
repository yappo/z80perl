m17_hash_token:
    LD A,2
    LD (NAME_SIGIL),A
    LD A,TOK_HVAR
    LD (ARRAY_TOKEN),A
    JP m3_variable_token
m17_element_kind:
    LD A,2
    LD (NAME_SIGIL),A
    LD A,TOK_HELEMVAR
    LD (ARRAY_TOKEN),A
    RET
m17_hopen:
    CALL m2_take
    LD A,TOK_HOPEN
    JP m2_emit_raw
m17_fat_comma:
    CALL m2_take
    LD A,TOK_COMMA
    JP m2_emit_raw
m17_exists_keyword:
    LD BC,TOK_EXISTS*256+TOK_EXISTSP
    JP m14_paren_keyword
m17_delete_keyword:
    LD BC,TOK_DELETE*256+TOK_DELETEP
    JP m14_paren_keyword
; Quote a word before =>, or a sole word inside a hash subscript. Do this before
; reserved word dispatch, so $h{print} and (undef=>...) are literal keys.
m17_word_end:
    CALL m11_skip_trivia
    CP 61
    JP Z,m17_word_arrow
    CP 125
    JP NZ,m17_keyword_scan
    LD A,(TOKEN_KIND)
    CP TOK_HOPEN
    JP NZ,m17_keyword_scan
    JP m17_word_string
m17_word_arrow:
    LD HL,(LEX_PTR)
    INC HL
    LD A,(HL)
    CP 62
    JP NZ,m17_keyword_scan
m17_word_string:
    LD HL,(CONST_PTR)
    LD (STRING_START),HL
    LD HL,(WORD_START)
    LD BC,(NAME_LENGTH)
m17_word_copy:
    LD A,(HL)
    PUSH HL
    PUSH BC
    CALL m2_append_byte
    POP BC
    POP HL
    INC HL
    DEC BC
    LD A,B
    OR C
    JP NZ,m17_word_copy
    JP m2_string_end
