; HL=unsigned table index, DE=byte offset within its first ROM page,
; BC=first physical page. Generated wrappers check each table's length.
; Entries are aligned signed16 LE. Restore window4 before returning HL=value.
; Tables may span pages; a byte index is never truncated to a CPU address.
table32_word:
    PUSH BC
    ADD HL,HL
    LD BC,0
    RL C
    ADD HL,DE
    JR NC,table32_offset_ready
    INC C
table32_offset_ready:
    LD A,H
    AND 15
    OR 64
    LD D,A
    LD E,L
    LD A,H
    RRCA
    RRCA
    RRCA
    RRCA
    AND 15
    LD L,A
    LD A,C
    RLCA
    RLCA
    RLCA
    RLCA
    OR L
    LD L,A
    LD H,0
    POP BC
    ADD HL,BC
    PUSH DE
    PUSH HL
    CALL table32_mapping
    EX (SP),HL
    CALL table32_map
    POP BC
    POP HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    PUSH DE
    LD H,B
    LD L,C
    CALL table32_map
    POP HL
    OR A
    RET
table32_mapping:
    IN A,(0x89)
    LD H,A
    IN A,(0x88)
    LD L,A
    RET
table32_map:
    LD A,L
    OUT (0x88),A
    LD A,H
    OUT (0x89),A
    RET
