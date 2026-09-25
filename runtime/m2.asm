; M2 owns its reset vector; the shared M1 execution core has no entry vector.
ORG 0
    JP m2_boot
INCLUDE "abi.inc"
INCLUDE "shared/m1-runtime.inc"
INCLUDE "m2-abi.inc"
ORG 0x0400
ENTRY m2_boot
m2_boot:
    DI
    LD SP,CPU_STACK_TOP
    LD HL,M2_STATE_BASE
    LD DE,M2_STATE_BASE+1
    LD BC,M2_STATE_END-M2_STATE_BASE-1
    LD (HL),0
    LDIR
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
    ; The complete parse succeeded. Only now enter the M1 runops runtime.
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
    CALL m2_is_word
    JP C,m2_word
    ; Variables, numerals and later operators are explicitly not M2 syntax.
    CP 36
    JP Z,m2_error_unsupported
    CP 43
    JP Z,m2_error_unsupported
    CP 45
    JP Z,m2_error_unsupported
    CP 42
    JP Z,m2_error_unsupported
    CP 47
    JP Z,m2_error_unsupported
    CP 61
    JP Z,m2_error_unsupported
    CP 123
    JP Z,m2_error_unsupported
    CP 125
    JP Z,m2_error_unsupported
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
m2_word_end:
    LD HL,(LEX_PTR)
    LD DE,(WORD_START)
    OR A
    SBC HL,DE
    LD DE,5
    OR A
    SBC HL,DE
    JP NZ,m2_error_unsupported
    LD HL,(WORD_START)
    LD DE,m2_keyword_print
    LD B,5
m2_word_compare:
    LD A,(DE)
    CP (HL)
    JP NZ,m2_error_unsupported
    INC HL
    INC DE
    DJNZ m2_word_compare
    LD A,TOK_PRINT
    JP m2_emit_token
m2_keyword_print:
    DB "print"

m2_string:
    LD (QUOTE_CHAR),A
    CALL m2_take
    LD HL,(CONST_PTR)
    LD (STRING_START),HL
m2_string_loop:
    CALL m2_take
    JP C,m2_error_lexical
    LD B,A
    LD A,(QUOTE_CHAR)
    CP B
    JP Z,m2_string_end
    LD A,B
    CP 92
    JP Z,m2_escape
    LD A,(QUOTE_CHAR)
    CP 34
    LD A,B
    JP NZ,m2_string_append
    CP 36
    JP Z,m2_error_unsupported
    CP 64
    JP Z,m2_error_unsupported
m2_string_append:
    CALL m2_append_byte
    JP m2_string_loop
m2_escape:
    CALL m2_take
    JP C,m2_error_lexical
    LD B,A
    LD A,(QUOTE_CHAR)
    CP 39
    LD A,B
    JP NZ,m2_double_escape
    CP 39
    JP Z,m2_string_append
    CP 92
    JP Z,m2_string_append
    PUSH AF
    LD A,92
    CALL m2_append_byte
    POP AF
    JP m2_string_append
m2_double_escape:
    CP 110
    JP Z,m2_escape_lf
    CP 114
    JP Z,m2_escape_cr
    CP 116
    JP Z,m2_escape_tab
    CP 92
    JP Z,m2_string_append
    CP 34
    JP Z,m2_string_append
    CP 36
    JP Z,m2_string_append
    CP 64
    JP Z,m2_string_append
    JP m2_error_lexical
m2_escape_lf:
    LD A,10
    JP m2_string_append
m2_escape_cr:
    LD A,13
    JP m2_string_append
