; HL=unsigned table index, DE=byte offset within its first ROM page,
; BC=first physical page. Generated wrappers check each table's length.
; Entries are aligned signed16 LE. Restore window4 before returning HL=value.
; Tables may span pages; a byte index is never truncated to a CPU address.
CC32_TABLE_ACTIVE EQU 0xC0C4
CC32_TABLE_PAGE EQU 0xC0C6
; A parser API call owns window4 until it returns. There is no lexer,
; semantic callback or context switch inside this interval. Standalone table
; lookups retain their original save/map/restore contract.
table32_enter:
    CALL table32_mapping
    LD (CC32_TABLE_PAGE),HL
    LD A,1
    LD (CC32_TABLE_ACTIVE),A
    RET
table32_leave:
    EX AF,AF'
    EXX
    POP HL
    CALL table32_map
    XOR A
    LD (CC32_TABLE_ACTIVE),A
    EXX
    EX AF,AF'
    RET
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
table32_resolved:
    LD A,(CC32_TABLE_ACTIVE)
    OR A
    JR NZ,table32_owned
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
table32_owned:
    LD A,(CC32_TABLE_PAGE)
    CP L
    JR NZ,table32_owned_select
    LD A,(CC32_TABLE_PAGE+1)
    CP H
    JR Z,table32_owned_read
table32_owned_select:
    LD (CC32_TABLE_PAGE),HL
    CALL table32_map
table32_owned_read:
    EX DE,HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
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
