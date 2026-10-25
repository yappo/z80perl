; Paged byte buffers. Descriptor (32 bytes): refcount:u32, length:u32,
; capacity:u32, directory root:4, page count:u32, flags/owner/reserved:12.
; B4: flag bit 0 stores a <=1024-byte payload in a small record. The root
; field then holds its physical position; page count is zero (no owned page).
; Namespace IDs are monotonic u32. Page directory keys start at zero.
; new(DE:HL length) -> DE:HL ID; retain/release(DE:HL ID).
; page(DE:HL ID, BF_POS:u32) -> HL physical page, DE offset (checked).
; copy/fill use BF_SRC_ID/DST_ID, SRC_POS/DST_POS, COUNT (all u32).
; fill uses BF_FILL. copy has memmove semantics. Inputs are preserved.
; All public entries preserve IX/IY and windows 5/6/7. AF/BC/DE/HL and
; alternate registers are scratch, except documented results. No callbacks
; or interrupt handlers may reenter this kernel while its scratch is live.

buf_init:
    PUSH IX
    LD IX,BF_NAMESPACE
    CALL id_namespace_init
    POP IX
    RET
buf_map_desc:
    LD HL,(BF_DESC)
    CALL mm_map5
    LD DE,(BF_DESC+2)
    LD HL,MM_WINDOW
    ADD HL,DE
    RET
; Only fields 0..20 are active; reserved bytes were cleared at creation.
buf_read_desc:
    CALL buf_map_desc
    LD DE,BF_CACHE
    LD BC,21
    LDIR
    RET
buf_write_desc:
    CALL buf_map_desc
    EX DE,HL
    LD HL,BF_CACHE
    LD BC,21
    LDIR
    RET
buf_lookup:
    LD IX,BF_NAMESPACE
    CALL id_get
    RET C
    LD (BF_DESC),HL
    LD (BF_DESC+2),DE
    JP buf_read_desc
buf_return:
    EX AF,AF'
    EXX
    POP HL
    CALL mm_map5
    POP IX
    EXX
    EX AF,AF'
    RET

buf_new:
    LD (BF_LENGTH),HL
    LD (BF_LENGTH+2),DE
    PUSH IX
    CALL mm_get5
    PUSH HL
    CALL buf_new_inner
    JP buf_return
buf_new_inner:
    ; ceil(length / 4096), checked before allocating anything.
    LD HL,(BF_LENGTH)
    LD DE,(BF_LENGTH+2)
    LD BC,4095
    ADD HL,BC
    JR NC,buf_new_shift
    INC DE
    LD A,D
    OR E
    JP Z,buf_overflow
buf_new_shift:
    ; Divide the checked u32 length by 4096: move one byte, then four bits.
    LD L,H
    LD H,E
    LD E,D
    LD D,0
    LD B,4
buf_new_shift_loop:
    SRL E
    RR H
    RR L
    DJNZ buf_new_shift_loop
    LD A,D
    OR E
    JP NZ,buf_capacity
    LD (BF_PAGES),HL
    LD HL,(BF_LENGTH+2)
    LD A,H
    OR L
    JR NZ,buf_new_check_pages
    LD HL,(BF_LENGTH)
    LD DE,1025
    OR A
    SBC HL,DE
    JR C,buf_new_size_ok
buf_new_check_pages:
    LD HL,(BF_PAGES)
    LD DE,(MM_FREE_COUNT)
    OR A
    SBC HL,DE
    JP C,buf_new_size_ok
    JP NZ,buf_capacity
buf_new_size_ok:
    LD HL,32
    CALL mm_small_alloc
    RET C
    LD (BF_DESC),HL
    LD (BF_DESC+2),DE
    LD HL,BF_CACHE
    LD DE,BF_CACHE+1
    LD BC,31
    LD (HL),0
    LDIR
    LD A,1
    LD (BF_CACHE),A
    LD HL,BF_LENGTH
    LD DE,BF_CACHE+4
    LD BC,4
    LDIR
    LD HL,0xFFFF
    LD (BF_CACHE+12),HL
    LD (BF_CACHE+14),HL
    LD HL,(BF_PAGES)
    LD E,H
    LD H,L
    LD L,0
    LD D,0
    LD B,4
