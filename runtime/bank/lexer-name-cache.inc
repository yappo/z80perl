; Four borrowed name PVs in the compiler page. Only variable-name tokens
; use this table, never Perl string constants or bareword values. Each name
; remains owned by the retained unit's literal pool until final collection.
; Slot32: byte length0, name bytes1..27, borrowed SV ID28..31.
; Collisions/longer names take the ordinary path; there is no language limit.
CC32_NAME_CACHE EQU 0xCD80
lexer32_name_token:
    LD (CC32_LEX_KIND),A
    CALL lexer32_name_value
    JP C,parser32_failed
    LD A,(CC32_LEX_KIND)
    JP lexer32_emit
lexer32_name_value:
    LD A,(CC32_GC_DONE)
    OR A
    JP NZ,lexer32_text_value
    LD A,(CC32_LEX_SPILLED)
    OR A
    JP NZ,lexer32_text_value
    LD HL,(CC32_LEX_LENGTH)
    LD A,H
    OR A
    JP NZ,lexer32_text_value
    LD A,L
    OR A
    JP Z,lexer32_text_value
    CP 28
    JP NC,lexer32_text_value
    LD B,A
    DEC HL
    LD DE,CC32_LEX_INLINE
    ADD HL,DE
    LD A,(HL)
    RLCA
    LD HL,CC32_LEX_INLINE
    XOR (HL)
    XOR B
    AND 3
    ; Four 32-byte slots at CD80, CDA0, CDC0, CDE0.
    RRCA
    RRCA
    RRCA
    ADD A,128
    LD L,A
    LD H,0xCD
    PUSH HL
    LD A,(HL)
    CP B
    JR NZ,lexer32_name_miss
    INC HL
    LD DE,CC32_LEX_INLINE
lexer32_name_compare:
    LD A,(DE)
    CP (HL)
    JR NZ,lexer32_name_miss
    INC HL
    INC DE
    DJNZ lexer32_name_compare
    POP HL
    LD DE,28
    ADD HL,DE
    LD DE,CC32_TOKEN_VALUE
    LD BC,4
    LDIR
    XOR A
    RET
lexer32_name_miss:
    CALL lexer32_text_value
    POP HL
    RET C
    LD A,(CC32_LEX_LENGTH)
    LD (HL),A
    PUSH HL
    INC HL
    EX DE,HL
    LD HL,CC32_LEX_INLINE
    LD C,A
    LD B,0
    LDIR
    POP HL
    LD DE,28
    ADD HL,DE
    EX DE,HL
    LD HL,CC32_TOKEN_VALUE
    LD BC,4
    LDIR
    XOR A
    RET
