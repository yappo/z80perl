; Adaptive directory mutation and transactional allocation.
id_path_ptr:
    LD A,(ID_DEPTH)
    LD L,A
    LD H,0
    ADD HL,HL
    LD D,H
    LD E,L
    ADD HL,HL
    ADD HL,DE
    LD DE,ID_PATH
    ADD HL,DE
    RET

; Record block and selected slot in the current path, then map that slot.
id_slot:
    CALL id_path_ptr
    EX DE,HL
    LD HL,ID_BLOCK
    LD BC,4
    LDIR
    PUSH DE
    LD A,(ID_DEPTH)
    LD C,A
    LD A,3
    SUB C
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
    POP DE
    LD A,L
    LD (DE),A
    INC DE
    LD A,H
    LD (DE),A
    PUSH HL
    LD HL,(ID_BLOCK)
    CALL mm_map5
    POP HL
    LD DE,MM_WINDOW
    ADD HL,DE
    RET

; ID_LINK -> root or parent's selected slot. ID_DEPTH identifies child.
id_connect:
    LD A,(ID_DEPTH)
    LD B,A
    LD A,(ID_START)
    CP B
    JR NZ,id_connect_parent
    CALL id_header_view
    EX DE,HL
    JR id_connect_copy
id_connect_parent:
    LD A,B
    DEC A
    LD (ID_DEPTH),A
    CALL id_path_ptr
    LD E,(HL)
    INC HL
    LD D,(HL)
    PUSH HL
    EX DE,HL
    CALL mm_map5
    POP HL
    INC HL
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD HL,MM_WINDOW
    ADD HL,DE
    EX DE,HL
    LD HL,ID_DEPTH
    INC (HL)
id_connect_copy:
    LD HL,ID_LINK
    LD BC,4
    LDIR
    RET

id_enter:
    LD (ID_MODE),A
    LD (ID_KEY),HL
    LD (ID_KEY+2),DE
    CALL mm_get5
    PUSH HL
    XOR A
    LD (ID_NEW_HEADER),A
    LD (ID_GROW_COUNT),A
    LD A,4
    LD (ID_CREATED),A
    LD A,(ID_MODE)
    CP 1
    JR NZ,id_begin
    LD HL,(ID_VALUE)
    CALL mm_validate
    JP C,id_error
    LD HL,(ID_VALUE+2)
    LD DE,4096
    OR A
    SBC HL,DE
    JP NC,id_invalid
    LD HL,(ID_VALUE)
    CALL mm_bit
    AND (HL)
    JP Z,id_invalid
id_begin:
    CALL id_load_header
    JP NC,id_existing_header
    CP MM_E_ABSENT
    JP NZ,id_error
    LD A,(ID_MODE)
    CP 1
    JP NZ,id_absent
    LD HL,16
    CALL mm_small_alloc
    JP C,id_error
    LD (ID_ROOT),HL
    LD (ID_ROOT+2),DE
    CALL id_temp_namespace
    JP Z,id_begin_sv_header
    CALL mm_map5
    LD HL,MM_WINDOW
    ADD HL,DE
    ; A one-entry directory needs no 1024-byte table. The header stores
    ; the full key and the target directly at depth four. A second distinct
    ; key expands through the same transactional ancestor-growth path.
    EX DE,HL
    LD HL,ID_VALUE
    LD BC,4
    LDIR
    LD HL,ID_KEY
    LD BC,4
    LDIR
    LD A,4
    LD (DE),A
    LD (ID_START),A
    LD HL,ID_VALUE
    LD DE,ID_LINK
    LD BC,4
    LDIR
    LD A,1
    LD (ID_NEW_HEADER),A
    JP id_success
; SVs continually create and destroy temporary values. Start with their
; reusable leaf, so rollback does not leave new table capacity behind and
; repeated two-to-one transitions do not allocate the same table again.
id_begin_sv_header:
    CALL mm_map5
    LD HL,MM_WINDOW
    ADD HL,DE
    LD (HL),255
    INC HL
    LD (HL),255
    INC HL
    LD (HL),255
    INC HL
    LD (HL),255
    INC HL
    EX DE,HL
    LD HL,ID_KEY
    LD BC,4
    LDIR
    LD A,3
    LD (DE),A
    LD (ID_START),A
    LD HL,65535
    LD (ID_BLOCK),HL
    LD (ID_BLOCK+2),HL
    LD A,1
    LD (ID_NEW_HEADER),A
    JP id_begin_walk
