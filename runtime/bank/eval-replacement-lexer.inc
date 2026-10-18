; Look ahead over the quoted replacement once, before interpolation. /e
; exposes that same byte range to the normal parser as a Perl block. A stack
; of source limits supports nested substitutions and is compiler-owned.
RC38_STACK EQU 0xC9E8
RC38_ACTIVE_CLOSE EQU 0xC9EC
RC38_BEGIN EQU 0xCA20
RC38_END EQU 0xCA2C
RC38_AFTER EQU 0xCA30
RC38_FLAGS EQU 0xCA3C
RC38_COUNT EQU 0xCA40
RC38_DEPTH EQU 0xCA44
RC38_OPEN EQU 0xCA48
RC38_CLOSE EQU 0xCA49
RC38_BYTE EQU 0xCA4A
RC38_INDEX EQU 0xCA4C

; Tail entry for either paired or repeated replacement delimiters.
regex38_separator:
    LD A,(RL36_KIND)
    CP TOK_SSTART
    LD A,TOK_RSEP
    JP NZ,lexer32_emit
    LD HL,CC32_POSITION
    LD DE,RC38_BEGIN
    LD BC,12
    LDIR
    LD HL,1
    LD (RC38_DEPTH),HL
    DEC HL
    LD (RC38_DEPTH+2),HL
    LD (RC38_COUNT),HL
    LD (RC38_COUNT+2),HL
    LD (RC38_FLAGS),HL
    LD (RC38_FLAGS+2),HL
    LD A,(RL36_OPEN)
    LD (RC38_OPEN),A
    LD A,(RL36_CLOSE)
    LD (RC38_CLOSE),A
regex38_scan:
    LD HL,CC32_POSITION
    LD DE,RC38_END
    LD BC,4
    LDIR
    CALL source32_take
    JP C,source32_lexical_error
    CP 92
    JR Z,regex38_escape
    LD (RC38_BYTE),A
    LD B,A
    LD A,(RC38_OPEN)
    OR A
    JR Z,regex38_close
    CP B
    JR NZ,regex38_close
    LD HL,RC38_DEPTH
    CALL source32_increment
    JP C,parser32_failed
    JR regex38_scan
regex38_close:
    LD A,(RC38_CLOSE)
    CP B
    JR NZ,regex38_scan
    LD HL,(RC38_DEPTH)
    LD DE,(RC38_DEPTH+2)
    CALL caller32_depth_decrement
    LD (RC38_DEPTH),HL
    LD (RC38_DEPTH+2),DE
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,regex38_scan
    JR regex38_flags
regex38_escape:
    CALL source32_take
    JP C,source32_lexical_error
    JR regex38_scan
regex38_flags:
    CALL source32_peek
    JR C,regex38_scanned
    CP 101
    JR Z,regex38_e
    LD B,1
    CP 105
    JR Z,regex38_modifier
    LD B,2
    CP 109
    JR Z,regex38_modifier
    LD B,4
    CP 115
    JR Z,regex38_modifier
    LD B,8
    CP 120
    JR Z,regex38_modifier
    LD B,16
    CP 103
    JR Z,regex38_modifier
    LD B,64
    CP 114
    JR Z,regex38_modifier
    CALL lexer32_is_word
    JP C,lexer32_unsupported
    JR regex38_scanned
regex38_e:
    LD HL,RC38_COUNT
    CALL source32_increment
    JP C,parser32_failed
    JR regex38_flag_take
regex38_modifier:
    LD A,B
    CP 8
    JR NZ,regex38_flag_store
    LD A,(RC38_FLAGS)
    AND 8
    JP NZ,lexer32_unsupported
regex38_flag_store:
    LD A,(RC38_FLAGS)
    OR B
    LD (RC38_FLAGS),A
regex38_flag_take:
    CALL source32_take
    JP C,parser32_failed
    JR regex38_flags
regex38_scanned:
    LD HL,CC32_POSITION
    LD DE,RC38_AFTER
    LD BC,12
    LDIR
    LD HL,RC38_BEGIN
    LD DE,CC32_POSITION
    LD BC,12
    LDIR
    XOR A
    LD (CC32_CACHE_VALID),A
    LD HL,(RC38_COUNT)
    LD DE,(RC38_COUNT+2)
    LD A,H
    OR L
    OR D
    OR E
    LD A,TOK_RSEP
    JP Z,lexer32_emit
    LD HL,(RC38_STACK)
    LD DE,(RC38_STACK+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,regex38_stack_ready
    LD BC,32
    CALL vec_new
    JP C,parser32_failed
    LD (RC38_STACK),HL
    LD (RC38_STACK+2),DE
regex38_stack_ready:
    LD A,(RC38_CLOSE)
    LD (VC_ITEM+28),A
    LD A,(RC38_ACTIVE_CLOSE)
    LD (VC_ITEM+29),A
    LD HL,RC38_END
    LD DE,VC_ITEM
    LD BC,16
    LDIR
    LD HL,RC38_FLAGS
    LD BC,4
    LDIR
    LD HL,CC32_LENGTH
    LD BC,4
    LDIR
    LD HL,RC38_COUNT
    LD BC,4
    LDIR
    LD HL,(RC38_STACK)
    LD DE,(RC38_STACK+2)
    CALL vec_append
    JP C,parser32_failed
    LD A,(RC38_CLOSE)
    LD (RC38_ACTIVE_CLOSE),A
    LD HL,RC38_END
    LD DE,CC32_LENGTH
    LD BC,4
    LDIR
    XOR A
    LD (RL36_ACTIVE),A
    LD (RL36_PENDING),A
    LD A,TOK_RCODE
    JP lexer32_emit

; At this artificial EOF, emit a closing token, never the program EOF.
regex38_eof:
    LD HL,(RC38_STACK)
    LD DE,(RC38_STACK+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,lexer38_plain_eof
    CALL vec_length
    JP C,parser32_failed
    LD A,H
    OR L
    OR D
    OR E
    JP Z,lexer38_plain_eof
    CALL caller32_depth_decrement
    LD (RC38_INDEX),HL
    LD (RC38_INDEX+2),DE
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(RC38_STACK)
    LD DE,(RC38_STACK+2)
    CALL vec_read
    JP C,parser32_failed
    LD A,(VC_ITEM+29)
    LD (RC38_ACTIVE_CLOSE),A
    LD HL,VC_ITEM+4
    LD DE,CC32_POSITION
    LD BC,12
    LDIR
    LD DE,CC32_TOKEN_VALUE
    LD BC,4
    LDIR
    LD DE,CC32_LENGTH
    LD BC,4
    LDIR
    ; Extra e count is carried on a grammar-owned readonly IV/PV-free
    ; metadata token: use a synthetic OP operand for the full u32 count.
    LD HL,VC_ITEM+24
    LD DE,CC32_SEM
    LD BC,4
    LDIR
    LD A,24
    CALL semantic32_setup
    LD HL,CC32_SEM
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    LD HL,CC32_TOKEN_VALUE
    LD DE,CC32_NODE+24
    LD BC,4
    LDIR
    CALL semantic32_make
    JP C,parser32_failed
    LD (CC32_TOKEN_VALUE),HL
    LD (CC32_TOKEN_VALUE+2),DE
    LD HL,RC38_INDEX
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(RC38_STACK)
    LD DE,(RC38_STACK+2)
    CALL vec_resize
    JP C,parser32_failed
    XOR A
    LD (CC32_CACHE_VALID),A
    LD A,TOK_RCEND
    JP lexer32_emit
regex38_destroy:
    LD HL,(RC38_STACK)
    LD DE,(RC38_STACK+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP vec_delete
