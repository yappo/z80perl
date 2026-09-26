m14_read_yypact:
    LD DE,yypact
    ADD HL,DE
    LD L,(HL)
    LD H,0
    LD DE,yypact_values
    JP m2_table_word
m14_read_yydefact:
    LD DE,yydefact
    JP m13_table_check_byte
m14_read_yypgoto:
    LD DE,yypgoto
    ADD HL,DE
    LD L,(HL)
    LD H,0
    LD DE,yypgoto_values
    JP m2_table_word
m14_read_yydefgoto:
    LD DE,yydefgoto
    JP m2_table_word
m14_read_yytable:
    PUSH HL
    CALL m18_yytable_low
    POP DE
    PUSH HL
    EX DE,HL
    CALL m18_yytable_high
    LD A,L
    POP HL
    LD H,A
    RET
m18_yytable_low:
    LD DE,yytable_low
    LD BC,yytable_low_blocks
    JP m18_table_block
m18_yytable_high:
    LD DE,yytable_high
    LD BC,yytable_high_blocks
    JP m18_table_block
m14_read_yycheck:
    LD DE,yycheck
    LD BC,yycheck_blocks
    CALL m18_table_block
    LD DE,yycheck_values
    JP m2_table_word
m14_read_yyr1:
    LD DE,yyr1
    JP m13_table_check_byte
m14_read_yyr2:
    LD DE,yyr2
    JP m13_table_check_byte
