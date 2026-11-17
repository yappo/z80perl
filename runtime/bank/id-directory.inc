; Adaptive radix-256 directory, zero to four levels, 1024-byte blocks.
; Depth four stores one full key and its target directly in the header.
; Root -> 16-byte header: child:4, common prefix:u32, start depth:u8. All absent
; physical pointers are FFFF:FFFF. Keys are DE:HL (32 bits), IX -> root:4.
; put additionally takes ID_VALUE = {page:u16, offset:u16}; it never replaces.
; get -> HL=page, DE=offset. delete removes the link, not its target object.
; Window 5 and IX/IY are preserved. Other registers/scratch are transient.
; Keys may be zero (buffer page indices); namespace APIs below reserve ID 0.

id_dir_init:
    PUSH HL
    PUSH DE
    PUSH BC
    CALL id_alloc_forget
    CALL id_temp_reset_namespace
    CALL id_cache_reset_namespace
    POP BC
    POP DE
    POP HL
    LD (IX+0),255
    LD (IX+1),255
    LD (IX+2),255
    LD (IX+3),255
    XOR A
    RET

id_dir_put:
    CALL id_cache_forget
    LD A,1
    JP id_enter
id_dir_delete:
    CALL id_alloc_forget
    CALL id_temp_flush
    RET C
    CALL id_cache_forget
    LD A,2
    JP id_enter
; Read-only lookup needs no rollback or prune path. Keep both index registers
; and window 5. Physical page and offset remain in registers while walking.
id_dir_get:
    LD (ID_KEY),HL
    LD (ID_KEY+2),DE
    PUSH IY
    CALL mm_get5
    PUSH HL
    CALL id_load_header
    JR NC,id_read_header_loaded
    LD B,A
    JR id_read_failure
id_read_header_loaded:
    CALL id_prefix_match
    JR NZ,id_read_absent
    PUSH HL
    POP IY
    LD A,(ID_START)
    LD B,A
    LD A,4
    SUB B
    LD B,A
    LD HL,(ID_BLOCK)
    LD DE,(ID_BLOCK+2)
    JR Z,id_read_complete
id_read_next:
    LD A,H
    AND L
    CP 255
    JR Z,id_read_absent
    CALL mm_map5
    PUSH BC
    LD A,(IY+0)
    DEC IY
    LD L,A
    LD H,0
    ADD HL,HL
    ADD HL,HL
    ADD HL,DE
    LD DE,MM_WINDOW
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD A,(HL)
    INC HL
    LD H,(HL)
    LD L,A
    EX DE,HL
    POP BC
    DJNZ id_read_next
    LD A,H
    AND L
    CP 255
    JR Z,id_read_absent
id_read_complete:
    EXX
    POP HL
    CALL mm_map5
    EXX
    POP IY
    XOR A
    RET
id_read_absent:
    LD B,MM_E_ABSENT
id_read_failure:
    POP HL
    CALL mm_map5
    POP IY
    LD A,B
    SCF
    RET

; The directory root stays four bytes in its owner; its physical target is
; now a small header. Prefix bytes above start depth are implicit edges.
id_header_view:
    LD HL,(ID_ROOT)
    CALL mm_map5
    LD HL,(ID_ROOT+2)
    LD DE,MM_WINDOW
    ADD HL,DE
    RET
id_load_header:
    LD L,(IX+0)
    LD H,(IX+1)
    LD E,(IX+2)
    LD D,(IX+3)
    LD (ID_ROOT),HL
    LD (ID_ROOT+2),DE
    LD A,H
    AND L
    CP 255
    JR Z,id_header_absent
    CALL id_header_view
    LD DE,ID_BLOCK
    LD BC,4
    LDIR
    LD DE,ID_PREFIX
    LD BC,4
    LDIR
    LD A,(HL)
    CP 5
    JR NC,id_header_corrupt
    LD (ID_START),A
    XOR A
    RET
id_header_absent:
    LD A,MM_E_ABSENT
    SCF
    RET
id_header_corrupt:
    LD A,MM_E_CORRUPT
    SCF
    RET
; Return Z when all implicit edges match, HL -> first explicit key byte.
id_prefix_match:
    LD HL,ID_KEY+3
    LD DE,ID_PREFIX+3
    LD A,(ID_START)
    OR A
    RET Z
    LD B,A
