; Incremental Bison engine. The Z80 lexer supplies a token when status=1;
; Z80 semantic actions handle status=2 and call parser32_reduce_done.
; Status3 is accepted. No lexer/action executes on the host in production.
; The stored unit/context owns all semantic IDs and survives either pause.
CC32_CHECK EQU 0xC0C0
CC32_LHS EQU 0xC0C2
MM_E_SYNTAX EQU 29
MM_E_PARSE_STATE EQU 30

parser32_next:
    CALL table32_enter
    PUSH HL
    CALL parser32_next_inner
    CALL C,parser32_failed
    JP table32_leave
parser32_next_inner:
    LD A,(CC32_ERRNO)
    OR A
    JR Z,parser32_check_status
    SCF
    RET
parser32_check_status:
    LD A,(CC32_STATUS)
    OR A
    JR Z,parser32_advance
    CP 4
    JP NC,parser32_state_error
    OR A
    RET
parser32_advance:
    LD HL,(CC32_STATE)
    LD DE,YYFINAL
    OR A
    SBC HL,DE
    JR NZ,parser32_need_token
    LD A,3
    JP parser32_status
parser32_need_token:
    ; Bison performs a default reduction before asking yylex for lookahead.
    ; Semantic actions can establish a name/prototype before the next word.
    LD HL,(CC32_STATE)
    CALL table32_yypact
    RET C
    LD DE,YYPACT_NINF
    OR A
    SBC HL,DE
    JR Z,parser32_default
    ADD HL,DE
    LD A,(CC32_HAVE_TOKEN)
    OR A
    JR NZ,parser32_action
    LD A,1
    JP parser32_status
parser32_action:
    ; yypact was already read before testing the lookahead flag.
    LD DE,(CC32_TOKEN)
    ADD HL,DE
    CALL parser32_checked_table
    RET C
    OR A
    JR Z,parser32_default
    LD A,H
    OR L
    JP Z,parser32_syntax_error
    LD DE,YYTABLE_NINF
    PUSH HL
    OR A
    SBC HL,DE
    POP HL
    JP Z,parser32_syntax_error
    BIT 7,H
    JR Z,parser32_shift
    EX DE,HL
    LD HL,0
    OR A
    SBC HL,DE
    JR parser32_reduce
parser32_default:
    LD HL,(CC32_STATE)
    CALL table32_yydefact
    RET C
    LD A,H
    OR L
    JP Z,parser32_syntax_error
    JR parser32_reduce
parser32_shift:
    PUSH HL
    CALL compile32_clear_sem
    LD HL,CC32_TOKEN_VALUE
    LD DE,CC32_SEM
    LD BC,4
    LDIR
    LD A,(CC32_TOKEN)
    CP TOK_INT
    JR NZ,parser32_shift_location
    LD A,1
    LD (CC32_SEM+24),A
parser32_shift_location:
    LD HL,CC32_TOKEN_LOCATION
    LD DE,CC32_SEM+16
    LD BC,4
    LDIR
    POP HL
    CALL compile32_push
    RET C
    XOR A
    LD (CC32_HAVE_TOKEN),A
    JR parser32_advance
parser32_reduce:
    LD (CC32_RULE),HL
    LD A,L
    OUT (0xF7),A
    CALL table32_yyr2
    RET C
    CALL compile32_reduce_begin
    RET C
    CALL compile32_clear_sem
    LD A,2
parser32_status:
    LD (CC32_STATUS),A
    OR A
    RET

; HL=candidate index, DE=expected yycheck. A=1/NC match with HL=table
; entry; A=0/NC miss; A=error/C invalid storage. Bison misses are not faults.
parser32_checked_table:
    LD (CC32_CHECK),DE
    BIT 7,H
    JR NZ,parser32_table_miss
    PUSH HL
    LD DE,YYLAST+1
    OR A
    SBC HL,DE
    POP HL
    JR NC,parser32_table_miss
    PUSH HL
    CALL table32_yycheck
    JR C,parser32_check_error
    LD DE,(CC32_CHECK)
    OR A
    SBC HL,DE
    POP HL
    JR NZ,parser32_table_miss
    CALL table32_yytable
    RET C
    LD A,1
    OR A
    RET
parser32_check_error:
    POP HL
    RET
parser32_table_miss:
    XOR A
    RET

; The lexer writes token kind/value/location, then submits exactly once.
parser32_feed:
    LD A,(CC32_ERRNO)
    OR A
    JR NZ,parser32_sticky_error
    LD A,(CC32_STATUS)
    CP 1
    JP NZ,parser32_feed_state_error
    LD HL,(CC32_TOKEN)
    LD DE,YYNTOKENS
    OR A
    SBC HL,DE
    JR NC,parser32_feed_state_error
    LD A,1
    LD (CC32_HAVE_TOKEN),A
    XOR A
    LD (CC32_STATUS),A
    RET
parser32_feed_state_error:
    CALL parser32_state_error
    JP parser32_failed
parser32_sticky_error:
    SCF
    RET

parser32_reduce_done:
    CALL table32_enter
    PUSH HL
    CALL parser32_reduce_done_inner
    CALL C,parser32_failed
    JP table32_leave
parser32_reduce_done_inner:
    LD A,(CC32_ERRNO)
    OR A
    JR NZ,parser32_sticky_error
    LD A,(CC32_STATUS)
    CP 2
    JP NZ,parser32_state_error
    CALL compile32_reduce_end
    RET C
    LD HL,(CC32_RULE)
    CALL table32_yyr1
    RET C
    LD DE,YYNTOKENS
    OR A
    SBC HL,DE
    LD (CC32_LHS),HL
    CALL table32_yypgoto
    RET C
    LD DE,(CC32_STATE)
    ADD HL,DE
    CALL parser32_checked_table
    RET C
    OR A
    JR NZ,parser32_goto_ready
    LD HL,(CC32_LHS)
    CALL table32_yydefgoto
    RET C
parser32_goto_ready:
    CALL compile32_push
    RET C
    XOR A
    LD (CC32_STATUS),A
    RET
parser32_syntax_error:
    LD A,MM_E_SYNTAX
    SCF
    RET
parser32_state_error:
    LD A,MM_E_PARSE_STATE
    SCF
    RET
parser32_failed:
    LD (CC32_ERRNO),A
    PUSH AF
    LD A,4
    LD (CC32_STATUS),A
    POP AF
    SCF
    RET
