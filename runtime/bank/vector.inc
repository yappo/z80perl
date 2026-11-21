; B4 growable fixed-width record vectors. Every count/index is u32.
; Only the first 16 descriptor bytes are read/written during operations;
; reserved bytes stay zero from record creation. Only elements below length
; are initialized; spare capacity is not readable until resize clears it.
; Descriptor (32): length:u32, capacity:u32, buffer_id:u32, width:u16,
; flags:u16, reserved:16. Width is a power of two in 1..64, so an element
; never crosses a page boundary. A vector owns its byte buffer, not the
; language references stored inside it; the caller manages those children.
; new(BC=width) -> DE:HL=id. resize(DE:HL=id, VC_COUNT=u32).
; get/read/write(DE:HL=id, VC_INDEX=u32), delete(DE:HL=id).
; get returns HL=view in window D and BC=width. read/write use VC_ITEM.
; Views expire at the next mapping of window D. IX/IY and window 5 preserved.

VC_NAMESPACE EQU 0xE1A0
VC_CACHE EQU 0xE1C0
VC_INDEX EQU 0xE1E0
VC_COUNT EQU 0xE1E4
VC_ID EQU 0xE1E8
VC_OLD_BUFFER EQU 0xE1EC
VC_NEW_BUFFER EQU 0xE1F0
VC_NEW_CAP EQU 0xE1F4
VC_BYTES EQU 0xE1F8
VC_WIDTH EQU 0xE1FC
VC_ERRNO EQU 0xE1FE
VC_TEMP EQU 0xE200
; Location of the vector descriptor corresponding to the current VC_CACHE.
; Only private continuations directly following vec_load/vec_resize use it.
VC_LOADED_PAGE EQU 0xE202
VC_LOADED_VIEW EQU 0xE204
VC_ITEM EQU 0xE240

vec_init:
    PUSH IX
    LD IX,VC_NAMESPACE
    LD HL,32
    CALL record_init
    POP IX
    RET
vec_load:
    PUSH IX
    LD IX,VC_NAMESPACE
    CALL mm_get5
    PUSH HL
    LD HL,(VC_ID)
    LD DE,(VC_ID+2)
    CALL id_cached_get
    JR C,vec_load_restore
    LD (VC_LOADED_PAGE),HL
    CALL mm_map5
    LD HL,MM_WINDOW
    ADD HL,DE
    LD (VC_LOADED_VIEW),HL
    LD DE,VC_CACHE
    LD BC,16
    LDIR
    XOR A
vec_load_restore:
    EX AF,AF'
    POP HL
    CALL mm_map5
    EX AF,AF'
    POP IX
    RET
; Public save can follow a different vector access or initialization.
vec_save:
    CALL vec_invalidate_stack_views
    PUSH IX
    LD IX,VC_NAMESPACE
    CALL mm_get5
    PUSH HL
    LD HL,(VC_ID)
    LD DE,(VC_ID+2)
    CALL record_view5
    JR C,vec_load_restore
    EX DE,HL
    JR vec_save_copy
; Inside resize/append the live vector owns this descriptor. Buffer
; operations can remap window 5, but cannot replace or delete the vector.
vec_save_loaded:
    CALL vec_invalidate_stack_views
    PUSH IX
    CALL mm_get5
    PUSH HL
    LD HL,(VC_LOADED_PAGE)
    CALL mm_map5
    LD DE,(VC_LOADED_VIEW)
vec_save_copy:
    LD HL,VC_CACHE
    LD BC,16
    LDIR
    XOR A
    JR vec_load_restore
vec_invalidate_stack_views:
    ; Any generic mutation of this vector expires the execution's view.
    LD A,(0xE4B9)
    OR A
    JR Z,vec_save_ready
    LD HL,(VC_ID)
    LD DE,(0xC604)
    OR A
    SBC HL,DE
    JR NZ,vec_save_ready
    LD HL,(VC_ID+2)
    LD DE,(0xC606)
    OR A
    SBC HL,DE
    JR NZ,vec_save_ready
    XOR A
    LD (0xC600),A
