; M45 filesystem workspace: caller maps one private RAM page in window 5.
; No Perl callbacks or mapping changes occur inside this layer. IX is a
; caller-owned 32-byte open description, never an inode or a device handle.
F45_TOTAL EQU 0x5000
F45_FREE EQU 0x5004
F45_CUR EQU 0x500C
F45_PARENT EQU 0x5010
F45_CHILD EQU 0x5014
F45_CHAIN EQU 0x5018
F45_LEFT EQU 0x501C
F45_BLOCK EQU 0x5024
F45_PATH EQU 0x5028
F45_PLEN EQU 0x502A
F45_NAME EQU 0x502C
F45_NLEN EQU 0x502E
F45_FLAGS EQU 0x5030
F45_KIND EQU 0x5031
F45_TARGET EQU 0x5034
F45_SIZE EQU 0x5038
F45_POS EQU 0x503C
F45_PTR EQU 0x5040
F45_WANT EQU 0x5042
F45_DONE EQU 0x5044
F45_CHUNK EQU 0x5046
F45_OFFSET EQU 0x5048
F45_PREV EQU 0x504C
F45_NEW EQU 0x5050
F45_END EQU 0x5054
F45_IOPTR EQU 0x5058
F45_ERROR EQU 0x505A
F45_SUPER EQU 0x5100
F45_NODE EQU 0x5300
F45_DATA EQU 0x5500
F45_ZERO EQU 0x5700
; errno values follow the pinned reference environment; carry means failure.
fs45_eio:
    LD A,5
    SCF
    RET
fs45_enoent:
    LD A,2
    SCF
    RET
fs45_einval:
    LD A,22
    SCF
    RET
fs45_enotdir:
    LD A,20
    SCF
    RET
fs45_eisdir:
    LD A,21
    SCF
    RET
fs45_enospc:
    LD A,28
    SCF
    RET
fs45_erofs:
    LD A,30
    SCF
    RET
fs45_ebadf:
    LD A,9
    SCF
    RET
fs45_enametoolong:
    LD A,63
    SCF
    RET
fs45_eexist:
    LD A,17
    SCF
    RET
; Compare unsigned32 at HL and DE, retaining both pointers. Carry = left<right.
fs45_compare:
    PUSH HL
    PUSH DE
    INC HL
    INC HL
    INC HL
    INC DE
    INC DE
    INC DE
    LD B,4
fs45_compare_loop:
    LD A,(DE)
    LD C,A
    LD A,(HL)
    CP C
    JR NZ,fs45_compare_done
    DEC HL
    DEC DE
    DJNZ fs45_compare_loop
fs45_compare_done:
    POP DE
    POP HL
    RET
fs45_copy4:
    LD BC,4
    LDIR
    RET
fs45_zero4:
    XOR A
    LD (HL),A
    INC HL
    LD (HL),A
    INC HL
    LD (HL),A
    INC HL
    LD (HL),A
    RET