id_existing_header:
    CALL id_prefix_match
    JR Z,id_matching_header
    LD A,(ID_MODE)
    CP 1
    JP NZ,id_absent
    CALL id_grow_header
    JP C,id_put_failed_header
    JR id_begin_walk
id_matching_header:
    LD A,(ID_START)
    CP 4
    JR NZ,id_begin_walk
    LD A,(ID_MODE)
    CP 1
    JP Z,id_exists
    CP 2
    JP Z,id_prune_header
    LD HL,ID_BLOCK
    LD DE,ID_LINK
    LD BC,4
    LDIR
    JP id_success
id_begin_walk:
    LD A,(ID_START)
    LD (ID_DEPTH),A
id_walk:
    LD HL,(ID_BLOCK)
    LD A,H
    AND L
    CP 255
    JR NZ,id_walk_present
    LD A,(ID_MODE)
    CP 1
    JP NZ,id_absent
    CALL id_alloc_block
    JP C,id_put_failed
    LD (ID_BLOCK),HL
    LD (ID_BLOCK+2),DE
    LD (ID_LINK),HL
    LD (ID_LINK+2),DE
    LD A,(ID_CREATED)
    CP 4
    JR NZ,id_new_known
    LD A,(ID_DEPTH)
    LD (ID_CREATED),A
id_new_known:
    CALL id_connect
id_walk_present:
    CALL id_slot
    LD DE,ID_LINK
    LD BC,4
    LDIR
    LD A,(ID_DEPTH)
    CP 3
    JR Z,id_leaf
    LD HL,ID_LINK
    LD DE,ID_BLOCK
    LD BC,4
    LDIR
    LD HL,ID_DEPTH
    INC (HL)
    JP id_walk
id_leaf:
    LD HL,(ID_LINK)
    LD A,H
    AND L
    CP 255
    LD B,A
    LD A,(ID_MODE)
    CP 1
    JR Z,id_insert_leaf
    LD A,(ID_MODE)
    CP 3
    JP Z,id_prune
    LD A,B
    CP 255
    JP Z,id_absent
    LD A,(ID_MODE)
    OR A
    JP Z,id_success
    CALL id_slot
    LD (HL),255
    INC HL
    LD (HL),255
    INC HL
    LD (HL),255
    INC HL
    LD (HL),255
    JP id_prune
id_insert_leaf:
    LD A,B
    CP 255
    JP NZ,id_exists
    CALL id_slot
    EX DE,HL
    LD HL,ID_VALUE
    LD BC,4
    LDIR
    LD HL,ID_VALUE
    LD DE,ID_LINK
    LD BC,4
    LDIR
    JP id_success

; Recover a path block. Return HL=page, DE=offset, also update ID_BLOCK.
id_path_block:
    CALL id_path_ptr
    LD DE,ID_BLOCK
    LD BC,4
    LDIR
    LD HL,(ID_BLOCK)
    LD DE,(ID_BLOCK+2)
    RET

; Reclaim empty blocks from leaf towards root after deletion.
id_prune:
    CALL id_path_block
    CALL mm_map5
    LD HL,MM_WINDOW
    ADD HL,DE
    LD B,0
id_empty_scan:
    LD A,(HL)
    INC HL
    AND (HL)
    CP 255
    JP NZ,id_shrink_root
    INC HL
    INC HL
    INC HL
    DJNZ id_empty_scan
    CALL id_release_block
    JP C,id_error
    LD A,(ID_DEPTH)
    LD B,A
    LD A,(ID_START)
    CP B
    JP Z,id_prune_header
    LD A,B
    DEC A
    LD (ID_DEPTH),A
    JR id_prune

id_release_block:
    LD HL,0xFFFF
    LD (ID_LINK),HL
    LD (ID_LINK+2),HL
    CALL id_connect
    CALL id_path_block
    JP mm_small_free