vec_save_ready:
    LD A,(0xE4BA)
    OR A
    RET Z
    LD HL,(VC_ID)
    LD DE,(0xC804)
    OR A
    SBC HL,DE
    RET NZ
    LD HL,(VC_ID+2)
    LD DE,(0xC806)
    OR A
    SBC HL,DE
    RET NZ
    XOR A
    LD (0xC800),A
    RET
vec_stack_new:
    CALL vec_new
    RET C
    LD A,1
    LD (VC_CACHE+14),A
    CALL vec_save
    RET C
    JP vec_result
vec_new:
    LD A,B
    OR A
    JP NZ,mm_range
    LD A,C
    OR A
    JP Z,mm_range
    CP 65
    JP NC,mm_range
    DEC A
    AND C
    JP NZ,mm_range
    LD (VC_WIDTH),BC
    PUSH IX
    LD IX,VC_NAMESPACE
    CALL record_new
    POP IX
    RET C
    LD (VC_ID),HL
    LD (VC_ID+2),DE
    ; The new record is fully zeroed and has not been exposed to a caller.
    ; Initialize its width directly, then publish the usual scratch cache.
    CALL mm_get5
    PUSH HL
    LD HL,(RC_DESC)
    CALL mm_map5
    LD HL,(RC_DESC+2)
    LD DE,MM_WINDOW+12
    ADD HL,DE
    LD DE,(VC_WIDTH)
    LD (HL),E
    INC HL
    LD (HL),D
    LD HL,(RC_DESC+2)
    LD DE,MM_WINDOW
    ADD HL,DE
    LD DE,VC_CACHE
    LD BC,16
    LDIR
    POP HL
    CALL mm_map5
vec_result:
    LD HL,(VC_ID)
    LD DE,(VC_ID+2)
    XOR A
    RET
vec_delete:
    LD (VC_ID),HL
    LD (VC_ID+2),DE
    CALL vec_load
    RET C
    LD HL,(VC_CACHE+8)
    LD DE,(VC_CACHE+10)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,vec_delete_record
    CALL buf_release
    RET C
vec_delete_record:
    CALL hx_vector_delete
    RET C
    PUSH IX
    LD IX,VC_NAMESPACE
    LD HL,(VC_ID)
    LD DE,(VC_ID+2)
    CALL record_delete
    POP IX
    RET
vec_length:
    LD (VC_ID),HL
    LD (VC_ID+2),DE
    CALL vec_load
    RET C
    LD HL,(VC_CACHE)
    LD DE,(VC_CACHE+2)
    XOR A
    RET
; DE:HL count -> DE:HL bytes, checked u32 multiplication by width.
vec_bytes:
    LD A,(VC_CACHE+12)
vec_bytes_loop:
    CP 1
    RET Z
    SRL A
    ADD HL,HL
    RL E
    RL D
    JP C,buf_overflow
    JR vec_bytes_loop
vec_get:
    LD (VC_ID),HL
    LD (VC_ID+2),DE
    CALL vec_load
    RET C
; Private continuation: VC_CACHE belongs to VC_ID, freshly loaded or updated
; by vec_resize. No subsequent allocation, release, callback or other vector
; access may intervene before the caller consumes it.
vec_get_loaded:
    LD HL,(VC_INDEX)
    LD DE,(VC_CACHE)
    OR A
    SBC HL,DE
    LD HL,(VC_INDEX+2)
    LD DE,(VC_CACHE+2)
    SBC HL,DE
    JP NC,mm_range
    LD HL,(VC_INDEX)
    LD DE,(VC_INDEX+2)
    CALL vec_bytes
    RET C
    LD (BF_POS),HL
    LD (BF_POS+2),DE
    LD HL,(VC_CACHE+8)
    LD DE,(VC_CACHE+10)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    LD BC,(VC_CACHE+12)
    XOR A
    RET
vec_read:
    CALL vec_get
    JR vec_read_copy
vec_read_loaded:
    CALL vec_get_loaded
vec_read_copy:
    RET C
    LD DE,VC_ITEM
    LDIR
    XOR A
    RET
