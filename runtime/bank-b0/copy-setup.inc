; B0 forward-copy baseline; consecutive physical pages, disjoint buffers.
; HL=source window address, DE=destination, BC=byte count (0..65535).
; E010/E012 are physical cursors; source/destination windows are restored.
; Not the B3 buffer allocator or memmove. Shadow registers are scratch.
bank_copy:
    EXX
    IN A,(SOURCE_LOW_PORT)
    LD L,A
    IN A,(SOURCE_HIGH_PORT)
    LD H,A
    PUSH HL
    IN A,(DEST_LOW_PORT)
    LD L,A
    IN A,(DEST_HIGH_PORT)
    LD H,A
    PUSH HL
    LD HL,(0xE010)
    LD A,L
    OUT (SOURCE_LOW_PORT),A
    LD A,H
    OUT (SOURCE_HIGH_PORT),A
    LD HL,(0xE012)
    LD A,L
    OUT (DEST_LOW_PORT),A
    LD A,H
    OUT (DEST_HIGH_PORT),A
    EXX
