; Quoted array/hash elements temporarily use the ordinary expression lexer.
; Frames contain bytes only, with no borrowed pointers into mapped pages.
; 0..13 quote state, 14..29 regex state, 30 replacement delimiter,
; 32..35 parent's delimiter depth. The vector owns its backing buffer.
QI42_STACK EQU 0xC9F0
QI42_COUNT EQU 0xC9F4
QI42_DEPTH EQU 0xC9F8
QI42_INDEX EQU 0xC9FC
quote49_reference:
    LD A,TOK_VAR
    JR quote42_begin
quote42_array:
    LD A,TOK_ELEMVAR
    JR quote42_begin
quote42_hash:
    LD A,TOK_HELEMVAR
quote42_begin:
    LD B,A
    ; Pattern brackets require Perl's intuit_more decision, including
    ; visible scalar/array names. Keep the existing explicit rejection until
    ; that classifier exists; replacement strings are ordinary interpolation.
    LD A,(RL36_ACTIVE)
    OR A
    JR Z,quote42_expression
    LD A,(RL37_STAGE)
    CP 2
    JP NZ,lexer32_unsupported
quote42_expression:
    LD A,(CC32_LEX_KIND)
    CP TOK_VAR
    JP NZ,lexer32_unsupported
    LD A,B
    LD (CC32_LEX_KIND),A
    LD HL,(QI42_STACK)
    LD DE,(QI42_STACK+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,quote42_push
    LD BC,64
    CALL vec_new
    JP C,parser32_failed
    LD (QI42_STACK),HL
    LD (QI42_STACK+2),DE
quote42_push:
    LD HL,VC_ITEM
    LD (HL),0
    LD DE,VC_ITEM+1
    LD BC,63
    LDIR
    LD HL,CC32_LEX_QUOTE
    LD DE,VC_ITEM
    LD BC,14
    LDIR
    LD HL,RL36_ACTIVE
    LD BC,16
    LDIR
    LD A,(RC38_ACTIVE_CLOSE)
    LD (VC_ITEM+30),A
    LD HL,QI42_DEPTH
    LD DE,VC_ITEM+32
    LD BC,4
    LDIR
    LD HL,(QI42_STACK)
    LD DE,(QI42_STACK+2)
    CALL vec_append
    JP C,parser32_failed
    LD HL,QI42_COUNT
    CALL source32_increment
    JP C,parser32_failed
    LD HL,0
    LD (QI42_DEPTH),HL
    LD (QI42_DEPTH+2),HL
    XOR A
    LD (CC32_LEX_QUOTE),A
    LD (CC32_LEX_QW),A
    LD (RL36_ACTIVE),A
    LD A,(CC32_LEX_KIND)
    JP lexer32_name_token

; Run after each emitted token, before the parser requests lookahead. Restoring
; in a grammar reduction would be too late when the parser reads ahead.
quote42_token:
    LD HL,(QI42_COUNT)
    LD DE,(QI42_COUNT+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD A,(CC32_TOKEN)
    CP TOK_LBRACKET
    JR Z,quote42_open
    CP TOK_LPAREN
    JR Z,quote42_open
    CP TOK_HOPEN
    JR Z,quote42_open
    CP TOK_LBRACE
    JR Z,quote42_open
    CP TOK_ANONHASH
    JR Z,quote42_open
    CP TOK_RBRACKET
    JR Z,quote42_close
    CP TOK_RPAREN
    JR Z,quote42_close
    CP TOK_RBRACE
    JR Z,quote42_close
    XOR A
    RET
quote42_open:
    LD HL,QI42_DEPTH
    CALL source32_increment
    JP C,parser32_failed
    XOR A
    RET
quote42_close:
    LD HL,(QI42_DEPTH)
    LD DE,(QI42_DEPTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,lexer32_syntax
    CALL caller32_depth_decrement
    LD (QI42_DEPTH),HL
    LD (QI42_DEPTH+2),DE
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    ; Consecutive subscripts belong to the same interpolation. Restore the
    ; quote lexer only when the entire element expression has ended.
    CALL source32_peek
    JP C,source32_lexical_error
    CP 91
    RET Z
    CP 123
    RET Z
    CP 45
    JR NZ,quote42_restore
    CALL lexer32_ahead
    CP 62
    RET Z
quote42_restore:
    LD HL,(QI42_COUNT)
    LD DE,(QI42_COUNT+2)
    CALL caller32_depth_decrement
    LD (QI42_INDEX),HL
    LD (QI42_INDEX+2),DE
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(QI42_STACK)
    LD DE,(QI42_STACK+2)
    CALL vec_read
    JP C,parser32_failed
    LD HL,VC_ITEM
    LD DE,CC32_LEX_QUOTE
    LD BC,14
    LDIR
    LD DE,RL36_ACTIVE
    LD BC,16
    LDIR
    LD A,(VC_ITEM+30)
    LD (RC38_ACTIVE_CLOSE),A
    LD HL,VC_ITEM+32
    LD DE,QI42_DEPTH
    LD BC,4
    LDIR
    LD HL,QI42_INDEX
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,QI42_INDEX
    LD DE,QI42_COUNT
    LD BC,4
    LDIR
    LD HL,(QI42_STACK)
    LD DE,(QI42_STACK+2)
    CALL vec_resize
    JP C,parser32_failed
    XOR A
    RET
quote42_destroy:
    LD HL,(QI42_STACK)
    LD DE,(QI42_STACK+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP vec_delete
