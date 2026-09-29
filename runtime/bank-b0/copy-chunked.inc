; Same B0 disjoint/consecutive-page contract as copy.inc.
; Non-reentrant scratch E014..E01B: remaining, source, dest, chunk (u16).
INCLUDE "copy-setup.inc"
    LD (0xE014),BC
    LD (0xE016),HL
    LD (0xE018),DE
bank_copy_chunk:
    LD BC,(0xE014)
    LD A,B
    OR C
    JP Z,bank_copy_done
    LD HL,SOURCE_END_HIGH*256
    LD DE,(0xE016)
    OR A
    SBC HL,DE
    PUSH HL
    LD HL,DEST_END_HIGH*256
    LD DE,(0xE018)
    OR A
    SBC HL,DE
    POP DE
    PUSH HL
    OR A
    SBC HL,DE
    POP HL
    JR C,bank_copy_min_boundary
    EX DE,HL
bank_copy_min_boundary:
    PUSH HL
    OR A
    SBC HL,BC
    POP HL
    JR NC,bank_copy_min_count
    LD B,H
    LD C,L
bank_copy_min_count:
    LD (0xE01A),BC
    LD HL,(0xE016)
    LD DE,(0xE018)
    LDIR
    LD (0xE016),HL
    LD (0xE018),DE
    LD HL,(0xE014)
    LD DE,(0xE01A)
    OR A
    SBC HL,DE
    LD (0xE014),HL
    LD A,H
    OR L
    JP Z,bank_copy_done
    LD HL,(0xE016)
    LD DE,(0xE018)
    LD A,H
    CP SOURCE_END_HIGH
    CALL Z,bank_copy_next_source
    LD A,D
    CP DEST_END_HIGH
    CALL Z,bank_copy_next_dest
    LD (0xE016),HL
    LD (0xE018),DE
    JP bank_copy_chunk
INCLUDE "copy-finish.inc"
