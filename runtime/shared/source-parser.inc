m2_boot:
    DI
    LD SP,CPU_STACK_TOP
    LD HL,M2_STATE_BASE
    LD DE,M2_STATE_BASE+1
    LD BC,M2_STATE_END-M2_STATE_BASE-1
    LD (HL),0
    LDIR
    CALL m3_init
    LD HL,1
    LD (ERROR_LINE),HL
    LD (LEX_LINE),HL
    LD HL,SOURCE_BASE
    LD (LEX_PTR),HL
    LD HL,CONST_BASE
    LD (CONST_PTR),HL
    LD A,4
    OUT (PORT_PHASE),A
    LD HL,(SOURCE_LENGTH)
    LD DE,SOURCE_END-SOURCE_BASE+1
    OR A
    SBC HL,DE
    JP NC,m2_error_source
    ADD HL,DE
    LD DE,SOURCE_BASE
    ADD HL,DE
    LD (SRC_LIMIT),HL
    ; Validate the entire byte stream, including comments, before tokenizing.
m2_validate:
    LD HL,(LEX_LINE)
    LD (ERROR_LINE),HL
    CALL m2_take
    JP C,m2_validate_done
    CP 9
    JP Z,m2_validate
    CP 10
    JP Z,m2_validate
    CP 13
    JP Z,m2_validate
    CP 32
    JP C,m2_error_lexical
    CP 127
    JP NC,m2_error_lexical
    JP m2_validate
m2_validate_done:
    LD HL,SOURCE_BASE
    LD (LEX_PTR),HL
    LD HL,1
    LD (LEX_LINE),HL
    LD HL,0x505A
    LD (IMAGE_MAGIC),HL
    LD HL,ABI_VERSION
    LD (IMAGE_VERSION),HL
    LD HL,0
    LD (IMAGE_ENTRY),HL
    LD (IMAGE_OP_COUNT),HL
    LD (IMAGE_SV_COUNT),HL
    ; Initial state frame: state + first/last/count/line, all words.
    LD HL,PARSER_BASE
    LD DE,PARSER_BASE+1
    LD BC,PARSER_FRAME-1
    LD (HL),0
    LDIR
    LD HL,PARSER_BASE+PARSER_FRAME
    LD (PARSER_SP),HL
    LD (PARSER_HIGH_WATER),HL
    CALL m2_parse
    ; The complete parse succeeded. Only now enter the M3 runops runtime.
    JP boot

; Byte reader. Carry means EOF; otherwise A=byte. Clobbers HL,DE,AF.
m2_peek:
    LD HL,(LEX_PTR)
    LD DE,(SRC_LIMIT)
    OR A
    SBC HL,DE
    JP NC,m2_eof
    ADD HL,DE
    LD A,(HL)
    OR A
    RET
m2_eof:
    SCF
    RET
m2_take:
    CALL m2_peek
    RET C
    PUSH AF
    LD HL,(LEX_PTR)
    INC HL
    LD (LEX_PTR),HL
    CP 10
    JP NZ,m2_take_done
    LD HL,(LEX_LINE)
    INC HL
    LD (LEX_LINE),HL
m2_take_done:
    POP AF
    OR A
    RET

; Lexer emits internal Bison terminal numbers, not external token numbers.
m2_lex:
    LD A,(QW_ACTIVE)
    OR A
    JP NZ,m14_qw_next
    LD A,(QUOTE_ACTIVE)
    OR A
    JP NZ,m10_quote_next
    CALL m2_peek
    JP C,m2_token_start
    CP 32
    JP Z,m2_skip
    CP 9
    JP Z,m2_skip
    CP 10
    JP Z,m2_skip
    CP 13
    JP Z,m2_skip
    CP 35
    JP NZ,m2_token_start
m2_comment:
    CALL m2_take
    JP C,m2_token_start
    CP 10
    JP NZ,m2_comment
    JP m2_lex
m2_skip:
    CALL m2_take
    JP m2_lex
m2_token_start:
    XOR A
    LD (NAME_SIGIL),A
    LD HL,(LEX_LINE)
    LD (TOKEN_LINE),HL
    LD (ERROR_LINE),HL
    LD HL,(LEX_PTR)
    LD DE,SOURCE_BASE
    OR A
    SBC HL,DE
    LD (TOKEN_OFFSET),HL
    LD HL,0
    LD (TOKEN_VALUE),HL
    CALL m2_peek
    JP C,m2_token_eof
    CP 39
    JP Z,m2_string
    CP 34
    JP Z,m2_string
    CP 59
    JP Z,m2_semicolon
    CP 44
    JP Z,m2_comma
    CP 40
    JP Z,m2_lparen
    CP 41
    JP Z,m2_rparen
    CP 37
    JP Z,m18_hash_token
    CP 64
    JP Z,m18_array_token
    CP 91
    JP Z,m14_lbracket
    CP 93
    JP Z,m14_rbracket
    CP 36
    JP Z,m18_scalar_token
    CP 48
    JP C,m3_lex_operator
    CP 58
    JP C,m3_integer_token
