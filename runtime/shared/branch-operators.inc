m4_lbrace:
    LD A,(TOKEN_KIND)
    CP TOK_HELEMVAR
    JP Z,m17_hopen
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
    CP 62
    JP Z,m17_fat_comma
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
    JP C,m13_not_token
    CP 61
    JP NZ,m13_not_token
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
    CALL m2_peek
    CP 62
    JP Z,m13_ncmp_token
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