id_prefix_next:
    LD A,(DE)
    CP (HL)
    RET NZ
    DEC HL
    DEC DE
    DJNZ id_prefix_next
    XOR A
    RET
; Namespace = root:4, next_id:u32, live:u32 (12 bytes).
; next_id=0 means exhausted. Successful IDs are never reused.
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
id_new_record:
    LD L,(IX+4)
    LD H,(IX+5)
    LD E,(IX+6)
    LD D,(IX+7)
    LD (ID_KEY),HL
    LD (ID_KEY+2),DE
    LD A,H
    OR L
    OR D
    OR E
    JP Z,id_exhausted
    CALL id_temp_match
    JP NZ,id_alloc_insert
    CALL id_cache_forget
    CALL mm_get5
    PUSH HL
    CALL id_temp_slot
    LD A,(HL)
    INC HL
    AND (HL)
    DEC HL
    CP 255
    JR NZ,id_temp_exists
    EX DE,HL
    LD HL,ID_VALUE
    LD BC,4
    LDIR
    POP HL
    CALL mm_map5
    JP id_new_increment
id_temp_exists:
    POP HL
    CALL mm_map5
    LD A,MM_E_EXISTS
    SCF
    RET
id_new:
    LD L,(IX+4)
    LD H,(IX+5)
    LD E,(IX+6)
    LD D,(IX+7)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,id_exhausted
    LD (ID_KEY),HL
    LD (ID_KEY+2),DE
    CALL id_temp_match
    JR Z,id_new_current_leaf
    CALL id_temp_flush
    RET C
id_new_current_leaf:
    LD L,(IX+4)
    LD H,(IX+5)
    LD E,(IX+6)
    LD D,(IX+7)
    CALL id_dir_put
    RET C
    CALL id_temp_publish
    CALL id_alloc_publish
id_new_increment:
    INC (IX+4)
    JR NZ,id_new_count
    INC (IX+5)
    JR NZ,id_new_count
    INC (IX+6)
    JR NZ,id_new_count
    INC (IX+7)
    ; An exhausted namespace cannot reuse its newest leaf. Forget its view
    ; while the last entry is still live; normal deletion then prunes it.
    CALL Z,id_temp_flush
id_new_count:
    INC (IX+8)
    JR NZ,id_new_result
    INC (IX+9)
    JR NZ,id_new_result
    INC (IX+10)
    JR NZ,id_new_result
    INC (IX+11)
id_new_result:
    CALL id_cache_publish_known
    LD HL,(ID_KEY)
    LD DE,(ID_KEY+2)
    XOR A
    RET
id_exhausted:
    LD A,MM_E_ID_EXHAUSTED
    SCF
    RET
id_get:
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,id_cached_get
    LD A,MM_E_ABSENT
    SCF
    RET
id_remove:
    LD A,H
    OR L
    OR D
    OR E
    JP Z,id_remove_absent
    LD (ID_KEY),HL
    LD (ID_KEY+2),DE
    CALL id_temp_match
    JR NZ,id_remove_directory
    LD A,(IX+9)
    OR (IX+10)
    OR (IX+11)
    JR NZ,id_remove_temp
    LD A,(IX+8)
    ; Keep the current SV allocation leaf while future IDs can reuse it.
    ; Exhausted namespaces already flush this cache in id_new_increment.
    CP 2
    JR C,id_remove_directory
id_remove_temp:
    CALL id_cache_forget
    CALL mm_get5
    PUSH HL
    CALL id_temp_slot
    LD A,(HL)
    INC HL
    AND (HL)
    DEC HL
    CP 255
    JR Z,id_temp_absent
    LD (HL),255
    INC HL
    LD (HL),255
    INC HL
    LD (HL),255
    INC HL
    LD (HL),255
    POP HL
    CALL mm_map5
    JR id_remove_count
id_temp_absent:
    POP HL
    CALL mm_map5
    LD A,MM_E_ABSENT
    SCF
    RET
id_remove_directory:
    LD HL,(ID_KEY)
    LD DE,(ID_KEY+2)
    CALL id_dir_delete
    RET C
    LD A,(IX+9)
    OR (IX+10)
    OR (IX+11)
    JR NZ,id_remove_count
    LD A,(IX+8)
    CP 2
    JR NZ,id_remove_count
    CALL id_temp_namespace
    JR Z,id_remove_count
    CALL id_compact_single
    RET C