buf_capacity_shift:
    ADD HL,HL
    RL E
    RL D
    DJNZ buf_capacity_shift
    LD (BF_CACHE+8),HL
    LD (BF_CACHE+10),DE
    LD HL,(BF_LENGTH+2)
    LD A,H
    OR L
    JR NZ,buf_new_page_loop
    LD HL,(BF_LENGTH)
    LD A,H
    OR L
    JR Z,buf_new_page_loop
    LD DE,1025
    OR A
    SBC HL,DE
    JR NC,buf_new_page_loop
    LD HL,(BF_LENGTH)
    CALL mm_small_alloc
    JP C,buf_new_failed
    LD (BF_CACHE+12),HL
    LD (BF_CACHE+14),DE
    LD HL,(SM_SIZE)
    LD (BF_CACHE+8),HL
    LD A,1
    LD (BF_CACHE+20),A
    JR buf_new_publish
buf_new_page_loop:
    LD HL,(BF_CACHE+16)
    LD DE,(BF_PAGES)
    OR A
    SBC HL,DE
    JR Z,buf_new_publish
    CALL mm_page_alloc
    JR C,buf_new_failed
    LD (BF_DATA_PAGE),HL
    LD (ID_VALUE),HL
    LD HL,0
    LD (ID_VALUE+2),HL
    LD HL,(BF_CACHE+16)
    LD DE,0
    LD IX,BF_CACHE+12
    CALL id_dir_put
    JR C,buf_new_unlinked_page
    LD HL,(BF_CACHE+16)
    INC HL
    LD (BF_CACHE+16),HL
    JR buf_new_page_loop
buf_new_publish:
    ; Creation also clears reserved bytes in a recycled descriptor slot.
    CALL buf_map_desc
    EX DE,HL
    LD HL,BF_CACHE
    LD BC,32
    LDIR
    LD HL,(BF_DESC)
    LD (ID_VALUE),HL
    LD HL,(BF_DESC+2)
    LD (ID_VALUE+2),HL
    LD IX,BF_NAMESPACE
    CALL id_new
    RET NC
    JR buf_new_failed
buf_new_unlinked_page:
    PUSH AF
    LD HL,(BF_DATA_PAGE)
    CALL mm_page_free
    POP AF
buf_new_failed:
    LD (BF_ERRNO),A
    CALL buf_destroy_cache
    LD A,(BF_ERRNO)
    SCF
    RET
buf_capacity:
    LD A,MM_E_CAPACITY
    SCF
    RET
buf_overflow:
    LD A,MM_E_OVERFLOW
    SCF
    RET

; Destroy all pages described by BF_CACHE, then free BF_DESC. Does not
; touch the namespace link. Also used on an unpublished allocation failure.
buf_destroy_cache:
    LD A,(BF_CACHE+20)
    BIT 0,A
    JR Z,buf_destroy_pages
    LD HL,(BF_CACHE+12)
    LD DE,(BF_CACHE+14)
    CALL mm_small_free
    RET C
    JR buf_destroy_record
buf_destroy_pages:
    LD HL,(BF_CACHE+16)
    LD A,H
    OR L
    JR Z,buf_destroy_record
    DEC HL
    LD (BF_CACHE+16),HL
    LD DE,0
    LD IX,BF_CACHE+12
    CALL id_dir_get
    RET C
    LD (BF_DATA_PAGE),HL
    LD HL,(BF_CACHE+16)
    LD DE,0
    CALL id_dir_delete
    RET C
    LD HL,(BF_DATA_PAGE)
    CALL mm_page_free
    RET C
    JR buf_destroy_cache
buf_destroy_record:
    LD HL,(BF_DESC)
    LD DE,(BF_DESC+2)
    JP mm_small_free

buf_retain:
    LD (BF_ID),HL
    LD (BF_ID+2),DE
    PUSH IX
    CALL mm_get5
    PUSH HL
    CALL buf_retain_inner
    JP buf_return
buf_retain_inner:
    LD HL,(BF_ID)
    LD DE,(BF_ID+2)
    CALL buf_lookup
    RET C
    LD HL,(BF_CACHE)
    LD DE,(BF_CACHE+2)
    LD A,H
    AND L
    AND D
    AND E
    CP 255
    JP Z,buf_overflow
    INC HL
    LD A,H
    OR L
    JR NZ,buf_retain_store
    INC DE
