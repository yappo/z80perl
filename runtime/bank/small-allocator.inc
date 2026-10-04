; Size classes 16..1024. Each page has a 64-byte header and a 252-bit bitmap.
; Header: next:u16, class:u8, magic:A7, used:u16, slots:u16, free-byte:u8,
; reserved:7,
; bitmap:32, reserved:16. Physical pointers are not persistent identities.
; mm_small_alloc HL=size -> HL=page, DE=offset, A=0/NC; A=error/C on failure.
; mm_small_free HL=page, DE=offset. Window 5 and IX/IY are preserved.

mm_small_init:
    LD HL,SM_HEADS
    LD DE,SM_HEADS+1
    LD BC,13
    LD (HL),255
    LDIR
    XOR A
    RET
mm_small_head:
    LD A,(SM_CLASS)
    ADD A,A
    LD L,A
    LD H,0
    LD DE,SM_HEADS
    ADD HL,DE
    RET
mm_small_info:
    LD A,(SM_CLASS)
    LD L,A
    LD H,0
    LD DE,mm_small_slots
    ADD HL,DE
    LD A,(HL)
    LD (SM_SLOTS),A
    LD DE,16
    LD A,(SM_CLASS)
    OR A
    JR Z,mm_small_info_done
    LD B,A
mm_small_size_shift:
    SLA E
    RL D
    DJNZ mm_small_size_shift
mm_small_info_done:
    LD (SM_SIZE),DE
    RET
mm_small_choose:
    LD A,H
    OR L
    JP Z,mm_range
    PUSH HL
    LD DE,1025
    OR A
    SBC HL,DE
    POP HL
    JP NC,mm_range
    LD DE,16
    XOR A
mm_small_choose_loop:
    PUSH HL
    OR A
    SBC HL,DE
    POP HL
    JR C,mm_small_chosen
    JR Z,mm_small_chosen
    SLA E
    RL D
    INC A
    JR mm_small_choose_loop
mm_small_chosen:
    LD (SM_CLASS),A
    CALL mm_small_info
    XOR A
    RET

mm_small_alloc:
    CALL mm_small_choose
    RET C
    JR mm_small_alloc_ready
; A=size class already chosen when a record namespace was initialized.
mm_small_alloc_class:
    CP 7
    JP NC,mm_range
    LD (SM_CLASS),A
    CALL mm_small_info
mm_small_alloc_ready:
    CALL mm_get5
    PUSH HL
    CALL mm_small_head
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
mm_small_scan:
    LD A,H
    AND L
    CP 255
    JP Z,mm_small_new_page
    LD (SM_PAGE),HL
    CALL mm_map5
    LD A,(MM_WINDOW+3)
    CP 0xA7
    JP NZ,mm_small_corrupt
    LD A,(SM_CLASS)
    LD HL,MM_WINDOW+2
    CP (HL)
    JP NZ,mm_small_corrupt
    LD A,(MM_WINDOW+5)
    OR A
    JP NZ,mm_small_corrupt
    LD A,(MM_WINDOW+4)
    LD B,A
    LD A,(SM_SLOTS)
    CP B
    JR Z,mm_small_full
    JP C,mm_small_corrupt
    ; The hint is a bitmap byte, not an object identity. Free lowers it;
    ; allocation only advances it past bytes which are completely occupied.
    LD A,(MM_WINDOW+8)
    CP 32
    JP NC,mm_small_corrupt
    LD L,A
    LD H,0
    LD DE,MM_WINDOW+16
    ADD HL,DE
    ADD A,A
    ADD A,A
    ADD A,A
    LD C,A
mm_small_scan_byte:
    LD A,(HL)
    CP 255
    JR NZ,mm_small_scan_bit_start
    INC HL
    LD A,C
    ADD A,8
    JP C,mm_small_corrupt
    LD C,A
    JR mm_small_scan_byte
mm_small_scan_bit_start:
    LD A,C
    RRCA
    RRCA
    RRCA
    AND 31
    LD (MM_WINDOW+8),A
    LD B,1
mm_small_scan_bit:
    LD A,(HL)
    AND B
    JR Z,mm_small_found
    INC C
    SLA B
    JR mm_small_scan_bit
mm_small_found:
    LD A,(SM_SLOTS)
    CP C
    JP Z,mm_small_corrupt
    JP C,mm_small_corrupt
    LD A,B
    OR (HL)
    LD (HL),A
    LD HL,MM_WINDOW+4
    INC (HL)
    LD L,C
    LD H,0
    LD A,(SM_CLASS)
    ADD A,4
    LD B,A
mm_small_offset_shift:
    ADD HL,HL
    DJNZ mm_small_offset_shift
    LD DE,64
    ADD HL,DE
    LD (SM_OFFSET),HL
    JP mm_small_success
mm_small_full:
    LD HL,(MM_WINDOW)
    JP mm_small_scan