fs45_iszero:
    PUSH HL
    LD A,(HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    POP HL
    RET
fs45_decrement:
    LD B,4
fs45_decrement_loop:
    LD A,(HL)
    DEC (HL)
    OR A
    RET NZ
    INC HL
    DJNZ fs45_decrement_loop
    SCF
    RET
fs45_load4:
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD L,C
    LD H,B
    RET
; F45_BLOCK is a media block. Setting all four address bytes is software work.
fs45_address:
    LD HL,F45_BLOCK
    LD DE,F45_TOTAL
    CALL fs45_compare
    JP NC,fs45_eio
    LD HL,(F45_BLOCK)
    LD DE,(F45_BLOCK+2)
    LD B,9
fs45_shift_address:
    ADD HL,HL
    RL E
    RL D
    DJNZ fs45_shift_address
    LD A,L
    OUT (0xA0),A
    LD A,H
    OUT (0xA1),A
    LD A,E
    OUT (0xA2),A
    LD A,D
    OUT (0xA3),A
    XOR A
    OUT (0xA6),A
    RET
fs45_device_check:
    IN A,(0xA6)
    OR A
    RET Z
    CP 2
    JP Z,fs45_erofs
    JP fs45_eio
; DE:HL block, BC CPU buffer. Each buffer must fit its mapped window.
fs45_readblock:
    LD (F45_BLOCK),HL
    LD (F45_BLOCK+2),DE
    LD (F45_IOPTR),BC
    CALL fs45_address
    RET C
    LD HL,(F45_IOPTR)
    LD BC,0x00A4
    INIR
    INIR
    JP fs45_device_check
fs45_writeblock:
    LD (F45_BLOCK),HL
    LD (F45_BLOCK+2),DE
    LD (F45_IOPTR),BC
    CALL fs45_writable
    RET C
    CALL fs45_address
    RET C
    LD HL,(F45_IOPTR)
    LD BC,0x00A4
    OTIR
    OTIR
    JP fs45_device_check
fs45_writable:
    IN A,(0xA5)
    AND 2
    JP NZ,fs45_erofs
    RET
; Link must name an allocated non-superblock within the mounted capacity.
fs45_valid_link:
    CALL fs45_iszero
    JP Z,fs45_eio
    LD DE,F45_TOTAL
    CALL fs45_compare
    JP NC,fs45_eio
    OR A
    RET
fs45_readnode:
    LD HL,F45_CUR
    CALL fs45_valid_link
    RET C
    LD HL,F45_CUR
    CALL fs45_load4
    LD BC,F45_NODE
    CALL fs45_readblock
    RET C
    LD A,(F45_NODE)
    CP 1
    JR Z,fs45_node_name
    CP 2
    JP NZ,fs45_eio
fs45_node_name:
    LD A,(F45_NODE+25)
    OR A
    JP NZ,fs45_eio
    LD HL,F45_NODE+8
    JP fs45_valid_link
fs45_writenode:
    LD HL,F45_CUR
    CALL fs45_load4
    LD BC,F45_NODE
    JP fs45_writeblock
fs45_readsuper:
    LD HL,0
    LD DE,0
    LD BC,F45_SUPER
    CALL fs45_readblock
    RET C
    LD HL,(F45_SUPER)
    LD DE,0x505A
    OR A
    SBC HL,DE
    JP NZ,fs45_eio
    LD HL,(F45_SUPER+2)
    LD DE,0x5346
    OR A
    SBC HL,DE
    JP NZ,fs45_eio
    LD HL,(F45_SUPER+4)
    LD DE,0x0901
    OR A
    SBC HL,DE
    JP NZ,fs45_eio
    LD HL,F45_SUPER+8
    LD DE,F45_TOTAL
    CALL fs45_compare
    JP NZ,fs45_eio
    LD HL,F45_SUPER+12
    LD DE,F45_FREE
    CALL fs45_copy4
    LD HL,F45_FREE
    CALL fs45_iszero
    CALL NZ,fs45_valid_link
    RET C
    LD HL,(F45_SUPER+16)
    DEC HL
    LD A,H
    OR L
    JP NZ,fs45_eio
    LD HL,(F45_SUPER+18)
    LD A,H
    OR L
    JP NZ,fs45_eio
    XOR A
    RET
fs45_writesuper:
    LD HL,F45_FREE
    LD DE,F45_SUPER+12
    CALL fs45_copy4
    LD HL,0
    LD DE,0
    LD BC,F45_SUPER
    JP fs45_writeblock
; Mount computes capacity from hardware before trusting any medium pointer.
fs45_mount:
    IN A,(0xA7)
    CP 1
    JP NZ,fs45_eio
    IN A,(0xA8)
    LD L,A
    IN A,(0xA9)
    LD H,A
    IN A,(0xAA)
    LD E,A
    IN A,(0xAB)
    LD D,A
    LD B,9
fs45_capacity_shift:
    SRL D
    RR E
    RR H
    RR L
    DJNZ fs45_capacity_shift
    LD (F45_TOTAL),HL
    LD (F45_TOTAL+2),DE
    LD A,D
    OR E
    JR NZ,fs45_mount_size
    LD A,H
    OR A
    JR NZ,fs45_mount_size
    LD A,L
    CP 2
    JP C,fs45_eio
fs45_mount_size:
    CALL fs45_readsuper
    RET C
    LD HL,F45_ZERO
    LD (HL),0
    LD DE,F45_ZERO+1
    LD BC,511
    LDIR
    LD HL,1
    LD (F45_CUR),HL
    LD HL,0
    LD (F45_CUR+2),HL
    CALL fs45_readnode
    RET C
    LD A,(F45_NODE)
    CP 2
    JP NZ,fs45_eio
    LD HL,F45_NODE+8
    LD DE,F45_CUR
    CALL fs45_compare
    JP NZ,fs45_eio
    XOR A
    RET
; Allocate and clear a block. Caller supplies kind in A; NODE is preserved.
fs45_allocate:
    LD (F45_KIND),A
    CALL fs45_writable
    RET C
    CALL fs45_readsuper
    RET C
    LD HL,F45_FREE
    CALL fs45_iszero
    JP Z,fs45_enospc
    LD DE,F45_NEW
    CALL fs45_copy4
    LD HL,F45_NEW
    CALL fs45_load4
    LD BC,F45_DATA
    CALL fs45_readblock
    RET C
    LD A,(F45_DATA)
    OR A
    JP NZ,fs45_eio
    LD HL,F45_DATA+4
    CALL fs45_iszero
    CALL NZ,fs45_valid_link
    RET C
    LD HL,F45_DATA+4
    LD DE,F45_NEW
    CALL fs45_compare
    JP Z,fs45_eio
    LD HL,F45_DATA+4
    LD DE,F45_FREE
    CALL fs45_copy4
    CALL fs45_writesuper
    RET C
    LD HL,F45_ZERO
    LD DE,F45_DATA
    LD BC,512
    LDIR
    LD A,(F45_KIND)
    LD (F45_DATA),A
    LD HL,F45_NEW
    CALL fs45_load4
    LD BC,F45_DATA
    CALL fs45_writeblock
    RET C
    LD HL,F45_NEW
    JP fs45_load4
; Read CHAIN data, validate its owner and decrement a finite traversal budget.
fs45_readdata:
    LD HL,F45_LEFT
    CALL fs45_iszero
    JP Z,fs45_eio
    CALL fs45_decrement
    LD HL,F45_CHAIN
    CALL fs45_valid_link
    RET C
    LD HL,F45_CHAIN
    CALL fs45_load4
    LD BC,F45_DATA
    CALL fs45_readblock
    RET C
    LD A,(F45_DATA)
    CP 3
    JP NZ,fs45_eio
    LD HL,F45_DATA+8
    LD DE,F45_CUR
    CALL fs45_compare
    JP NZ,fs45_eio
    XOR A
    RET
fs45_budget:
    LD HL,F45_TOTAL
    LD DE,F45_LEFT
    JP fs45_copy4