; Failed insertion rolls back only newly-created blocks, including root.
id_put_failed:
    LD (ID_ERRNO),A
    LD A,(ID_DEPTH)
    LD B,A
    LD A,(ID_START)
    CP B
    JR Z,id_rollback_done
    LD A,B
    DEC A
    LD (ID_DEPTH),A
id_rollback:
    LD A,(ID_CREATED)
    LD B,A
    LD A,(ID_DEPTH)
    CP B
    JR C,id_rollback_done
    CALL id_release_block
    LD A,(ID_DEPTH)
    LD B,A
    LD A,(ID_START)
    CP B
    JR Z,id_rollback_done
    LD A,B
    DEC A
    LD (ID_DEPTH),A
    JR id_rollback
id_rollback_done:
    CALL id_undo_growth
    LD A,(ID_NEW_HEADER)
    OR A
    CALL NZ,id_free_header
    LD A,(ID_ERRNO)
    JP id_error
id_put_failed_header:
    LD (ID_ERRNO),A
    JR id_rollback_done
id_exists:
    LD A,MM_E_EXISTS
    JR id_error
id_absent:
    LD A,MM_E_ABSENT
    JR id_error
id_invalid:
    LD A,MM_E_RANGE
id_error:
    LD B,A
    POP HL
    CALL mm_map5
    LD A,B
    SCF
    RET
id_success:
    LD A,(ID_NEW_HEADER)
    OR A
    JR Z,id_success_restore
    PUSH IX
    POP DE
    LD HL,ID_ROOT
    LD BC,4
    LDIR
id_success_restore:
    POP HL
    CALL mm_map5
    LD HL,(ID_LINK)
    LD DE,(ID_LINK+2)
    XOR A
    RET

id_prune_header:
    CALL id_free_header
    JP C,id_error
    LD (IX+0),255
    LD (IX+1),255
    LD (IX+2),255
    LD (IX+3),255
    XOR A
    LD (ID_NEW_HEADER),A
    JP id_success
id_free_header:
    LD HL,(ID_ROOT)
    LD DE,(ID_ROOT+2)
    JP mm_small_free

; Allocate an empty physical table without publishing it.
id_alloc_block:
    LD HL,1024
    CALL mm_small_alloc
    RET C
    PUSH HL
    PUSH DE
    CALL mm_map5
    LD HL,MM_WINDOW
    ADD HL,DE
    LD D,H
    LD E,L
    INC DE
    LD BC,1023
    LD (HL),255
    LDIR
    POP DE
    POP HL
    XOR A
    RET

; Grow from the old explicit depth toward the first differing prefix byte.
; New ancestors are recorded separately until insertion commits; failure
; restores the old header and frees exactly those ancestors.
id_grow_header:
    LD A,(ID_START)
    LD (ID_OLD_START),A
    LD (ID_GROW_DEPTH),A
    LD HL,ID_BLOCK
    LD DE,ID_OLD_CHILD
    LD BC,4
    LDIR
    LD HL,ID_KEY+3
    LD DE,ID_PREFIX+3
    LD C,0
id_grow_find:
    LD A,(DE)
    CP (HL)
    JR NZ,id_grow_target
    INC C
    DEC HL
    DEC DE
    JR id_grow_find
id_grow_target:
    LD A,C
    LD (ID_DESIRED_START),A