mm_small_new_page:
    CALL mm_page_alloc
    JP C,mm_small_error
    LD (SM_PAGE),HL
    CALL mm_map5
    LD HL,MM_WINDOW
    LD DE,MM_WINDOW+1
    LD BC,63
    LD (HL),0
    LDIR
    CALL mm_small_head
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (MM_WINDOW),DE
    LD DE,(SM_PAGE)
    LD (HL),D
    DEC HL
    LD (HL),E
    LD A,(SM_CLASS)
    LD (MM_WINDOW+2),A
    LD A,0xA7
    LD (MM_WINDOW+3),A
    LD A,(SM_SLOTS)
    LD (MM_WINDOW+6),A
    LD HL,(SM_PAGE)
    JP mm_small_scan

mm_small_free:
    LD (SM_OFFSET),DE
    CALL mm_validate
    RET C
    LD (SM_PAGE),HL
    CALL mm_get5
    PUSH HL
    LD HL,(SM_PAGE)
    CALL mm_bit
    AND (HL)
    JP Z,mm_small_double_free
    LD HL,(SM_PAGE)
    CALL mm_map5
    LD A,(MM_WINDOW+3)
    CP 0xA7
    JP NZ,mm_small_bad_pointer
    LD A,(MM_WINDOW+2)
    CP 7
    JP NC,mm_small_bad_pointer
    LD (SM_CLASS),A
    CALL mm_small_info
    LD HL,(SM_OFFSET)
    LD DE,4096
    OR A
    SBC HL,DE
    JP NC,mm_small_bad_pointer
    ADD HL,DE
    LD DE,64
    OR A
    SBC HL,DE
    JP C,mm_small_bad_pointer
    LD A,(SM_CLASS)
    ADD A,4
    LD B,A
mm_small_index_shift:
    SRL H
    RR L
    JP C,mm_small_bad_pointer
    DJNZ mm_small_index_shift
    LD A,H
    OR A
    JP NZ,mm_small_bad_pointer
    LD A,(SM_SLOTS)
    CP L
    JP Z,mm_small_bad_pointer
    JP C,mm_small_bad_pointer
    LD (SM_INDEX),HL
    LD A,L
    AND 7
    LD B,A
    LD C,1
    JR Z,mm_small_free_mask_ready
mm_small_free_mask:
    SLA C
    DJNZ mm_small_free_mask
mm_small_free_mask_ready:
    SRL H
    RR L
    SRL H
    RR L
    SRL H
    RR L
    LD DE,MM_WINDOW+16
    ADD HL,DE
    LD A,C
    AND (HL)
    JP Z,mm_small_double_free
    LD A,(MM_WINDOW+5)
    OR A
    JP NZ,mm_small_corrupt
    LD A,(MM_WINDOW+4)
    OR A
    JP Z,mm_small_corrupt
    LD A,C
    CPL
    AND (HL)
    LD (HL),A
    LD A,(SM_INDEX)
    RRCA
    RRCA
    RRCA
    AND 31
    LD HL,MM_WINDOW+8
    CP (HL)
    JR NC,mm_small_free_hint_ready
    LD (HL),A
mm_small_free_hint_ready:
    LD HL,MM_WINDOW+4
    DEC (HL)
    JP NZ,mm_small_success
    LD HL,(MM_WINDOW)
    LD (SM_NEXT),HL
    CALL mm_small_head
    LD E,(HL)
    INC HL
    LD D,(HL)
    PUSH HL
    LD HL,(SM_PAGE)
    OR A
    SBC HL,DE
    POP HL
    JR NZ,mm_small_unlink_search
    LD DE,(SM_NEXT)
    LD (HL),D
    DEC HL
    LD (HL),E
    JR mm_small_release_page
mm_small_unlink_search:
    EX DE,HL
    LD BC,(MM_RAM_COUNT)
mm_small_unlink_loop:
    LD A,B
    OR C
    JP Z,mm_small_corrupt
    DEC BC
    CALL mm_validate
    JP C,mm_small_corrupt
    CALL mm_map5
    LD DE,(MM_WINDOW)
    LD HL,(SM_PAGE)
    OR A
    SBC HL,DE
    JR Z,mm_small_unlink_found
    EX DE,HL
    JR mm_small_unlink_loop
mm_small_unlink_found:
    LD DE,(SM_NEXT)
    LD (MM_WINDOW),DE
mm_small_release_page:
    LD HL,(SM_PAGE)
    CALL mm_page_free
    JR C,mm_small_error
mm_small_success:
    POP HL
    CALL mm_map5
    LD HL,(SM_PAGE)
    LD DE,(SM_OFFSET)
    XOR A
    RET
mm_small_bad_pointer:
    LD A,MM_E_RANGE
    JR mm_small_error
mm_small_double_free:
    LD A,MM_E_FREE
    JR mm_small_error
mm_small_corrupt:
    LD A,MM_E_CORRUPT
mm_small_error:
    LD B,A
    POP HL
    CALL mm_map5
    LD A,B
    SCF
    RET
mm_small_slots:
    DB 252,126,63,31,15,7,3
