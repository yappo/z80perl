; Sparse radix-256 directory, four levels, 1024-byte blocks. All absent
; physical pointers are FFFF:FFFF. Keys are DE:HL (32 bits), IX -> root:4.
; put additionally takes ID_VALUE = {page:u16, offset:u16}; it never replaces.
; get -> HL=page, DE=offset. delete removes the link, not its target object.
; Window 5 and IX/IY are preserved. Other registers/scratch are transient.
; Keys may be zero (buffer page indices); namespace APIs below reserve ID 0.

id_dir_init:
    LD (IX+0),255
    LD (IX+1),255
    LD (IX+2),255
    LD (IX+3),255
    XOR A
    RET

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
    OR A
    JR NZ,id_connect_parent
    PUSH IX
    POP DE
    JR id_connect_copy
id_connect_parent:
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

id_dir_put:
    LD A,1
    JR id_enter
id_dir_delete:
    LD A,2
    JR id_enter
; Read-only lookup needs no rollback or prune path. Keep both index registers
; and window 5. Physical page and offset remain in registers while walking.
id_dir_get:
    LD (ID_KEY),HL
    LD (ID_KEY+2),DE
    PUSH IY
    CALL mm_get5
    LD (ID_BLOCK),HL
    LD IY,ID_KEY+3
    LD L,(IX+0)
    LD H,(IX+1)
    LD E,(IX+2)
    LD D,(IX+3)
    LD B,4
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
    PUSH HL
    PUSH DE
    LD HL,(ID_BLOCK)
    CALL mm_map5
    POP DE
    POP HL
    POP IY
    XOR A
    RET
id_read_absent:
    LD HL,(ID_BLOCK)
    CALL mm_map5
    POP IY
    LD A,MM_E_ABSENT
    SCF
    RET
id_enter:
    LD (ID_MODE),A
    LD (ID_KEY),HL
    LD (ID_KEY+2),DE
    CALL mm_get5
    PUSH HL
    XOR A
    LD (ID_DEPTH),A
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
    LD L,(IX+0)
    LD H,(IX+1)
    LD (ID_BLOCK),HL
    LD L,(IX+2)
    LD H,(IX+3)
    LD (ID_BLOCK+2),HL
id_walk:
    LD HL,(ID_BLOCK)
    LD A,H
    AND L
    CP 255
    JR NZ,id_walk_present
    LD A,(ID_MODE)
    CP 1
    JP NZ,id_absent
    LD HL,1024
    CALL mm_small_alloc
    JP C,id_put_failed
    LD (ID_BLOCK),HL
    LD (ID_BLOCK+2),DE
    LD (ID_LINK),HL
    LD (ID_LINK+2),DE
    CALL mm_map5
    LD HL,MM_WINDOW
    ADD HL,DE
    LD D,H
    LD E,L
    INC DE
    LD BC,1023
    LD (HL),255
    LDIR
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
    JP NZ,id_success
    INC HL
    INC HL
    INC HL
    DJNZ id_empty_scan
    CALL id_release_block
    JP C,id_error
    LD A,(ID_DEPTH)
    OR A
    JP Z,id_success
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
    OR A
    JR Z,id_rollback_done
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
    OR A
    JR Z,id_rollback_done
    DEC A
    LD (ID_DEPTH),A
    JR id_rollback
id_rollback_done:
    LD A,(ID_ERRNO)
    JP id_error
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
    POP HL
    CALL mm_map5
    LD HL,(ID_LINK)
    LD DE,(ID_LINK+2)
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
    CALL id_dir_put
    RET C
    INC (IX+4)
    JR NZ,id_new_count
    INC (IX+5)
    JR NZ,id_new_count
    INC (IX+6)
    JR NZ,id_new_count
    INC (IX+7)
id_new_count:
    INC (IX+8)
    JR NZ,id_new_result
    INC (IX+9)
    JR NZ,id_new_result
    INC (IX+10)
    JR NZ,id_new_result
    INC (IX+11)
id_new_result:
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
    JP NZ,id_dir_get
    LD A,MM_E_ABSENT
    SCF
    RET
id_remove:
    LD A,H
    OR L
    OR D
    OR E
    JR Z,id_remove_absent
    CALL id_dir_delete
    RET C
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