id_grow_next:
    CALL id_alloc_block
    RET C
    LD (ID_LINK),HL
    LD (ID_LINK+2),DE
    PUSH HL
    PUSH DE
    LD A,(ID_GROW_COUNT)
    ADD A,A
    ADD A,A
    LD L,A
    LD H,0
    LD DE,ID_GROWN
    ADD HL,DE
    EX DE,HL
    LD HL,ID_LINK
    LD BC,4
    LDIR
    LD HL,ID_GROW_COUNT
    INC (HL)
    LD HL,ID_GROW_DEPTH
    DEC (HL)
    LD A,(HL)
    LD B,A
    LD A,3
    SUB B
    LD L,A
    LD H,0
    LD DE,ID_PREFIX
    ADD HL,DE
    LD L,(HL)
    LD H,0
    ADD HL,HL
    ADD HL,HL
    POP DE
    ADD HL,DE
    PUSH HL
    LD HL,(ID_LINK)
    CALL mm_map5
    POP HL
    LD DE,MM_WINDOW
    ADD HL,DE
    EX DE,HL
    LD HL,ID_BLOCK
    LD BC,4
    LDIR
    POP HL
    LD (ID_BLOCK),HL
    LD DE,(ID_LINK+2)
    LD (ID_BLOCK+2),DE
    LD A,(ID_GROW_DEPTH)
    LD B,A
    LD A,(ID_DESIRED_START)
    CP B
    JR NZ,id_grow_next
    LD (ID_START),A
    CALL id_header_view
    EX DE,HL
    LD HL,ID_BLOCK
    LD BC,4
    LDIR
    INC DE
    INC DE
    INC DE
    INC DE
    LD A,(ID_START)
    LD (DE),A
    XOR A
    RET
id_undo_growth:
    LD A,(ID_GROW_COUNT)
    OR A
    RET Z
    CALL id_header_view
    EX DE,HL
    LD HL,ID_OLD_CHILD
    LD BC,4
    LDIR
    INC DE
    INC DE
    INC DE
    INC DE
    LD A,(ID_OLD_START)
    LD (DE),A
id_undo_growth_next:
    LD HL,ID_GROW_COUNT
    DEC (HL)
    LD A,(HL)
    ADD A,A
    ADD A,A
    LD L,A
    LD H,0
    LD DE,ID_GROWN
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    PUSH DE
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    POP HL
    CALL mm_small_free
    LD A,(ID_GROW_COUNT)
    OR A
    JR NZ,id_undo_growth_next
    RET


; Remove explicit ancestors which now contain only one branch. This does
; not move live targets or change IDs; it only restores implicit prefix bytes.
id_shrink_root:
    CALL id_load_header
    JP C,id_error
    LD A,(ID_START)
    CP 3
    JP NC,id_success
id_shrink_scan_begin:
    LD HL,(ID_BLOCK)
    CALL mm_map5
    LD HL,(ID_BLOCK+2)
    LD DE,MM_WINDOW
    ADD HL,DE
    XOR A
    LD (ID_SHRINK_FOUND),A
    LD B,0
    LD C,0
id_shrink_scan:
    LD A,(HL)
    INC HL
    AND (HL)
    DEC HL
    CP 255
    JR Z,id_shrink_scan_next
    LD A,(ID_SHRINK_FOUND)
    OR A
    JP NZ,id_success
    INC A
    LD (ID_SHRINK_FOUND),A
    LD A,C
    LD (ID_SHRINK_KEY),A
    PUSH HL
    PUSH BC
    LD DE,ID_SHRINK_CHILD
    LD BC,4
    LDIR
    POP BC
    POP HL
id_shrink_scan_next:
    INC HL
    INC HL
    INC HL
    INC HL
    INC C
    DJNZ id_shrink_scan
    LD A,(ID_SHRINK_FOUND)
    OR A
    JP Z,id_success
    LD A,(ID_START)
    LD B,A
    LD A,3
    SUB B
    LD L,A
    LD H,0
    LD DE,ID_PREFIX
    ADD HL,DE
    LD A,(ID_SHRINK_KEY)
    LD (HL),A
    CALL id_header_view
    EX DE,HL
    LD HL,ID_SHRINK_CHILD
    LD BC,4
    LDIR
    LD HL,ID_PREFIX
    LD BC,4
    LDIR
    LD A,(ID_START)
    INC A
    LD (DE),A
    LD HL,(ID_BLOCK)
    LD DE,(ID_BLOCK+2)
    CALL mm_small_free
    JP C,id_error
    JP id_shrink_root

; id_remove has proved the namespace will have exactly one live entry.
; Release its last table too. Raw buffer-page roots do not use namespace
; counters and keep the generic prune path until they become empty.
id_compact_single:
    CALL mm_get5
    PUSH HL
    CALL id_load_header
    JP C,id_error
    LD A,(ID_START)
    CP 4
    JP Z,id_success
    JP id_shrink_scan_begin
