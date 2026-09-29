m18_refgen_token:
    CALL m2_take
    CALL m2_peek
    CP 38
    LD A,TOK_REFGEN
    JP NZ,m2_emit_raw
    CALL m2_take
    LD A,1
    LD (SUB_EXPECT_NAME),A
    LD A,TOK_CODEREF
    JP m2_emit_raw
m18_ref_keyword:
    LD BC,TOK_REF*256+TOK_REFP
    JP m14_paren_keyword
; A sigil before $ or { introduces a dereference, otherwise a named variable.
m18_scalar_token:
    LD B,TOK_DOLLAR
    CALL m18_deref_token
    JP Z,m18_emit_deref
    JP m14_scalar_token
m18_array_token:
    LD B,TOK_ATD
    CALL m18_deref_token
    JP Z,m18_emit_deref
    JP m14_array_token
m18_hash_token:
    LD B,TOK_HASHD
    CALL m18_deref_token
    JP Z,m18_emit_deref
    JP m17_hash_token
m18_deref_token:
    LD HL,(LEX_PTR)
    INC HL
    LD A,(HL)
    CP 36
    RET Z
    CP 123
    RET
m18_emit_deref:
    PUSH BC
    CALL m2_take
    POP BC
    LD A,B
    JP m2_emit_raw
; Hash constructors occur where a term is required. A statement-leading brace
; remains a lexical block, as in Perl; +{} explicitly selects a constructor.
m18_lbrace:
    LD A,(TOKEN_KIND)
    CALL m20_check_block_brace
    CP TOK_ARROW
    JP Z,m17_hopen
    CP TOK_DOLLAR
    JP Z,m17_hopen
    CP TOK_ATD
    JP Z,m17_hopen
    CP TOK_HASHD
    JP Z,m17_hopen
    CP TOK_HELEMVAR
    JP Z,m17_hopen
    LD HL,m18_hash_contexts
    LD B,m18_hash_contexts_end-m18_hash_contexts
m18_hash_context_loop:
    CP (HL)
    JR Z,m18_anon_hash_token
    INC HL
    DJNZ m18_hash_context_loop
    JP m4_lbrace
m18_anon_hash_token:
    CALL m2_take
    LD A,TOK_ANONHASH
    JP m2_emit_raw
m18_hash_contexts:
    DB TOK_EQUAL,TOK_COMMA,TOK_LPAREN,TOK_LBRACKET,TOK_PLUS,TOK_RETURN
    DB TOK_QUESTION,TOK_COLON,TOK_OR,TOK_DOR,TOK_AND,TOK_PRINT,TOK_PRINTP
m18_hash_contexts_end:
