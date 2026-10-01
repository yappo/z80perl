; Z80 page allocator. Profile: RAM pages 0..count-1, count 17..32768.
; Pages 0..15 are reserved for the transitional runtime. Page 16 holds a
; bitmap: one means reserved/allocated, zero means free. Free pages hold their
; next page at offset zero. No table proportional to RAM lives in resident RAM.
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
mm_init:
    XOR A
    LD (0xE4B9),A
    LD (0xE4BA),A
    LD (0xF507),A
    PUSH HL
    CALL id_cache_reset
    POP HL
    LD A,H
    CP 0x80
    JR C,mm_init_upper_ok
    JP NZ,mm_range
    LD A,L
    OR A
    JP NZ,mm_range
mm_init_upper_ok:
    PUSH HL
    LD DE,MM_FIRST_FREE
    OR A
    SBC HL,DE
    POP HL
    JP C,mm_range
    LD (MM_RAM_COUNT),HL
    LD DE,MM_FIRST_FREE
    OR A
    SBC HL,DE
    LD (MM_FREE_COUNT),HL
    LD A,H
    OR L
    LD HL,0xFFFF
    JR Z,mm_init_head
    LD HL,MM_FIRST_FREE
mm_init_head:
    LD (MM_FREE_HEAD),HL
    CALL mm_get5
    PUSH HL
    LD HL,MM_BITMAP_PAGE
    CALL mm_map5
    LD HL,MM_WINDOW
    LD DE,MM_WINDOW+1
    LD BC,4095
    LD (HL),255
    LDIR
    LD HL,MM_FIRST_FREE
mm_init_page:
    LD DE,(MM_RAM_COUNT)
    OR A
    SBC HL,DE
    JR Z,mm_init_done
    ADD HL,DE
    LD (MM_TARGET),HL
    CALL mm_map5
    LD DE,(MM_TARGET)
    INC DE
    LD HL,(MM_RAM_COUNT)
    OR A
    SBC HL,DE
    JR NZ,mm_init_link
    LD DE,0xFFFF
mm_init_link:
    LD (MM_WINDOW),DE
    LD HL,(MM_TARGET)
    CALL mm_bit
    CPL
    AND (HL)
    LD (HL),A
    LD HL,(MM_TARGET)
    INC HL
    JR mm_init_page
mm_init_done:
    POP HL
    CALL mm_map5
    XOR A
    RET

; Preserve input HL on success. No selector writes on an invalid page.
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
    JR Z,mm_capacity
    CALL mm_validate
    RET C
    LD (MM_TARGET),HL
    CALL mm_get5
    PUSH HL
    LD HL,(MM_TARGET)
    CALL mm_map5
    LD DE,(MM_WINDOW)
    LD (MM_NEXT),DE
    LD HL,(MM_TARGET)
    CALL mm_bit
    LD B,A
    AND (HL)
    JR NZ,mm_corrupt_restore
    LD A,B
    OR (HL)
    LD (HL),A
    LD HL,(MM_NEXT)
    LD (MM_FREE_HEAD),HL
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