; Return a contiguous run starting at VC_INDEX: HL=view, BC=elements,
; DE=element width. The run ends at the page or vector boundary.
vec_chunk:
    CALL vec_get
    RET C
    PUSH HL
    LD A,H
    AND 15
    LD H,A
    EX DE,HL
    LD HL,4096
    OR A
    SBC HL,DE
    LD A,(VC_CACHE+12)
vec_chunk_divide:
    CP 1
    JR Z,vec_chunk_page_count
    SRL A
    SRL H
    RR L
    JR vec_chunk_divide
vec_chunk_page_count:
    LD (VC_TEMP),HL
    LD HL,(VC_CACHE)
    LD DE,(VC_INDEX)
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,(VC_CACHE+2)
    LD DE,(VC_INDEX+2)
    SBC HL,DE
    LD A,H
    OR L
    JR NZ,vec_chunk_full
    LD HL,(VC_TEMP)
    OR A
    SBC HL,BC
    JR NC,vec_chunk_ready
vec_chunk_full:
    LD BC,(VC_TEMP)
vec_chunk_ready:
    POP HL
    LD DE,(VC_CACHE+12)
    XOR A
    RET
vec_write:
    CALL vec_get
    JR vec_write_copy
; Same lifetime and index/byte bounds as vec_read_loaded.
vec_write_loaded:
    CALL vec_get_loaded
vec_write_copy:
    RET C
    EX DE,HL
    LD HL,VC_ITEM
    LDIR
    XOR A
    RET

vec_resize:
    LD (VC_ID),HL
    LD (VC_ID+2),DE
    CALL vec_load
    RET C
; VC_CACHE and its physical descriptor must still belong to this vector.
vec_resize_loaded:
    ; Is requested length greater than the existing capacity?
    LD HL,(VC_COUNT)
    LD DE,(VC_CACHE+4)
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,(VC_COUNT+2)
    LD DE,(VC_CACHE+6)
    SBC HL,DE
    JP C,vec_resize_within
    LD A,H
    OR L
    OR B
    OR C
    JP Z,vec_resize_within
    LD HL,(VC_CACHE+4)
    LD DE,(VC_CACHE+6)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,vec_grow_compare
    LD HL,16
    ; Private value/parser stacks reserve full data pages, never small slots.
    LD A,(VC_CACHE+14)
    BIT 0,A
    JR Z,vec_grow_compare
    LD HL,4096
    LD A,(VC_CACHE+12)
vec_stack_capacity:
    CP 1
    JR Z,vec_grow_compare
    SRL A
    SRL H
    RR L
    JR vec_stack_capacity
vec_grow_compare:
    LD (VC_NEW_CAP),HL
    LD (VC_NEW_CAP+2),DE
    LD BC,(VC_COUNT)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(VC_COUNT+2)
    SBC HL,BC
    JR NC,vec_grow_alloc
    LD HL,(VC_NEW_CAP)
    LD DE,(VC_NEW_CAP+2)
    ADD HL,HL
    RL E
    RL D
    JP C,buf_overflow
    JR vec_grow_compare
vec_grow_alloc:
    LD HL,(VC_NEW_CAP)
    LD DE,(VC_NEW_CAP+2)
    CALL vec_bytes
    RET C
    LD (VC_BYTES),HL
    LD (VC_BYTES+2),DE
    CALL buf_new
    RET C
    LD (VC_NEW_BUFFER),HL
    LD (VC_NEW_BUFFER+2),DE
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    LD HL,0
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    XOR A
    LD (BF_FILL),A
    ; Initialize only the requested live range. Capacity is private.
    LD HL,(VC_COUNT)
    LD DE,(VC_COUNT+2)
    CALL vec_bytes
    JP C,vec_grow_failed
    LD (BF_COUNT),HL
    LD (BF_COUNT+2),DE
    CALL buf_fill
    JP C,vec_grow_failed
    LD HL,(VC_CACHE+8)
    LD DE,(VC_CACHE+10)
    LD (VC_OLD_BUFFER),HL
    LD (VC_OLD_BUFFER+2),DE
    LD A,H
    OR L
    OR D
    OR E
    JR Z,vec_grow_publish
    LD (BF_SRC_ID),HL
    LD (BF_SRC_ID+2),DE
    LD HL,0
    LD (BF_SRC_POS),HL
    LD (BF_SRC_POS+2),HL
    LD HL,(VC_CACHE)
    LD DE,(VC_CACHE+2)
    CALL vec_bytes
    JP C,vec_grow_failed
    LD (BF_COUNT),HL
    LD (BF_COUNT+2),DE
    CALL buf_copy
    JR C,vec_grow_failed