id_remove_count:
    LD L,(IX+8)
    LD H,(IX+9)
    LD A,H
    OR L
    DEC HL
    LD (IX+8),L
    LD (IX+9),H
    JR NZ,id_remove_done
    LD L,(IX+10)
    LD H,(IX+11)
    DEC HL
    LD (IX+10),L
    LD (IX+11),H
id_remove_done:
    XOR A
    RET
id_remove_absent:
    LD A,MM_E_ABSENT
    SCF
    RET

; B8: direct-mapped namespace identity -> physical position. The table is
; Z80 RAM, not a host/device cache. Live records do not move. Directory put,
; delete and namespace/power initialization invalidate entries. Raw directory
; reads (including ephemeral buffer page roots) are intentionally not cached.
ID_CACHE EQU 0xF100
ID_CACHE_BYTES EQU 1024
ID_CACHE_LIVE EQU 0xF52C
; Successful publication already proves the identity and physical target.
; Keep that result instead of walking the same tree at the first view.
id_cache_publish_known:
    PUSH IY
    CALL id_cache_slot
    LD A,B
    AND 0xF0
    CP 0xE0
    JR NZ,id_cache_publish_done
    LD A,1
    LD (ID_CACHE_LIVE),A
    LD (IY+0),C
    LD (IY+1),B
    PUSH IY
    POP DE
    INC DE
    INC DE
    LD HL,ID_KEY
    LD BC,8
    LDIR
id_cache_publish_done:
    POP IY
    RET
; Only permanent E-window roots can have cached entries. Invalidate this
; namespace, preserving other live namespaces and switched-window roots.
id_cache_reset_namespace:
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
    RET
; ID_KEY and IX namespace -> IY entry. Entries are 16 bytes:
; namespace:u16, ID:u32, page:u16, offset:u16, reserved:6.
id_cache_slot:
    PUSH IX
    POP BC
    LD A,(ID_KEY)
    XOR C
    AND 63
    LD L,A
    LD H,0
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD DE,ID_CACHE
    ADD HL,DE
    PUSH HL
    POP IY
    RET
id_cache_forget:
    PUSH HL
    PUSH DE
    PUSH IY
    LD (ID_KEY),HL
    LD (ID_KEY+2),DE
    CALL id_cache_slot
    LD (IY+0),0
    LD (IY+1),0
    POP IY
    POP DE
    POP HL
    RET
id_cached_get:
    PUSH IX
    POP BC
    LD A,B
    AND 0xF0
    CP 0xE0
    JP NZ,id_dir_get
    ; Keep the low ID on the stack instead of round-tripping ID_KEY.
    ; DE keeps the original high ID throughout.
    PUSH HL
    ; Read contiguous fields through HL.
    LD A,L
    XOR C
    AND 63
    RRCA
    RRCA
    RRCA
    RRCA
    LD L,A
    AND 3
    ADD A,0xF1
    LD H,A
    LD A,L
    AND 0xF0
    LD L,A
    LD A,(HL)
    CP C
    JR NZ,id_cache_miss_ns
    INC HL
    LD A,(HL)
    CP B
    JR NZ,id_cache_miss_ns
    INC HL
    POP BC
    LD A,(HL)
    CP C
    JR NZ,id_cache_plain_miss
    INC HL
    LD A,(HL)
    CP B
    JR NZ,id_cache_plain_miss
    INC HL
    LD A,(HL)
    CP E
    JR NZ,id_cache_plain_miss
    INC HL
    LD A,(HL)
    CP D
    JR NZ,id_cache_plain_miss
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD H,B
    LD L,C
    XOR A
    RET
id_cache_miss_ns:
    POP BC
id_cache_plain_miss:
    PUSH IY
    LD A,L
    AND 0xF0
    LD L,A
    PUSH HL
    POP IY
    LD L,C
    LD H,B
id_cache_miss:
    CALL id_dir_get
    JR C,id_cache_return
    LD A,1
    LD (ID_CACHE_LIVE),A
    PUSH HL
    PUSH DE
    LD (IY+6),L
    LD (IY+7),H
    LD (IY+8),E
    LD (IY+9),D
    PUSH IX
    POP BC
    LD (IY+0),C
    LD (IY+1),B
    PUSH IY
    POP DE
    INC DE
    INC DE
    LD HL,ID_KEY
    LD BC,4
    LDIR
    POP DE
    POP HL
    XOR A