buf_retain_store:
    LD (BF_CACHE),HL
    LD (BF_CACHE+2),DE
    CALL buf_write_desc
    XOR A
    RET
buf_release:
    LD (BF_ID),HL
    LD (BF_ID+2),DE
    PUSH IX
    CALL mm_get5
    PUSH HL
    CALL buf_release_inner
    JP buf_return
buf_release_inner:
    LD HL,(BF_ID)
    LD DE,(BF_ID+2)
    CALL buf_lookup
    RET C
    LD HL,(BF_CACHE)
    LD DE,(BF_CACHE+2)
    LD A,H
    OR L
    JR NZ,buf_release_low
    LD A,D
    OR E
    JR Z,buf_release_corrupt
    DEC DE
buf_release_low:
    DEC HL
    LD (BF_CACHE),HL
    LD (BF_CACHE+2),DE
    LD A,H
    OR L
    OR D
    OR E
    JR Z,buf_release_last
    CALL buf_write_desc
    XOR A
    RET
buf_release_last:
    CALL buf_destroy_cache
    RET C
    LD HL,(BF_ID)
    LD DE,(BF_ID+2)
    LD IX,BF_NAMESPACE
    JP id_remove
buf_release_corrupt:
    LD A,MM_E_CORRUPT
    SCF
    RET

buf_page:
    LD (BF_ID),HL
    LD (BF_ID+2),DE
    PUSH IX
    CALL mm_get5
    PUSH HL
    CALL buf_page_inner
    JP buf_return
buf_length:
    LD (BF_ID),HL
    LD (BF_ID+2),DE
    PUSH IX
    CALL mm_get5
    PUSH HL
    CALL buf_length_inner
    JP buf_return
buf_length_inner:
    LD HL,(BF_ID)
    LD DE,(BF_ID+2)
    CALL buf_lookup
    RET C
    LD HL,(BF_CACHE+4)
    LD DE,(BF_CACHE+6)
    XOR A
    RET
buf_page_inner:
    LD HL,(BF_ID)
    LD DE,(BF_ID+2)
    CALL buf_lookup
    RET C
    ; Require position < length; no byte exists at the end of a buffer.
    LD HL,(BF_POS)
    LD DE,(BF_CACHE+4)
    OR A
    SBC HL,DE
    LD HL,(BF_POS+2)
    LD DE,(BF_CACHE+6)
    SBC HL,DE
    JP NC,mm_range
    JR buf_locate_cached
buf_locate:
    CALL buf_read_desc
buf_locate_cached:
    LD A,(BF_CACHE+20)
    BIT 0,A
    JR Z,buf_locate_paged
    LD HL,(BF_CACHE+14)
    LD DE,(BF_POS)
    ADD HL,DE
    EX DE,HL
    LD HL,(BF_CACHE+12)
    XOR A
    RET
buf_locate_paged:
    LD HL,(BF_POS)
    LD A,H
    AND 15
    LD H,A
    LD (BF_OFFSET),HL
    LD HL,(BF_POS)
    LD DE,(BF_POS+2)
    ; The page index is the unsigned position divided by 4096. Drop its
    ; low byte first, then shift the remaining 24 bits four places.
    LD L,H
    LD H,E
    LD E,D
    LD D,0
    LD B,4
buf_locate_shift:
    SRL E
    RR H
    RR L
    DJNZ buf_locate_shift
    LD IX,BF_CACHE+12
    CALL id_dir_get
    RET C
    LD DE,(BF_OFFSET)
    XOR A
    RET

; Range BF_POS .. BF_POS+BF_COUNT must lie within BF_CACHE.length.
; Zero-length transfers allow position == length, but still validate IDs.
buf_range:
    LD HL,(BF_POS)
    LD DE,(BF_COUNT)
    ADD HL,DE
    PUSH HL
    LD HL,(BF_POS+2)
    LD DE,(BF_COUNT+2)
    ADC HL,DE
    POP DE
    JP C,mm_range
    PUSH HL
    EX DE,HL
    LD DE,(BF_CACHE+4)
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    POP HL
    LD DE,(BF_CACHE+6)
    SBC HL,DE
    JR C,buf_range_ok
    LD A,H
    OR L
    OR B
    OR C
    JP NZ,mm_range
