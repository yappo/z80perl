m19_length_keyword:
    LD BC,TOK_LENGTH*256+TOK_LENGTHP
    JP m14_paren_keyword
m19_index_keyword:
    LD BC,TOK_INDEX*256+TOK_INDEXP
    JP m14_paren_keyword
m19_substr_keyword:
    LD BC,TOK_SUBSTR*256+TOK_SUBSTRP
    JP m14_paren_keyword
m19_join_keyword:
    LD BC,TOK_JOIN*256+TOK_JOINP
    JP m14_paren_keyword