m3_lex_operator:
    CP 92
    JP Z,m18_refgen_token
    CP 46
    JP Z,m10_dot
    CP 43
    JP Z,m3_plus_token
    CP 45
    JP Z,m3_minus_token
    CP 42
    JP Z,m3_star_token
    CP 47
    JP Z,m3_slash_token
    CP 61
    JP Z,m4_equal_token
    CP 33
    JP Z,m4_not_token
    CP 60
    JP Z,m4_less_token
    CP 62
    JP Z,m4_greater_token
    CP 38
    JP Z,m13_and_token
    CP 124
    JP Z,m13_or_token
    CP 63
    JP Z,m13_question_token
    CP 58
    JP Z,m13_colon_token
    CALL m2_is_word
    JP C,m2_word
    CP 123
    JP Z,m18_lbrace
    CP 125
    JP Z,m4_rbrace
    JP m2_error_lexical
m2_semicolon:
    CALL m2_take
    LD A,TOK_SEMI
    JP m2_emit_token
m2_comma:
    CALL m2_take
    LD A,TOK_COMMA
    JP m2_emit_token
m2_lparen:
    CALL m2_take
    LD A,TOK_LPAREN
    JP m2_emit_token
m2_rparen:
    CALL m2_take
    LD A,TOK_RPAREN
    JP m2_emit_token
m2_token_eof:
    LD A,TOK_EOF
m2_emit_token:
    CP TOK_LENGTH
    JP Z,m19_length_keyword
    CP TOK_INDEX
    JP Z,m19_index_keyword
    CP TOK_SUBSTR
    JP Z,m19_substr_keyword
    CP TOK_JOIN
    JP Z,m19_join_keyword
    CP TOK_REF
    JP Z,m18_ref_keyword
    CP TOK_EXISTS
    JP Z,m17_exists_keyword
    CP TOK_DELETE
    JP Z,m17_delete_keyword
    CP TOK_QW
    JP Z,m14_qw_open
    CP TOK_SCALAR
    JP Z,m14_scalar_keyword
    CP TOK_PUSH
    JP Z,m14_push_keyword
    CP TOK_UNSHIFT
    JP Z,m14_unshift_keyword
    CP TOK_DEFINED
    JP Z,m13_defined_token
    CP TOK_WARN
    JP Z,m13_diag_token
    CP TOK_DIE
    JP Z,m13_diag_token
    CP TOK_SUB
    JP Z,m11_sub_token
    CP TOK_Q
    JP Z,m10_q_open
    CP TOK_QQ
    JP Z,m10_q_open
    CP TOK_PRINT
    JP Z,m10_print_token
m2_emit_raw:
    LD L,A
    LD H,0
    LD (TOKEN_KIND),HL
    OUT (PORT_TOKEN),A
    RET

; Carry iff A is ASCII [a-zA-Z0-9_]. A itself is preserved.
m2_is_word:
    CP 95
    JP Z,m2_word_yes
    CP 48
    JP C,m2_word_no
    CP 58
    RET C
    CP 65
    JP C,m2_word_no
    CP 91
    RET C
    CP 97
    JP C,m2_word_no
    CP 123
    RET C
m2_word_no:
    OR A
    RET
m2_word_yes:
    SCF
    RET
m2_word:
    LD HL,(LEX_PTR)
    LD (WORD_START),HL
m2_word_loop:
    CALL m2_take
    CALL m2_peek
    JP C,m2_word_end
    CALL m2_is_word
    JP C,m2_word_loop
INCLUDE "../m6-lexer.inc"
INCLUDE "string-lexer.inc"
m2_append_byte:
    PUSH AF
    LD HL,(CONST_PTR)
    LD DE,CONST_END
    OR A
    SBC HL,DE
    JP NC,m2_error_constants
    ADD HL,DE
    POP AF
    LD (HL),A
    INC HL
    LD (CONST_PTR),HL
    RET
m2_string_end:
    LD HL,(IMAGE_SV_COUNT)
    INC HL
    LD DE,SV_CAPACITY+1
    OR A
    SBC HL,DE
    JP NC,m2_error_sv_capacity
    ADD HL,DE
    LD (IMAGE_SV_COUNT),HL
    LD (TOKEN_VALUE),HL
    CALL resolve_sv
    LD (HL),SV_PV
    INC HL
    LD (HL),0
    INC HL
    LD DE,(STRING_START)
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    PUSH HL
    LD HL,(CONST_PTR)
    OR A
    SBC HL,DE
    EX DE,HL
    POP HL
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    LD (HL),0
    INC HL
    LD (HL),0
    LD A,TOK_STRING
    JP m2_emit_token