vec_grow_publish:
    LD HL,VC_NEW_CAP
    LD DE,VC_CACHE+4
    LD BC,4
    LDIR
    LD HL,VC_NEW_BUFFER
    LD DE,VC_CACHE+8
    LD BC,4
    LDIR
    CALL vec_store_length
    JR C,vec_grow_failed
    LD HL,(VC_OLD_BUFFER)
    LD DE,(VC_OLD_BUFFER+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,vec_result
    CALL buf_release
    RET C
    JP vec_result
vec_grow_failed:
    LD (VC_ERRNO),A
    LD HL,(VC_NEW_BUFFER)
    LD DE,(VC_NEW_BUFFER+2)
    CALL buf_release
    LD A,(VC_ERRNO)
    SCF
    RET
vec_resize_within:
    ; Growing within capacity initializes the newly visible range, including
    ; dirty slots from an earlier truncation. A shrink publishes only length.
    LD HL,(VC_COUNT)
    LD DE,(VC_CACHE)
    OR A
    SBC HL,DE
    LD (VC_BYTES),HL
    LD HL,(VC_COUNT+2)
    LD DE,(VC_CACHE+2)
    SBC HL,DE
    JP C,vec_store_length
    LD (VC_BYTES+2),HL
    LD DE,(VC_BYTES)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,vec_store_length
    LD HL,(VC_CACHE)
    LD DE,(VC_CACHE+2)
    CALL vec_bytes
    RET C
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),DE
    LD HL,(VC_BYTES)
    LD DE,(VC_BYTES+2)
    CALL vec_bytes
    RET C
    LD (BF_COUNT),HL
    LD (BF_COUNT+2),DE
    LD HL,(VC_CACHE+8)
    LD DE,(VC_CACHE+10)
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    XOR A
    LD (BF_FILL),A
    CALL buf_fill
    RET C
vec_store_length:
    LD HL,VC_COUNT
    LD DE,VC_CACHE
    LD BC,4
    LDIR
    CALL vec_save_loaded
    RET C
    JP vec_result

; Append borrowed metadata in VC_ITEM to vector DE:HL. No child ownership.
vec_append:
    LD (VC_ID),HL
    LD (VC_ID+2),DE
    CALL vec_load
    RET C
    LD HL,(VC_CACHE)
    LD DE,(VC_CACHE+2)
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    INC HL
    LD A,H
    OR L
    JR NZ,vec_append_count
    INC DE
    LD A,D
    OR E
    JP Z,buf_overflow
vec_append_count:
    LD (VC_COUNT),HL
    LD (VC_COUNT+2),DE
    LD BC,(VC_CACHE+4)
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    EX DE,HL
    LD DE,(VC_CACHE+6)
    SBC HL,DE
    JR C,vec_append_room
    LD A,H
    OR L
    OR B
    OR C
    JR Z,vec_append_room
    CALL vec_resize_loaded
    RET C
vec_append_room:
    ; The index is the old length, so within-capacity append need not load
    ; the same descriptor again through resize/get. Write a whole element.
    LD HL,(VC_INDEX)
    LD DE,(VC_INDEX+2)
    CALL vec_bytes
    RET C
    LD (BF_POS),HL
    LD (BF_POS+2),DE
    LD HL,(VC_CACHE+8)
    LD DE,(VC_CACHE+10)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    EX DE,HL
    LD HL,VC_ITEM
    LD BC,(VC_CACHE+12)
    LDIR
    JP vec_store_length
