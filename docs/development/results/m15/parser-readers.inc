m14_read_yypact:
    LD DE,yypact
    JP m2_table_word
m14_read_yydefact:
    LD DE,yydefact
    JP m13_table_check_byte
m14_read_yypgoto:
    LD DE,yypgoto
    JP m2_table_word
m14_read_yydefgoto:
    LD DE,yydefgoto
    JP m13_table_check_byte
m14_read_yytable:
    LD DE,yytable
    JP m13_table_check_byte
m14_read_yycheck:
    LD DE,yycheck
    JP m13_table_check_byte
m14_read_yyr1:
    LD DE,yyr1
    JP m13_table_check_byte
m14_read_yyr2:
    LD DE,yyr2
    JP m13_table_check_byte
