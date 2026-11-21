; Z80 page allocator. Profile: RAM pages 0..count-1, count 17..32768.
; Pages 0..15 are reserved for the transitional runtime. Page 16 holds a
; bitmap: one means reserved/allocated, zero means free. Never-used pages
; are issued by MM_VIRGIN_PAGE; only returned pages hold a free-list link.
; No table proportional to RAM lives in resident RAM.
; All public entries restore window 5. IX/IY are preserved; AF/BC/DE/HL scratch.
; Success A=0/NC; failure A=reason/C. Alloc returns HL=physical page.

mm_map5:
    LD A,L
    OUT (MM_PORT_LOW),A
    LD A,H
    OUT (MM_PORT_HIGH),A
    RET
mm_get5:
    IN A,(MM_PORT_LOW)
    LD L,A
    IN A,(MM_PORT_HIGH)
    LD H,A
    RET

; HL=page -> HL=bitmap byte address, A=bit mask. Window 5 becomes bitmap.
mm_bit:
    LD A,L
    AND 7
    LD B,A
    LD C,1
    JR Z,mm_bit_shift_done
mm_bit_shift:
    SLA C
    DJNZ mm_bit_shift
mm_bit_shift_done:
    SRL H
    RR L
    SRL H
    RR L
    SRL H
    RR L
    LD DE,MM_WINDOW
    ADD HL,DE
    PUSH HL
    LD HL,MM_BITMAP_PAGE
    CALL mm_map5
    POP HL
    LD A,C
    RET

; Called once per power-on by Z80, with HL from the boot ROM RAM count.
mm_validate:
    PUSH HL
    LD DE,MM_FIRST_FREE
    OR A
    SBC HL,DE
    POP HL
    JP C,mm_range
    PUSH HL
    LD DE,(MM_RAM_COUNT)
    OR A
    SBC HL,DE
    POP HL
    JP NC,mm_range
    XOR A
    RET
mm_range:
    LD A,MM_E_RANGE
    SCF
    RET

mm_page_alloc:
    LD HL,(MM_FREE_HEAD)
    LD A,H
    AND L
    CP 255
    JR Z,mm_alloc_virgin
    CALL mm_validate
    RET C
    LD (MM_TARGET),HL
    XOR A
    LD (MM_ALLOC_KIND),A
    CALL mm_get5
    PUSH HL
    LD HL,(MM_TARGET)
    CALL mm_map5
    LD DE,(MM_WINDOW)
    LD (MM_NEXT),DE
    JR mm_alloc_mark
mm_alloc_virgin:
    LD HL,(MM_VIRGIN_PAGE)
    LD DE,(MM_RAM_COUNT)
    OR A
    SBC HL,DE
    JR Z,mm_capacity
    ADD HL,DE
    CALL mm_validate
    RET C
    LD (MM_TARGET),HL
    LD A,1
    LD (MM_ALLOC_KIND),A
    CALL mm_get5
    PUSH HL
mm_alloc_mark:
    LD HL,(MM_TARGET)
    CALL mm_bit
    LD B,A
    AND (HL)
    JR NZ,mm_corrupt_restore
    LD A,B
    OR (HL)
    LD (HL),A
    LD A,(MM_ALLOC_KIND)
    OR A
    JR NZ,mm_alloc_advance
    LD HL,(MM_NEXT)
    LD (MM_FREE_HEAD),HL
    JR mm_alloc_count
mm_alloc_advance:
    LD HL,(MM_VIRGIN_PAGE)
    INC HL
    LD (MM_VIRGIN_PAGE),HL
mm_alloc_count:
    LD HL,(MM_FREE_COUNT)
    DEC HL
    LD (MM_FREE_COUNT),HL
    JR mm_success_restore

mm_capacity:
    LD A,MM_E_CAPACITY
    SCF
    RET

mm_page_free:
    CALL mm_validate
    RET C
    LD (MM_TARGET),HL
    CALL mm_get5
    PUSH HL
    LD HL,(MM_TARGET)
    CALL mm_bit
    LD B,A
    AND (HL)
    JR Z,mm_double_free_restore
    LD A,B
    CPL
    AND (HL)
    LD (HL),A
    LD HL,(MM_TARGET)
    CALL mm_map5
    LD DE,(MM_FREE_HEAD)
    LD (MM_WINDOW),DE
    LD (MM_FREE_HEAD),HL
    LD HL,(MM_FREE_COUNT)
    INC HL
    LD (MM_FREE_COUNT),HL
mm_success_restore:
    POP HL
    CALL mm_map5
    LD HL,(MM_TARGET)
    XOR A
    RET
mm_double_free_restore:
    LD B,MM_E_FREE
    JR mm_failure_restore
mm_corrupt_restore:
    LD B,MM_E_CORRUPT
mm_failure_restore:
    POP HL
    CALL mm_map5
    LD A,B
    SCF
    RET