m2_escape_tab:
    LD A,9
    JP m2_string_append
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
    LD DE,yypact
    CALL m2_table_word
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
    LD DE,yydefact
    CALL m2_table_word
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
    LD DE,yyr2
    CALL m2_table_word
    LD (RULE_LENGTH),HL
    ADD HL,HL
    LD D,H
    LD E,L
    ADD HL,HL
    ADD HL,HL
    ADD HL,DE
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
    LD DE,yyr1
    CALL m2_table_word
    LD DE,YYNTOKENS
    OR A
    SBC HL,DE
    LD (RULE_LHS),HL
    LD DE,yypgoto
    CALL m2_table_word
    LD DE,(PARSE_STATE)
    ADD HL,DE
    CALL m2_checked_table
    JP C,m2_goto_ready
    LD HL,(RULE_LHS)
    LD DE,yydefgoto
    CALL m2_table_word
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
    LD DE,yycheck
    CALL m2_table_word
    LD DE,(CHECK_EXPECTED)
    OR A
    SBC HL,DE
    POP HL
    JP NZ,m2_table_miss
    LD DE,yytable
    CALL m2_table_word
    SCF
    RET
m2_table_miss:
    OR A
    RET
m2_clear_sem:
    LD HL,SEM_FIRST
    LD DE,SEM_FIRST+1
    LD BC,7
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
    LD BC,8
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
m2_action_string:
    LD IX,(RHS_PTR)
    LD L,(IX+2)
    LD H,(IX+3)
    LD (TEMP_SV),HL
    LD L,(IX+8)
    LD H,(IX+9)
    LD (SEM_LINE),HL
    CALL m2_new_op
    LD (SEM_FIRST),HL
    LD (SEM_LAST),HL
    LD HL,1
    LD (SEM_COUNT),HL
    LD (IX+0),OP_CONST
    LD DE,pp_const
    LD (IX+2),E
    LD (IX+3),D
    LD DE,(TEMP_SV)
    LD (IX+10),E
    LD (IX+11),D
    JP m2_set_op_line
m2_action_group:
    LD HL,(RHS_PTR)
    LD DE,PARSER_FRAME+2
    ADD HL,DE
    JP m2_copy_sem
m2_copy_sem:
    LD DE,SEM_FIRST
    LD BC,8
    LDIR
    RET
m2_action_arguments:
    LD HL,(RHS_PTR)
    INC HL
    INC HL
    CALL m2_copy_sem
    LD IX,(RHS_PTR)
    LD L,(IX+22)
    LD H,(IX+23)
    LD (TEMP_NODE),HL
    EX DE,HL
    LD HL,(SEM_LAST)
    CALL m2_link_next
    LD HL,(SEM_LAST)
    LD DE,(TEMP_NODE)
    CALL m2_link_sibling
    LD IX,(RHS_PTR)
    LD L,(IX+24)
    LD H,(IX+25)
    LD (SEM_LAST),HL
    LD HL,(SEM_COUNT)
    INC HL
    LD (SEM_COUNT),HL
    RET
m2_action_print:
    LD HL,(RHS_PTR)
    LD DE,PARSER_FRAME+2
    ADD HL,DE
    CALL m2_copy_sem
    LD IX,(RHS_PTR)
    LD L,(IX+8)
    LD H,(IX+9)
    LD (SEM_LINE),HL
    CALL m2_new_op
    LD (NEW_PRINT_ID),HL
    LD (IX+0),OP_PRINT
    LD DE,pp_print
    LD (IX+2),E
    LD (IX+3),D
    LD DE,(SEM_FIRST)
    LD (IX+6),E
    LD (IX+7),D
    LD DE,(SEM_COUNT)
    LD (IX+10),E
    LD (IX+11),D
    CALL m2_set_op_line
    LD HL,(SEM_LAST)
    LD DE,(NEW_PRINT_ID)
    CALL m2_link_next
    LD HL,(LAST_PRINT)
    LD A,H
    OR L
    JP Z,m2_first_print
    LD DE,(SEM_FIRST)
    CALL m2_link_next
    LD HL,(LAST_PRINT)
    LD DE,(NEW_PRINT_ID)
    CALL m2_link_sibling
    JP m2_finish_print
m2_first_print:
    LD HL,(SEM_FIRST)
    LD (IMAGE_ENTRY),HL
    LD HL,(NEW_PRINT_ID)
    LD (ROOT_PRINT),HL
m2_finish_print:
    LD HL,(NEW_PRINT_ID)
    LD (LAST_PRINT),HL
    RET
m2_set_op_line:
    LD DE,(SEM_LINE)
    LD (IX+12),E
    LD (IX+13),D
    RET
