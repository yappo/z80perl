; Both contexts share RANGE -> left -> FLIP -> right -> FLOP.
; RANGE child/sibling records the expression tree, next is the left entry,
; operand16 is the right entry, aux24 is FLOP. FLIP/FLOP operand16 borrows
; RANGE; aux24 is an optional constant-pool PV holding the $. global key.
; Runtime state never lives in these shared, immutable OP records.
CC32_RANGE_ID EQU 0xC540
CC32_FLIP_ID EQU 0xC544
CC32_FLOP_ID EQU 0xC548
CC32_RANGE_FLAGS EQU 0xC54C
CC32_RANGE_KEY EQU 0xC550
CC32_RANGE_BUFFER EQU 0xC554
semantic32_range:
    XOR A
    JR semantic32_range_begin
semantic32_range3:
    LD A,1
semantic32_range_begin:
    LD (CC32_RANGE_FLAGS),A
    CALL semantic32_first
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_CONDITION
    LD BC,28
    LDIR
    LD HL,2
    CALL semantic32_rhs
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_THEN
    LD BC,28
    LDIR
    LD HL,0
    LD (CC32_RANGE_KEY),HL
    LD (CC32_RANGE_KEY+2),HL
    LD HL,CC32_CONDITION+16
    LD DE,CC32_SEM+16
    LD BC,4
    LDIR
    LD A,112
    CALL semantic32_setup
    LD A,(CC32_RANGE_FLAGS)
    LD (CC32_NODE+2),A
    LD HL,CC32_CONDITION
    LD DE,CC32_NODE+4
    LD BC,4
    LDIR
    LD HL,CC32_CONDITION+8
    LD DE,CC32_NODE+8
    LD BC,4
    LDIR
    LD HL,CC32_THEN
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    CALL semantic32_make
    RET C
    LD HL,CC32_NEW_OP
    LD DE,CC32_RANGE_ID
    LD BC,4
    LDIR
    LD A,113
    CALL semantic32_setup
    LD HL,(CC32_CONDITION+8)
    LD DE,(CC32_CONDITION+10)
    CALL semantic32_range_endpoint
    RET C
    CALL semantic32_make
    RET C
    LD HL,CC32_NEW_OP
    LD DE,CC32_FLIP_ID
    LD BC,4
    LDIR
    LD A,114
    CALL semantic32_setup
    LD HL,(CC32_THEN+8)
    LD DE,(CC32_THEN+10)
    CALL semantic32_range_endpoint
    RET C
    CALL semantic32_make
    RET C
    LD HL,CC32_NEW_OP
    LD DE,CC32_FLOP_ID
    LD BC,4
    LDIR
    CALL semantic32_copy_new_edge
    LD HL,(CC32_RANGE_ID)
    LD DE,(CC32_RANGE_ID+2)
    LD A,24
    CALL semantic32_edge
    RET C
    LD HL,(CC32_THEN+4)
    LD DE,(CC32_THEN+6)
    LD A,4
    CALL semantic32_edge
    RET C
    LD HL,CC32_FLIP_ID
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_CONDITION+4)
    LD DE,(CC32_CONDITION+6)
    LD A,4
    CALL semantic32_edge
    RET C
    LD HL,CC32_THEN
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_FLIP_ID)
    LD DE,(CC32_FLIP_ID+2)
    LD A,4
    CALL semantic32_edge
    RET C
    LD HL,CC32_THEN+8
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_CONDITION+8)
    LD DE,(CC32_CONDITION+10)
    LD A,12
    CALL semantic32_edge
    RET C
    LD HL,CC32_RANGE_ID
    LD DE,CC32_SEM
    LD BC,4
    LDIR
    LD HL,CC32_FLOP_ID
    LD BC,4
    LDIR
    LD HL,CC32_RANGE_ID
    LD BC,4
    LDIR
    LD HL,CC32_RANGE_ID
    LD DE,CC32_SEM+24
    LD BC,4
    LDIR
    LD HL,1
    LD (CC32_SEM+12),HL
    DEC HL
    LD (CC32_SEM+14),HL
    LD (CC32_SEM+20),HL
    LD (CC32_SEM+22),HL
    XOR A
    RET
semantic32_range_endpoint:
    CALL op32_view
    RET C
    LD A,(HL)
    CP 1
    JR Z,semantic32_range_constant
    CP O32_DRAFT_IV
    JR NZ,semantic32_range_endpoint_ready
semantic32_range_constant:
    CALL semantic32_range_key
    RET C
    LD HL,CC32_RANGE_KEY
    LD DE,CC32_NODE+24
    LD BC,4
    LDIR
semantic32_range_endpoint_ready:
    LD HL,CC32_RANGE_ID
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    XOR A
    RET
; The pool owns this immutable name PV, including failure cleanup. It is
; borrowed by endpoint ops; no new hidden user-visible lexical is declared.
semantic32_range_key:
    LD HL,(CC32_RANGE_KEY)
    LD DE,(CC32_RANGE_KEY+2)
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    LD HL,2
    LD DE,0
    CALL buf_new
    RET C
    LD (CC32_RANGE_BUFFER),HL
    LD (CC32_RANGE_BUFFER+2),DE
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    LD HL,(CC32_RANGE_BUFFER)
    LD DE,(CC32_RANGE_BUFFER+2)
    CALL buf_page
    JR C,semantic32_range_key_failed
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    LD (HL),36
    INC HL
    LD (HL),46
    LD HL,(CC32_RANGE_BUFFER)
    LD DE,(CC32_RANGE_BUFFER+2)
    CALL sv32_make_pv
    PUSH AF
    PUSH DE
    PUSH HL
    LD HL,(CC32_RANGE_BUFFER)
    LD DE,(CC32_RANGE_BUFFER+2)
    CALL buf_release
    POP HL
    POP DE
    POP AF
    RET C
    LD (CC32_RANGE_KEY),HL
    LD (CC32_RANGE_KEY+2),DE
    LD (U32_VALUE),HL
    LD (U32_VALUE+2),DE
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_adopt_constant
    RET NC
    PUSH AF
    LD HL,(CC32_RANGE_KEY)
    LD DE,(CC32_RANGE_KEY+2)
    CALL sv32_release
    POP AF
    RET
semantic32_range_key_failed:
    PUSH AF
    LD HL,(CC32_RANGE_BUFFER)
    LD DE,(CC32_RANGE_BUFFER+2)
    CALL buf_release
    POP AF
    RET
