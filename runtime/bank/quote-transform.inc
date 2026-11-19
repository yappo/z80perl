; Quote modifiers become nested interpolation/QUOTEMETA OPs, not host work.
; Depth/pending are compiler bytes. Element-expression frames save them.
Q59_DEPTH EQU 0xC158
Q59_PENDING EQU 0xC15C
; At the second '$', distinguish scalar dereference from the PID variable.
quote59_indirect_dollar:
    CALL lexer59_dollar_operand
    JP C,quote59_expression
    LD A,(CC32_LEX_KIND)
    CP TOK_VAR
    JP NZ,lexer32_unsupported
    JP quote37_special
quote59_array_last:
    LD A,(CC32_LEX_KIND)
    CP TOK_VAR
    JP NZ,lexer32_unsupported
    CALL source32_take
    CALL source32_peek
    CP 36
    JR Z,quote59_last_indirect
    CP 123
    JR Z,quote59_last_indirect
    LD A,TOK_LASTVAR
    LD (CC32_LEX_KIND),A
    CALL source32_peek
    JP lexer32_named_variable
quote59_last_indirect:
    CALL quote42_save
    RET C
    LD A,TOK_LASTD
    JP lexer32_emit

quote59_pending:
    LD A,(Q59_PENDING)
    OR A
    RET Z
    CP 1
    JR NZ,quote59_end_pending
    XOR A
    LD (Q59_PENDING),A
    LD HL,Q59_DEPTH
    CALL source32_increment
    JP C,parser32_failed
    LD HL,172
    LD (CC32_TOKEN_VALUE),HL
    LD A,TOK_QSTART
    JP lexer32_emit
quote59_end_pending:
    XOR A
    LD (Q59_PENDING),A
quote59_close_pending:
    LD HL,(Q59_DEPTH)
    LD DE,(Q59_DEPTH+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL caller32_depth_decrement
    LD (Q59_DEPTH),HL
    LD (Q59_DEPTH+2),DE
    LD A,TOK_QEND
    JP lexer32_emit
quote59_escape_start:
    LD A,1
    JR quote59_escape_pending
quote59_escape_end:
    LD HL,(Q59_DEPTH)
    LD DE,(Q59_DEPTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,quote32_scan
    LD A,2
quote59_escape_pending:
    LD (Q59_PENDING),A
    CALL quote32_has_bytes
    JP NZ,quote32_string
    JP quote59_pending
quote59_regex_escape:
    CALL source32_peek
    CP 81
    JR Z,quote59_regex_start
    CP 69
    JP NZ,regex37_escape
    CALL source32_take
    JP quote59_escape_end
quote59_regex_start:
    CALL source32_take
    JP quote59_escape_start

; Only ->[ and ->{ continue an interpolated scalar. Other arrows are text.
quote59_arrow_reference:
    CALL lexer32_mark
    CALL source32_take
    CALL source32_take
    CALL source32_peek
    PUSH AF
    CALL lexer32_restore
    POP AF
    CP 91
    JP Z,quote49_reference
    CP 123
    JP Z,quote49_reference
    JP quote32_variable_done

; Match toke.c scan_const: a bare @ is text unless the next character can
; start array interpolation. In patterns @+ and @- remain literal text.
; Return carry for interpolation; preserve the complete source position.
quote59_array_interpolation:
    CALL lexer32_mark
    CALL source32_take
    CALL source32_peek
    JR C,quote59_array_literal
    CP 58
    JR Z,quote59_array_yes
    CP 39
    JR Z,quote59_array_yes
    CP 123
    JR Z,quote59_array_yes
    CP 36
    JR Z,quote59_array_yes
    CP 43
    JR Z,quote59_array_sign
    CP 45
    JR Z,quote59_array_sign
    CP 48
    JR C,quote59_array_identifier
    CP 58
    JR C,quote59_array_yes
quote59_array_identifier:
    CALL lexer32_identifier_start
    JR quote59_array_restore
quote59_array_sign:
    LD A,(RL36_ACTIVE)
    OR A
    JR NZ,quote59_array_literal
quote59_array_yes:
    SCF
    JR quote59_array_restore
quote59_array_literal:
    OR A
quote59_array_restore:
    PUSH AF
    CALL lexer32_restore
    POP AF
    RET

; Distinguish @{name}/${name} from @{EXPR}/${EXPR}, as scan_ident does.
; Preserve a private source position on the CPU stack: scan_word uses the
; shared lexer mark for package separators. A=0 name, 1 expression, 2 named scalar element.
quote59_braced_expression:
    LD HL,(CC32_POSITION)
    PUSH HL
    LD HL,(CC32_POSITION+2)
    PUSH HL
    LD HL,(CC32_LINE)
    PUSH HL
    LD HL,(CC32_LINE+2)
    PUSH HL
    LD HL,(CC32_COLUMN)
    PUSH HL
    LD HL,(CC32_COLUMN+2)
    PUSH HL
    CALL quote59_braced_check
    EX AF,AF'
    POP HL
    LD (CC32_COLUMN+2),HL
    POP HL
    LD (CC32_COLUMN),HL
    POP HL
    LD (CC32_LINE+2),HL
    POP HL
    LD (CC32_LINE),HL
    POP HL
    LD (CC32_POSITION+2),HL
    POP HL
    LD (CC32_POSITION),HL
    XOR A
    LD (CC32_CACHE_VALID),A
    EX AF,AF'
    RET NC
    ; source32_peek reports EOF as carry with A=0. Never publish status 0
    ; for an unfinished braced variable. Preserve real allocator/read errors.
    OR A
    JP Z,source32_lexical_error
    SCF
    RET
quote59_braced_check:
    CALL source32_take
    CALL lexer32_space
    RET C
    CP 94
    JR Z,quote59_braced_name
    CP 48
    JR C,quote59_braced_identifier
    CP 58
    JR C,quote59_braced_name
quote59_braced_identifier:
    CP 58
    JR Z,quote59_braced_word
    CALL lexer32_identifier_start
    JR C,quote59_braced_word
    ; Reference operators and expression delimiters are not special names.
    CP 36
    JR Z,quote59_braced_yes
    CP 92
    JR Z,quote59_braced_yes
    CP 91
    JR Z,quote59_braced_yes
    CP 123
    JR Z,quote59_braced_yes
    CP 40
    JR Z,quote59_braced_yes
    CP 34
    JR Z,quote59_braced_yes
    CP 39
    JR Z,quote59_braced_yes
    CALL source32_take
    JR quote59_braced_end
quote59_braced_word:
    CALL lexer32_scan_word
    RET C
    CALL lexer32_space
    RET C
    LD B,A
    LD A,(CC32_LEX_KIND)
    CP TOK_VAR
    LD A,B
    JR NZ,quote59_braced_delimiter
    CP 91
    JR Z,quote59_braced_index
    CP 123
    JR Z,quote59_braced_index
    JR quote59_braced_delimiter
quote59_braced_index:
    LD A,2
    OR A
    RET
quote59_braced_end:
    CALL lexer32_space
    RET C
quote59_braced_delimiter:
    CP 125
    JR Z,quote59_braced_name
quote59_braced_yes:
    LD A,1
    OR A
    RET
quote59_braced_name:
    XOR A
    RET
