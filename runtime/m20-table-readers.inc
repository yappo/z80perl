INCLUDE "../build/m20/parser-readers.inc"
INCLUDE "shared/array-context.inc"
; Dictionary pages preserve exact Bison signed16 entries.
m18_table_block:
    LD A,L
    AND 3
    PUSH AF
    SRL H
    RR L
    SRL H
    RR L
    ADD HL,DE
    LD L,(HL)
    LD H,0
    ADD HL,HL
    ADD HL,HL
    ADD HL,BC
    POP AF
    LD E,A
    LD D,0
    ADD HL,DE
    LD L,(HL)
    LD H,0
    RET
m18_table_wordblocks:
    LD A,L
    AND 1
    PUSH AF
    SRL H
    RR L
    ADD HL,DE
    LD L,(HL)
    LD H,0
    ADD HL,HL
    POP AF
    LD E,A
    LD D,0
    ADD HL,DE
    LD D,B
    LD E,C
    JP m2_table_word