m2_new_op:
    LD HL,(IMAGE_OP_COUNT)
    INC HL
    LD DE,OP_CAPACITY+1
    OR A
    SBC HL,DE
    JP NC,m2_error_op_capacity
    ADD HL,DE
    LD (IMAGE_OP_COUNT),HL
    PUSH HL
    CALL resolve_op
    PUSH HL
    POP IX
    LD B,OP_SIZE
    XOR A
m2_zero_op:
    LD (HL),A
    INC HL
    DJNZ m2_zero_op
    POP HL
    RET
m2_link_next:
    LD BC,4
    JP m2_link
m2_link_sibling:
    LD BC,8
m2_link:
    PUSH DE
    PUSH BC
    CALL resolve_op
    POP BC
    ADD HL,BC
    POP DE
    LD (HL),E
    INC HL
    LD (HL),D
    RET

m2_error_source:
    LD A,E_SOURCE
    LD HL,m2_msg_source
    JP m2_fail
m2_error_lexical:
    LD A,E_LEXICAL
    LD HL,m2_msg_lexical
    JP m2_fail
m2_error_syntax:
    LD A,E_SYNTAX
    LD HL,m2_msg_syntax
    JP m2_fail
m2_error_unsupported:
    LD A,E_UNSUPPORTED
    LD HL,m2_msg_unsupported
    JP m2_fail
m2_error_constants:
    LD A,E_CONSTANTS
    LD HL,m2_msg_constants
    JP m2_fail
m2_error_sv_capacity:
    LD A,E_SV_CAPACITY
    LD HL,m2_msg_sv
    JP m2_fail
m2_error_op_capacity:
    LD A,E_OP_CAPACITY
    LD HL,m2_msg_op
    JP m2_fail
m2_error_parser_capacity:
    LD A,E_PARSER_CAPACITY
    LD HL,m2_msg_parser
m2_fail:
    LD (ERROR_CODE),A
    LD SP,CPU_STACK_TOP
    CALL m2_write_message
    LD HL,m2_msg_location
    CALL m2_write_message
    LD HL,(ERROR_LINE)
    XOR A
    LD (DECIMAL_STARTED),A
    LD DE,10000
    CALL m2_decimal_digit
    LD DE,1000
    CALL m2_decimal_digit
    LD DE,100
    CALL m2_decimal_digit
    LD DE,10
    CALL m2_decimal_digit
    LD A,1
    LD (DECIMAL_STARTED),A
    LD DE,1
    CALL m2_decimal_digit
    LD HL,m2_msg_end
    CALL m2_write_message
    LD A,(ERROR_CODE)
    JP machine_exit
m2_write_message:
    LD A,(HL)
    OR A
    RET Z
    OUT (PORT_STDERR),A
    INC HL
    JP m2_write_message
m2_decimal_digit:
    LD C,48
m2_decimal_loop:
    OR A
    SBC HL,DE
    JP C,m2_decimal_ready
    INC C
    JP m2_decimal_loop
m2_decimal_ready:
    ADD HL,DE
    LD A,C
    CP 48
    JP NZ,m2_decimal_emit
    LD A,(DECIMAL_STARTED)
    OR A
    RET Z
m2_decimal_emit:
    LD A,1
    LD (DECIMAL_STARTED),A
    LD A,C
    OUT (PORT_STDERR),A
    RET
m2_msg_source: DB "Z80 source capacity error",0
m2_msg_lexical: DB "Z80 lexical error",0
m2_msg_syntax: DB "Z80 syntax error",0
m2_msg_unsupported: DB "Z80 unsupported syntax",0
m2_msg_constants: DB "Z80 constant capacity error",0
m2_msg_sv: DB "Z80 SV capacity error",0
m2_msg_op: DB "Z80 OP capacity error",0
m2_msg_parser: DB "Z80 parser stack capacity error",0
m2_msg_location: DB " at case.pl line ",0
m2_msg_end: DB ".",10,0
m2_code_end:

ORG 0x5000
INCLUDE "../build/m2/parser-tables.inc"
ORG 0x00C0
    DW 0x505A,ABI_VERSION,0,0,0,0