; Bison's compressed action/default/goto algorithm. No error recovery:
; abort compilation before entering runops on the first error.
m2_parse:
    LD HL,(PARSE_STATE)
    LD DE,YYFINAL
    OR A
    SBC HL,DE
    RET Z
    LD A,(HAVE_TOKEN)
    OR A
    JP NZ,m2_have_token
    CALL m2_lex
    LD A,1
    LD (HAVE_TOKEN),A
m2_have_token:
    LD HL,(PARSE_STATE)
    CALL m14_read_yypact
    LD DE,YYPACT_NINF
    OR A
    SBC HL,DE
    JP Z,m2_default_action
    ADD HL,DE
    LD DE,(TOKEN_KIND)
    ADD HL,DE
    CALL m2_checked_table
    JP NC,m2_default_action
    LD A,H
    OR L
    JP Z,m2_error_syntax
    LD DE,YYTABLE_NINF
    PUSH HL
    OR A
    SBC HL,DE
    POP HL
    JP Z,m2_error_syntax
    BIT 7,H
    JP Z,m2_shift
    EX DE,HL
    LD HL,0
    OR A
    SBC HL,DE
    JP m2_reduce
m2_default_action:
    LD HL,(PARSE_STATE)
    CALL m14_read_yydefact
    LD A,H
    OR L
    JP Z,m2_error_syntax
    JP m2_reduce
m2_shift:
    PUSH HL
    CALL m2_clear_sem
    LD HL,(TOKEN_VALUE)
    LD (SEM_FIRST),HL
    LD HL,(TOKEN_LINE)
    LD (SEM_LINE),HL
    POP HL
    CALL m2_push_frame
    XOR A
    LD (HAVE_TOKEN),A
    JP m2_parse
m2_reduce:
    LD (REDUCE_RULE),HL
    LD A,L
    OUT (PORT_REDUCE),A
    CALL m14_read_yyr2
    LD (RULE_LENGTH),HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    EX DE,HL
    LD HL,(PARSER_SP)
    OR A
    SBC HL,DE
    LD (RHS_PTR),HL
    CALL m2_clear_sem
    LD HL,(REDUCE_RULE)
    LD DE,yy_actions
    CALL m2_table_word
    CALL call_handler
    LD HL,(RHS_PTR)
    LD (PARSER_SP),HL
    LD DE,PARSER_FRAME
    OR A
    SBC HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (PARSE_STATE),DE
    LD HL,(REDUCE_RULE)
    CALL m14_read_yyr1
    LD DE,YYNTOKENS
    OR A
    SBC HL,DE
    LD (RULE_LHS),HL
    CALL m14_read_yypgoto
    LD DE,(PARSE_STATE)
    ADD HL,DE
    CALL m2_checked_table
    JP C,m2_goto_ready
    LD HL,(RULE_LHS)
    CALL m14_read_yydefgoto
m2_goto_ready:
    CALL m2_push_frame
    JP m2_parse

; HL=index, DE=table -> HL=signed16 entry. DE is clobbered.
m2_table_word:
    ADD HL,HL
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD H,(HL)
    LD L,E
    RET
; HL=candidate, DE=expected yycheck value -> carry set with table value.
m2_checked_table:
    LD (CHECK_EXPECTED),DE
    BIT 7,H
    JP NZ,m2_table_miss
    PUSH HL
    LD DE,YYLAST+1
    OR A
    SBC HL,DE
    POP HL
    RET NC
    PUSH HL
    CALL m14_read_yycheck
    LD DE,(CHECK_EXPECTED)
    OR A
    SBC HL,DE
    POP HL
    JP NZ,m2_table_miss
    CALL m14_read_yytable
    SCF
    RET
m2_table_miss:
    OR A
    RET
m2_clear_sem:
    LD HL,SEM_FIRST
    LD DE,SEM_FIRST+1
    LD BC,13
    LD (HL),0
    LDIR
    RET
m2_push_frame:
    LD (NEW_STATE),HL
    LD HL,(PARSER_SP)
    LD DE,PARSER_FRAME
    ADD HL,DE
    LD DE,PARSER_END+1
    OR A
    SBC HL,DE
    JP NC,m2_error_parser_capacity
    LD HL,(PARSER_SP)
    LD DE,(NEW_STATE)
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    EX DE,HL
    LD HL,SEM_FIRST
    LD BC,14
    LDIR
    EX DE,HL
    LD (PARSER_SP),HL
    PUSH HL
    LD DE,(PARSER_HIGH_WATER)
    OR A
    SBC HL,DE
    POP HL
    JP C,m2_frame_done
    LD (PARSER_HIGH_WATER),HL
m2_frame_done:
    LD HL,(NEW_STATE)
    LD (PARSE_STATE),HL
    RET

; Semantic actions operate on RHS frames; no host OP construction exists.
m2_action_none:
    RET
