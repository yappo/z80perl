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
    LD BC,yypgoto_blocks
    CALL m16_table_block
    LD DE,yypgoto_values
    JP m2_table_word
m14_read_yydefgoto:
    LD DE,yydefgoto
    JP m2_table_word
m14_read_yytable:
    LD DE,yytable
    LD BC,yytable_blocks
    CALL m16_table_block
    LD DE,yytable_values
    JP m2_table_word
m14_read_yycheck:
    LD DE,yycheck
    LD BC,yycheck_blocks
    CALL m16_table_block
    LD DE,yycheck_values
    JP m2_table_word
m14_read_yyr1:
    LD DE,yyr1
    JP m13_table_check_byte
m14_read_yyr2:
    LD DE,yyr2
    JP m13_table_check_byte