id_cache_return:
    POP IY
    RET
id_cache_uncached:
    POP IY
    LD HL,(ID_KEY)
    LD DE,(ID_KEY+2)
    JP id_dir_get

; The SV namespace owns its radix tree. Keep at most its newest leaf, even
; when temporarily empty, while another SV is alive. A new high-24-bit ID
; range flushes the previous leaf; deleting the last SV flushes it too.
; This prevents repeated metadata allocation/pruning for temporary scalars.
; Physical tree layout and non-reused u32 identities are unchanged.
ID_TEMP_PAGE EQU 0xF500
ID_TEMP_OFFSET EQU 0xF502
ID_TEMP_PREFIX EQU 0xF504
ID_TEMP_VALID EQU 0xF507
id_temp_namespace:
    PUSH IX
    POP BC
    LD A,B
    CP 0xE1
    RET NZ
    LD A,C
    CP 0x40
    RET
id_temp_reset_namespace:
    CALL id_temp_namespace
    RET NZ
    XOR A
    LD (ID_TEMP_VALID),A
    RET
id_temp_match:
    CALL id_temp_namespace
    RET NZ
    LD A,(ID_TEMP_VALID)
    OR A
    JR Z,id_temp_not_current
    LD A,(ID_TEMP_PREFIX)
    LD B,A
    LD A,(ID_KEY+1)
    CP B
    RET NZ
    LD A,(ID_TEMP_PREFIX+1)
    LD B,A
    LD A,(ID_KEY+2)
    CP B
    RET NZ
    LD A,(ID_TEMP_PREFIX+2)
    LD B,A
    LD A,(ID_KEY+3)
    CP B
    RET
id_temp_not_current:
    LD A,1
    OR A
    RET
id_temp_publish:
    LD A,(ID_START)
    CP 4
    RET Z
    CALL id_temp_namespace
    RET NZ
    LD HL,ID_PATH+18
    LD DE,ID_TEMP_PAGE
    LD BC,4
    LDIR
    LD HL,ID_KEY+1
    LD DE,ID_TEMP_PREFIX
    LD BC,3
    LDIR
    LD A,1
    LD (ID_TEMP_VALID),A
    RET
id_temp_slot:
    LD HL,(ID_TEMP_PAGE)
    CALL mm_map5
    LD A,(ID_KEY)
    LD L,A
    LD H,0
    ADD HL,HL
    ADD HL,HL
    LD DE,(ID_TEMP_OFFSET)
    ADD HL,DE
    LD DE,MM_WINDOW
    ADD HL,DE
    RET
; Preserve the caller's key registers. Mode3 prunes only an empty leaf and
; its empty ancestors, and never removes a live entry at the selected key.
id_temp_flush:
    CALL id_temp_namespace
    JR NZ,id_temp_flush_none
    LD A,(ID_TEMP_VALID)
    OR A
    JR Z,id_temp_flush_none
    PUSH HL
    PUSH DE
    XOR A
    LD (ID_TEMP_VALID),A
    LD HL,(ID_TEMP_PREFIX)
    LD E,H
    LD H,L
    LD L,255
    LD A,(ID_TEMP_PREFIX+2)
    LD D,A
    LD A,3
    CALL id_enter
    POP DE
    POP HL
    RET NC
    CP MM_E_ABSENT
    RET NZ
id_temp_flush_none:
    XOR A
    RET

; Private work only: no saved CPU address into a switched data page.
ID_ROOT EQU 0xF508
ID_START EQU 0xF50C
ID_NEW_HEADER EQU 0xF50D
ID_GROW_COUNT EQU 0xF50E
ID_OLD_START EQU 0xF50F
ID_PREFIX EQU 0xF510
ID_OLD_CHILD EQU 0xF514
ID_GROWN EQU 0xF530
ID_DESIRED_START EQU 0xF524
ID_GROW_DEPTH EQU 0xF525
ID_SHRINK_KEY EQU 0xF526
ID_SHRINK_FOUND EQU 0xF527
ID_SHRINK_CHILD EQU 0xF528