buf_range_ok:
    XOR A
    RET

buf_copy:
    XOR A
    JR buf_transfer
buf_fill:
    LD A,1
    JR buf_transfer
; Same ranges as copy. Compare bytes in forward order, return A=FF/0/1
; (source less/equal/greater), NC. Error codes are distinguished by carry.
buf_compare:
    LD A,2
buf_transfer:
    LD (BF_MODE),A
    PUSH IX
    CALL mm_get5
    PUSH HL
    IN A,(0x8C)
    LD L,A
    IN A,(0x8D)
    LD H,A
    PUSH HL
    IN A,(0x8E)
    LD L,A
    IN A,(0x8F)
    LD H,A
    PUSH HL
    CALL buf_transfer_inner
    EX AF,AF'
    EXX
    POP HL
    LD A,L
    OUT (0x8E),A
    LD A,H
    OUT (0x8F),A
    POP HL
    LD A,L
    OUT (0x8C),A
    LD A,H
    OUT (0x8D),A
    EXX
    EX AF,AF'
    JP buf_return
buf_transfer_inner:
    XOR A
    LD (BF_BACKWARD),A
    LD HL,BF_COUNT
    LD DE,BF_LEFT
    LD BC,4
    LDIR
    LD HL,BF_DST_POS
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,BF_DST_POS
    LD DE,BF_WORK_DST
    LD BC,4
    LDIR
    LD HL,(BF_DST_ID)
    LD DE,(BF_DST_ID+2)
    CALL buf_lookup
    RET C
    CALL buf_range
    RET C
    LD HL,BF_DESC
    LD DE,BF_DST_DESC
    LD BC,4
    LDIR
    LD A,(BF_MODE)
    CP 1
    JP Z,buf_transfer_loop
    LD HL,BF_SRC_POS
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,BF_SRC_POS
    LD DE,BF_WORK_SRC
    LD BC,4
    LDIR
    LD HL,(BF_SRC_ID)
    LD DE,(BF_SRC_ID+2)
    CALL buf_lookup
    RET C
    CALL buf_range
    RET C
    LD HL,BF_DESC
    LD DE,BF_SRC_DESC
    LD BC,4
    LDIR
    LD A,(BF_MODE)
    CP 2
    JR Z,buf_transfer_loop
    LD HL,(BF_SRC_ID)
    LD DE,(BF_DST_ID)
    OR A
    SBC HL,DE
    JR NZ,buf_transfer_loop
    LD HL,(BF_SRC_ID+2)
    LD DE,(BF_DST_ID+2)
    OR A
    SBC HL,DE
    JR NZ,buf_transfer_loop
    LD HL,(BF_SRC_POS)
    LD DE,(BF_DST_POS)
    OR A
    SBC HL,DE
    LD HL,(BF_SRC_POS+2)
    LD DE,(BF_DST_POS+2)
    SBC HL,DE
    JR NC,buf_transfer_loop
    LD A,1
    LD (BF_BACKWARD),A
    ; Use exclusive end positions when copying backwards.
    LD HL,BF_WORK_SRC
    CALL buf_add_count
    LD HL,BF_WORK_DST
    CALL buf_add_count
