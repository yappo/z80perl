; Lossless optional encodings selected from the full Bison values. The grammar
; may exceed byte-sized states/rules; these readers do not cap either count.
; HL=index, DE=page index, BC=page bytes; packed high byte uses 0/1/3=>0/1/FF.
m20_table_high2:
    LD A,L
    AND 3
    PUSH AF
    SRL H
    RR L
    SRL H
    RR L
    CALL m18_table_block
    POP BC
    LD A,B
    OR A
    JR Z,m20_high_mask
m20_high_shift:
    SRL L
    SRL L
    DJNZ m20_high_shift
m20_high_mask:
    LD A,L
    AND 3
    CP 3
    JR NZ,m20_high_ready
    LD A,255
m20_high_ready:
    LD L,A
    RET
; HL=index, DE=packed unsigned nibble array.
m20_table_nibble:
    LD A,L
    AND 1
    SRL H
    RR L
    ADD HL,DE
    LD L,(HL)
    LD H,0
    OR A
    JR Z,m20_nibble_ready
    SRL L
    SRL L
    SRL L
    SRL L
m20_nibble_ready:
    LD A,L
    AND 15
    LD L,A
    RET
