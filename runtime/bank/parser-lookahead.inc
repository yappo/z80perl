; Test whether a statement-only PACKAGE token can shift from the current
; parser configuration. Read original states; hold simulated reductions in
; a temporary u16 vector. Never run semantic actions or change parser frames.
; A=1/NC statement position, A=0/NC otherwise, A=error/C on allocation error.
LA32_VECTOR EQU 0xC8E6
LA32_BASE EQU 0xC8EA
LA32_COUNT EQU 0xC8EE
LA32_STATE EQU 0xC8F2
LA32_RULE EQU 0xC8F4
LA32_LHS EQU 0xC8F6
LA32_TOKEN EQU 0xEF40
parser32_statement_position:
    LD HL,TOK_PACKAGE
    JR parser32_token_position
parser32_term_position:
    LD HL,TOK_INT
parser32_token_position:
    LD (LA32_TOKEN),HL
    CALL parser_stack32_length
    RET C
    LD (LA32_BASE),HL
    LD (LA32_BASE+2),DE
    LD HL,0
    LD (LA32_COUNT),HL
    LD (LA32_COUNT+2),HL
    LD BC,2
    CALL vec_new
    RET C
    LD (LA32_VECTOR),HL
    LD (LA32_VECTOR+2),DE
    CALL lookahead32_loop
    PUSH AF
    LD HL,(LA32_VECTOR)
    LD DE,(LA32_VECTOR+2)
    CALL vec_delete
    POP BC
    RET C
    PUSH BC
    POP AF
    RET
lookahead32_loop:
    CALL lookahead32_top
    RET C
    LD (LA32_STATE),HL
    CALL table32_yypact
    RET C
    LD DE,YYPACT_NINF
    OR A
    SBC HL,DE
    JR Z,lookahead32_default
    ADD HL,DE
    LD DE,(LA32_TOKEN)
    ADD HL,DE
    CALL parser32_checked_table
    RET C
    OR A
    JR Z,lookahead32_default
    LD A,H
    OR L
    JR Z,lookahead32_no
    LD DE,YYTABLE_NINF
    PUSH HL
    OR A
    SBC HL,DE
    POP HL
    JR Z,lookahead32_no
    BIT 7,H
    JR Z,lookahead32_yes
    EX DE,HL
    LD HL,0
    OR A
    SBC HL,DE
    JR lookahead32_reduce
lookahead32_default:
    LD HL,(LA32_STATE)
    CALL table32_yydefact
    RET C
    LD A,H
    OR L
    JR Z,lookahead32_no
lookahead32_reduce:
    LD (LA32_RULE),HL
    CALL table32_yyr2
    RET C
    CALL lookahead32_pop
    RET C
    CALL lookahead32_top
    RET C
    LD (LA32_STATE),HL
    LD HL,(LA32_RULE)
    CALL table32_yyr1
    RET C
    LD DE,YYNTOKENS
    OR A
    SBC HL,DE
    LD (LA32_LHS),HL
    CALL table32_yypgoto
    RET C
    LD DE,(LA32_STATE)
    ADD HL,DE
    CALL parser32_checked_table
    RET C
    OR A
    JR NZ,lookahead32_goto
    LD HL,(LA32_LHS)
    CALL table32_yydefgoto
    RET C
lookahead32_goto:
    LD (VC_ITEM),HL
    LD HL,(LA32_VECTOR)
    LD DE,(LA32_VECTOR+2)
    CALL vec_append
    RET C
    LD HL,(LA32_COUNT)
    INC HL
    LD (LA32_COUNT),HL
    LD A,H
    OR L
    JR NZ,lookahead32_continue
    LD HL,(LA32_COUNT+2)
    INC HL
    LD (LA32_COUNT+2),HL
lookahead32_continue:
    JP lookahead32_loop
lookahead32_no:
    XOR A
    RET
lookahead32_yes:
    LD A,1
    OR A
    RET
; Read the simulated top: new states first, then the untouched real stack.
lookahead32_top:
    LD HL,(LA32_COUNT)
    LD DE,(LA32_COUNT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,lookahead32_original
    CALL lookahead32_index
    LD HL,(LA32_VECTOR)
    LD DE,(LA32_VECTOR+2)
    CALL vec_get
    JR lookahead32_top_read
lookahead32_original:
    LD HL,(LA32_BASE)
    LD DE,(LA32_BASE+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,compile32_stack_error
    CALL lookahead32_index
    LD HL,(CC32_PARSER)
    LD DE,(CC32_PARSER+2)
    CALL parser_stack32_view
lookahead32_top_read:
    RET C
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    OR A
    RET
lookahead32_index:
    LD A,H
    OR L
    DEC HL
    JR NZ,lookahead32_index_ready
    DEC DE
lookahead32_index_ready:
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    RET
; HL=rule length. Pop simulated entries before original entries. The
; grammar limits rule lengths, not the depth of the original parser stack.
lookahead32_pop:
    LD A,H
    OR L
    JR Z,lookahead32_resize
    PUSH HL
    LD HL,(LA32_COUNT)
    LD DE,(LA32_COUNT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,lookahead32_pop_original
    LD A,H
    OR L
    DEC HL
    JR NZ,lookahead32_pop_store
    DEC DE
lookahead32_pop_store:
    LD (LA32_COUNT),HL
    LD (LA32_COUNT+2),DE
    JR lookahead32_pop_next
lookahead32_pop_original:
    LD HL,(LA32_BASE)
    LD DE,(LA32_BASE+2)
    LD A,H
    OR L
    DEC HL
    JR NZ,lookahead32_pop_base
    DEC DE
lookahead32_pop_base:
    LD (LA32_BASE),HL
    LD (LA32_BASE+2),DE
lookahead32_pop_next:
    POP HL
    DEC HL
    JR lookahead32_pop
lookahead32_resize:
    LD HL,LA32_COUNT
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(LA32_VECTOR)
    LD DE,(LA32_VECTOR+2)
    JP vec_resize