buf_transfer_loop:
    LD HL,(BF_LEFT)
    LD DE,(BF_LEFT+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,4096
    LD (BF_CHUNK),HL
    LD A,(BF_MODE)
    CP 1
    JR Z,buf_transfer_dest
    LD HL,BF_SRC_DESC
    LD DE,BF_DESC
    LD BC,4
    LDIR
    LD HL,BF_WORK_SRC
    CALL buf_transfer_pos
    CALL buf_locate
    RET C
    LD (BF_SRC_PAGE),HL
    LD (BF_SRC_OFFSET),DE
    CALL buf_limit_chunk
buf_transfer_dest:
    LD HL,BF_DST_DESC
    LD DE,BF_DESC
    LD BC,4
    LDIR
    LD HL,BF_WORK_DST
    CALL buf_transfer_pos
    CALL buf_locate
    RET C
    LD (BF_DST_PAGE),HL
    LD (BF_DST_OFFSET),DE
    CALL buf_limit_chunk
    LD HL,(BF_LEFT+2)
    LD A,H
    OR L
    JR NZ,buf_transfer_bytes
    LD DE,(BF_LEFT)
    CALL buf_chunk_min
buf_transfer_bytes:
    LD A,(BF_MODE)
    CP 1
    JR Z,buf_transfer_map_dest
    LD HL,(BF_SRC_PAGE)
    LD A,L
    OUT (0x8C),A
    LD A,H
    OUT (0x8D),A
buf_transfer_map_dest:
    LD HL,(BF_DST_PAGE)
    LD A,L
    OUT (0x8E),A
    LD A,H
    OUT (0x8F),A
    LD HL,(BF_DST_OFFSET)
    LD DE,0x7000
    ADD HL,DE
    EX DE,HL
    LD HL,(BF_SRC_OFFSET)
    LD BC,0x6000
    ADD HL,BC
    LD BC,(BF_CHUNK)
    LD A,(BF_MODE)
    CP 1
    JR Z,buf_fill_bytes
    CP 2
    JR Z,buf_compare_bytes
    LD A,(BF_BACKWARD)
    OR A
    JR NZ,buf_copy_backward
    LDIR
    JR buf_transfer_advance
buf_copy_backward:
    LDDR
    JR buf_transfer_advance
buf_fill_bytes:
    EX DE,HL
    LD A,(BF_FILL)
    LD (HL),A
    DEC BC
    LD A,B
    OR C
    JR Z,buf_transfer_advance
    LD D,H
    LD E,L
    INC DE
    LDIR
    JR buf_transfer_advance
buf_compare_bytes:
    LD A,(DE)
    CP (HL)
    JR C,buf_compare_greater
    JR NZ,buf_compare_less
    INC HL
    INC DE
    DEC BC
    LD A,B
    OR C
    JR NZ,buf_compare_bytes
    JR buf_transfer_advance
buf_compare_greater:
    LD A,1
    OR A
    RET
buf_compare_less:
    LD A,255
    OR A
    RET
buf_transfer_advance:
    LD HL,(BF_LEFT)
    LD DE,(BF_CHUNK)
    OR A
    SBC HL,DE
    LD (BF_LEFT),HL
    LD HL,(BF_LEFT+2)
    LD DE,0
    SBC HL,DE
    LD (BF_LEFT+2),HL
    LD HL,BF_WORK_SRC
    CALL buf_step
    LD HL,BF_WORK_DST
    CALL buf_step
    JP buf_transfer_loop

; HL -> position: copy to BF_POS; backwards uses exclusive_end-1.
buf_transfer_pos:
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD A,(BF_BACKWARD)
    OR A
    RET Z
    LD HL,(BF_POS)
    LD A,H
    OR L
    DEC HL
    LD (BF_POS),HL
    RET NZ
    LD HL,(BF_POS+2)
    DEC HL
    LD (BF_POS+2),HL
    RET
buf_limit_chunk:
    LD A,(BF_BACKWARD)
    OR A
    JR NZ,buf_limit_back
    LD HL,4096
    OR A
    SBC HL,DE
    EX DE,HL
    JR buf_chunk_min
buf_limit_back:
    INC DE
buf_chunk_min:
    LD HL,(BF_CHUNK)
    OR A
    SBC HL,DE
    RET C
    LD (BF_CHUNK),DE
    RET

; Advance a resident u32 by the chunk, in the selected direction.
buf_step:
    PUSH HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    PUSH DE
    LD H,B
    LD L,C
    LD BC,(BF_CHUNK)
    LD A,(BF_BACKWARD)
    OR A
    JR NZ,buf_step_back
    ADD HL,BC
    POP DE
    JR NC,buf_step_store
    INC DE
    JR buf_step_store
buf_step_back:
    OR A
    SBC HL,BC
    POP DE
    JR NC,buf_step_store
    DEC DE
buf_step_store:
    LD B,H
    LD C,L
    POP HL
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    LD (HL),E
    INC HL
    LD (HL),D
    RET
buf_add_count:
    PUSH HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    PUSH DE
    LD H,B
    LD L,C
    LD BC,(BF_COUNT)
    ADD HL,BC
    LD B,H
    LD C,L
    POP HL
    LD DE,(BF_COUNT+2)
    ADC HL,DE
    EX DE,HL
    POP HL
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    LD (HL),E
    INC HL
    LD (HL),D
    RET
