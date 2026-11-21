; IX=namespace -> DE:HL is a safe inclusive lower bound for live IDs.
; The common radix prefix proves all lower keys absent. This is not an
; iterator: callers must still look up each candidate and handle deletion.
; Empty namespaces return next_id. Window 5 and both index registers are
; preserved; no allocation and no pointer survives the restored mapping.
id_namespace_scan_begin:
    CALL mm_get5
    PUSH HL
    CALL id_load_header
    JR NC,id_scan_prefix
    CP MM_E_ABSENT
    JR NZ,id_scan_return
    LD L,(IX+4)
    LD H,(IX+5)
    LD E,(IX+6)
    LD D,(IX+7)
    XOR A
    JR id_scan_return
id_scan_prefix:
    LD A,(ID_START)
    LD B,A
    LD A,4
    SUB B
    LD B,A
    LD HL,ID_PREFIX
    JR Z,id_scan_load
    XOR A
id_scan_zero:
    LD (HL),A
    INC HL
    DJNZ id_scan_zero
id_scan_load:
    LD HL,(ID_PREFIX)
    LD DE,(ID_PREFIX+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,id_scan_ready
    INC HL
id_scan_ready:
    XOR A
id_scan_return:
    EX AF,AF'
    EXX
    POP HL
    CALL mm_map5
    EXX
    EX AF,AF'
    RET

; IX=root/namespace, DE:HL=inclusive key -> next existing key, or ABSENT/C.
; Read the radix tree afresh on every call: callers may delete the returned
; record or run callbacks before asking for its successor. Empty subtrees
; advance the corresponding key byte, so large holes cost tree work rather
; than a lookup for every missing integer. No heap allocation; IX/IY/window5
; preserved. Key FFFFFFFF is valid; callers finish when increment wraps.
id_directory_next:
    CALL id_temp_flush
    RET C
    LD (ID_KEY),HL
    LD (ID_KEY+2),DE
    CALL mm_get5
    PUSH HL
id_next_retry:
    CALL id_load_header
    JP C,id_scan_return
    LD A,(ID_START)
    OR A
    JR Z,id_next_prefix_ready
    LD B,A
    LD HL,ID_KEY+3
    LD DE,ID_PREFIX+3
id_next_prefix_byte:
    LD A,(DE)
    CP (HL)
    JP C,id_next_absent
    JR NZ,id_next_adopt_prefix
    DEC HL
    DEC DE
    DJNZ id_next_prefix_byte
    JR id_next_prefix_ready
id_next_adopt_prefix:
    LD HL,ID_PREFIX
    LD DE,ID_KEY
    LD BC,4
    LDIR
    LD A,(ID_START)
    LD B,A
    LD A,4
    SUB B
    LD B,A
    JR Z,id_next_prefix_ready
    LD HL,ID_KEY
    XOR A
id_next_adopt_zero:
    LD (HL),A
    INC HL
    DJNZ id_next_adopt_zero
id_next_prefix_ready:
    LD A,(ID_START)
    LD (ID_DEPTH),A
id_next_walk:
    LD HL,(ID_BLOCK)
    LD A,H
    AND L
    CP 255
    JR Z,id_next_empty_child
    LD A,(ID_DEPTH)
    CP 4
    JP Z,id_next_found
    CALL mm_map5
    LD A,(ID_DEPTH)
    LD B,A
    LD A,3
    SUB B
    LD L,A
    LD H,0
    LD DE,ID_KEY
    ADD HL,DE
    LD L,(HL)
    LD H,0
    ADD HL,HL
    ADD HL,HL
    LD DE,(ID_BLOCK+2)
    ADD HL,DE
    LD DE,MM_WINDOW
    ADD HL,DE
    LD A,(ID_DEPTH)
    CP 3
    JR NZ,id_next_descend
    LD A,(ID_KEY)
    LD B,A
id_next_leaf_slot:
    LD A,(HL)
    INC HL
    AND (HL)
    CP 255
    JR NZ,id_next_leaf_found
    INC B
    JR Z,id_next_leaf_end
    INC HL
    INC HL
    INC HL
    JR id_next_leaf_slot
id_next_leaf_found:
    LD A,B
    LD (ID_KEY),A
    JP id_next_found
id_next_leaf_end:
    LD A,255
    LD (ID_KEY),A
    LD A,4
    LD (ID_DEPTH),A
    JP id_next_empty_child
id_next_descend:
    LD DE,ID_BLOCK
    LD BC,4
    LDIR
    LD HL,ID_DEPTH
    INC (HL)
    JR id_next_walk
id_next_empty_child:
    LD A,(ID_DEPTH)
    LD B,A
    LD A,(ID_START)
    CP B
    JR Z,id_next_absent
    LD A,4
    SUB B
    LD C,A
    LD B,A
    LD HL,ID_KEY
    OR A
    JR Z,id_next_increment
    XOR A
id_next_reset_lower:
    LD (HL),A
    INC HL
    DJNZ id_next_reset_lower
id_next_increment:
    INC (HL)
    JP NZ,id_next_retry
    INC HL
    INC C
    LD A,C
    CP 4
    JR C,id_next_increment
id_next_absent:
    LD A,MM_E_ABSENT
    SCF
    JP id_scan_return
id_next_found:
    LD HL,(ID_KEY)
    LD DE,(ID_KEY+2)
    XOR A
    JP id_scan_return

id_cache_reset_namespace:
    XOR A
    LD (BF_LAST_VALID),A
    LD A,(ID_CACHE_LIVE)
    OR A
    RET Z
    PUSH IX
    POP DE
    LD A,D
    AND 0xF0
    CP 0xE0
    RET NZ
    LD HL,ID_CACHE
    LD B,64
id_cache_reset_namespace_next:
    LD A,(HL)
    CP E
    JR NZ,id_cache_reset_namespace_advance
    INC HL
    LD A,(HL)
    DEC HL
    CP D
    JR NZ,id_cache_reset_namespace_advance
    LD (HL),0
    INC HL
    LD (HL),0
    DEC HL
id_cache_reset_namespace_advance:
    LD A,L
    ADD A,16
    LD L,A
    JR NC,id_cache_reset_namespace_no_carry
    INC H
id_cache_reset_namespace_no_carry:
    DJNZ id_cache_reset_namespace_next
    RET
id_cache_reset:
    ; Only tags determine validity; payload bytes may be from a prior boot.
    LD HL,ID_CACHE
    LD B,64
id_cache_reset_tag:
    LD (HL),0
    INC HL
    LD (HL),0
    LD A,L
    ADD A,15
    LD L,A
    JR NC,id_cache_reset_tag_next
    INC H
id_cache_reset_tag_next:
    DJNZ id_cache_reset_tag
    XOR A
    LD (ID_CACHE_LIVE),A
    LD (BF_LAST_VALID),A
    RET

buf_init:
    XOR A
    LD (BF_LAST_VALID),A
    XOR A
    LD (GPC_VALID),A
    LD (SI53_ENABLED),A
    PUSH IX
    LD IX,BF_NAMESPACE
    CALL id_namespace_init
    POP IX
    RET

mm_small_init:
    LD HL,SM_HEADS
    LD DE,SM_HEADS+1
    LD BC,13
    LD (HL),255
    LDIR
    XOR A
    RET

id_namespace_init:
    CALL id_dir_init
    LD (IX+4),1
    LD (IX+5),0
    LD (IX+6),0
    LD (IX+7),0
    LD (IX+8),0
    LD (IX+9),0
    LD (IX+10),0
    LD (IX+11),0
    RET

mm_init:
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
    LD HL,MM_FIRST_FREE
    LD (MM_VIRGIN_PAGE),HL
    LD HL,0xFFFF
    LD (MM_FREE_HEAD),HL
    INC HL
    LD (IO46_ACTIVE_PAGE),HL
    XOR A
    LD (0xE4B9),A
    LD (0xE4BA),A
    LD (0xF507),A
    CALL id_cache_reset
    CALL id_alloc_reset
    CALL mm_get5
    PUSH HL
    LD HL,MM_BITMAP_PAGE
    CALL mm_map5
    LD HL,(MM_RAM_COUNT)
    LD DE,7
    ADD HL,DE
    SRL H
    RR L
    SRL H
    RR L
    SRL H
    RR L
    LD B,H
    LD C,L
    DEC BC
    LD HL,MM_WINDOW
    LD DE,MM_WINDOW+1
    LD (HL),0
    LDIR
    LD HL,MM_WINDOW
    LD (HL),255
    INC HL
    LD (HL),255
    INC HL
    LD (HL),1
    ; Mark unused bits in the last byte unavailable without touching bytes
    ; beyond the installed RAM range. DE points one byte after that byte.
    LD HL,(MM_RAM_COUNT)
    LD A,L
    AND 7
    JR Z,mm_init_done
    LD B,A
    LD A,255
mm_init_padding:
    ADD A,A
    DJNZ mm_init_padding
    EX DE,HL
    DEC HL
    OR (HL)
    LD (HL),A
mm_init_done:
    POP HL
    CALL mm_map5
    XOR A
    RET

; Preserve input HL on success. No selector writes on an invalid page.
