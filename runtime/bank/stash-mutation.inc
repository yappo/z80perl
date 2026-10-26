; Package HVs carry bit 2, own a canonical prefix BUF at +12, and borrow
; their global registry at +16. Only mutations of these HVs synchronize the
; registry. Ordinary HVs never scan packages or construct qualified names.
ST42_HV EQU 0xEEDC
ST42_KEY EQU 0xEEE0
ST42_VALUE EQU 0xEEE4
ST42_RESULT EQU 0xEEE8
ST42_DELETE EQU 0xEEEC
ST42_SIGIL EQU 0xEEED

; Called once before publishing a new package HV. H32_KEY is its prefix.
stash42_mark:
    LD HL,(H32_KEY)
    LD DE,(H32_KEY+2)
    CALL buf_retain
    RET C
    LD HL,(PG32_NEW)
    LD DE,(PG32_NEW+2)
    CALL sv32_view
    RET C
    INC HL
    SET 2,(HL)
    LD DE,11
    ADD HL,DE
    EX DE,HL
    LD HL,H32_KEY
    LD BC,4
    LDIR
    LD HL,PG32_TABLE
    LD BC,4
    LDIR
    XOR A
    RET
stash42_release_name:
    INC HL
    BIT 2,(HL)
    DEC HL
    RET Z
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    CALL buf_release
    RET C
    LD HL,(V32_DROPPING)
    LD DE,(V32_DROPPING+2)
    JP sv32_raw_view

stash42_ensure:
    BIT 2,A
    JP Z,hv32_raw_ensure
    CALL hv32_raw_ensure
    RET C
    ; Existing nonzero entries already share their scalar with the registry.
    ; Merely taking an lvalue must not rebuild the same name caches.
    LD A,(H32_FOUND)
    OR A
    JR Z,stash42_ensure_publish
    PUSH HL
    LD HL,(H32_OLD_VALUE)
    LD A,H
    OR L
    LD HL,(H32_OLD_VALUE+2)
    OR H
    OR L
    POP HL
    RET NZ
stash42_ensure_publish:
    XOR A
    JR stash42_sync
stash42_set:
    BIT 2,A
    JP Z,hv32_raw_set
    CALL hv32_raw_set
    RET C
    LD HL,(H32_VALUE)
    LD DE,(H32_VALUE+2)
    XOR A
    JR stash42_sync
stash42_delete:
    BIT 2,A
    JP Z,hv32_raw_delete
    CALL hv32_raw_delete
    RET C
    LD A,1
stash42_sync:
    LD (ST42_DELETE),A
    LD (ST42_RESULT),HL
    LD (ST42_RESULT+2),DE
    LD HL,(H32_ID)
    LD DE,(H32_ID+2)
    CALL sv32_view
    RET C
    INC HL
    BIT 2,(HL)
    DEC HL
    JP Z,stash42_sync_result
    LD HL,H32_ID
    LD B,32
stash42_save_hash:
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH DE
    DJNZ stash42_save_hash
    LD HL,GS32_TABLE
    LD B,32
stash42_save_globals:
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH DE
    DJNZ stash42_save_globals
    CALL stash42_sync_inner
    PUSH AF
    LD HL,GS32_KEY
    CALL global32_clear_buffer
    LD HL,GS32_CANON
    CALL global32_clear_buffer
    POP AF
    EX AF,AF'
    LD HL,GS32_TABLE+63
    LD B,32
stash42_restore_globals:
    POP DE
    LD (HL),D
    DEC HL
    LD (HL),E
    DEC HL
    DJNZ stash42_restore_globals
    LD HL,H32_ID+63
    LD B,32
stash42_restore_hash:
    POP DE
    LD (HL),D
    DEC HL
    LD (HL),E
    DEC HL
    DJNZ stash42_restore_hash
    EX AF,AF'
    RET C
stash42_sync_result:
    LD HL,(ST42_RESULT)
    LD DE,(ST42_RESULT+2)
    XOR A
    RET
stash42_sync_inner:
    LD HL,0
    LD (GS32_KEY),HL
    LD (GS32_KEY+2),HL
    LD (GS32_CANON),HL
    LD (GS32_CANON+2),HL
    LD HL,H32_KEY
    LD DE,ST42_KEY
    LD BC,4
    LDIR
    LD HL,(H32_ID)
    LD DE,(H32_ID+2)
    CALL sv32_view
    LD DE,12
    ADD HL,DE
    LD DE,GS32_DISPLAY
    LD BC,4
    LDIR
    LD DE,GS32_TABLE
    LD BC,4
    LDIR
    ; A detached stash remains an ordinary hash after its registry is gone.
    LD HL,(GS32_TABLE)
    LD DE,(GS32_TABLE+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,(GS32_DISPLAY)
    LD DE,(GS32_DISPLAY+2)
    CALL buf_length
    RET C
    LD (GS32_LENGTH),HL
    LD (GS32_LENGTH+2),DE
    LD HL,(ST42_KEY)
    LD DE,(ST42_KEY+2)
    CALL buf_length
    RET C
    LD (GS32_OFFSET),HL
    LD (GS32_OFFSET+2),DE
    LD BC,(GS32_LENGTH)
    ADD HL,BC
    EX DE,HL
    LD BC,(GS32_LENGTH+2)
    ADC HL,BC
    JP C,buf_overflow
    EX DE,HL
    INC HL
    LD A,H
    OR L
    JR NZ,stash42_allocate_key
    INC DE
    LD A,D
    OR E
    JP Z,buf_overflow
stash42_allocate_key:
    LD (GS32_BASE),HL
    LD (GS32_BASE+2),DE
    CALL buf_new
    RET C
    LD (GS32_KEY),HL
    LD (GS32_KEY+2),DE
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    LD HL,GS32_DISPLAY
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,GS32_LENGTH
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_SRC_POS),HL
    LD (BF_SRC_POS+2),HL
    LD (BF_DST_POS+2),HL
    INC HL
    LD (BF_DST_POS),HL
    CALL buf_copy
    RET C
    LD HL,ST42_KEY
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,GS32_OFFSET
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    LD HL,(GS32_LENGTH)
    LD DE,(GS32_LENGTH+2)
    INC HL
    LD A,H
    OR L
    JR NZ,stash42_local_position
    INC DE
stash42_local_position:
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),DE
    CALL buf_copy
    RET C
    LD HL,(GS32_BASE)
    LD DE,(GS32_BASE+2)
    LD A,H
    OR L
    DEC HL
    JR NZ,stash42_bare_length
    DEC DE
stash42_bare_length:
    LD (GS32_BASE),HL
    LD (GS32_BASE+2),DE
    CALL buf_new
    RET C
    LD (GS32_CANON),HL
    LD (GS32_CANON+2),DE
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    LD HL,GS32_KEY
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,GS32_BASE
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    LD (BF_SRC_POS+2),HL
    INC HL
    LD (BF_SRC_POS),HL
    CALL buf_copy
    RET C
    LD HL,GS32_CANON
    LD DE,H32_KEY
    LD BC,4
    LDIR
    CALL stash42_remove_cache
    RET C
    XOR A
    LD (ST42_SIGIL),A
stash42_remove_sigil:
    LD A,(ST42_SIGIL)
    LD E,A
    LD D,0
    LD HL,stash42_sigils
    ADD HL,DE
    LD A,(HL)
    LD (BF_FILL),A
    LD HL,0
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    LD (BF_COUNT+2),HL
    INC HL
    LD (BF_COUNT),HL
    LD HL,GS32_KEY
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    CALL buf_fill
    RET C
    LD HL,GS32_KEY
    LD DE,H32_KEY
    LD BC,4
    LDIR
    CALL stash42_remove_cache
    RET C
    LD A,(ST42_SIGIL)
    INC A
    LD (ST42_SIGIL),A
    CP 4
    JR C,stash42_remove_sigil
    LD A,(ST42_DELETE)
    OR A
    RET NZ
    LD HL,ST42_RESULT
    LD DE,H32_VALUE
    LD BC,4
    LDIR
    LD HL,GS32_KEY
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(GS32_TABLE)
    LD DE,(GS32_TABLE+2)
    JP hv32_raw_set
stash42_remove_cache:
    LD HL,(GS32_TABLE)
    LD DE,(GS32_TABLE+2)
    CALL hv32_raw_delete
    RET C
    JP sv32_release
stash42_sigils:
    DB 36,64,37,42

; Before destroying the registry, detach every borrowed back-pointer. A
; user-held package HV may outlive the registry; it must never access a
; recycled registry ID. The index owns these stashes throughout this loop.
stash42_detach_registry:
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR Z,stash42_detach_done
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    LD (ST42_HV),HL
    LD (ST42_HV+2),DE
    CALL vec_length
    RET C
    LD (ST42_VALUE),HL
    LD (ST42_VALUE+2),DE
    LD HL,0
    LD (ST42_KEY),HL
    LD (ST42_KEY+2),HL
stash42_detach_next:
    LD HL,(ST42_KEY)
    LD BC,(ST42_VALUE)
    OR A
    SBC HL,BC
    LD HL,(ST42_KEY+2)
    LD BC,(ST42_VALUE+2)
    SBC HL,BC
    JR NC,stash42_detach_done
    LD HL,ST42_KEY
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(ST42_HV)
    LD DE,(ST42_HV+2)
    CALL vec_read
    RET C
    LD HL,(VC_ITEM+4)
    LD DE,(VC_ITEM+6)
    CALL sv32_view
    RET C
    LD DE,16
    ADD HL,DE
    XOR A
    LD B,4
stash42_detach_pointer:
    LD (HL),A
    INC HL
    DJNZ stash42_detach_pointer
    LD HL,ST42_KEY
    CALL source32_increment
    RET C
    JR stash42_detach_next
stash42_detach_done:
    LD HL,(V32_DROPPING)
    LD DE,(V32_DROPPING+2)
    JP sv32_raw_view

; Whole-stash assignment swaps vectors through collection32_exchange.
; Remove old name caches, then publish each new entry. Both vectors still
; have collection owners, including on an allocation failure.
stash42_collection_replaced:
    LD HL,(CT32_TARGET)
    LD DE,(CT32_TARGET+2)
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_HV
    JR NZ,stash42_collection_done
    INC HL
    BIT 2,(HL)
    JR Z,stash42_collection_done
    LD HL,PG32_TABLE
    LD B,32
stash42_collection_save:
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH DE
    DJNZ stash42_collection_save
    LD A,1
    LD (PG32_LAST),A
    LD HL,(CT32_TARGET_VECTOR)
    LD DE,(CT32_TARGET_VECTOR+2)
    CALL stash42_collection_vector
    JR C,stash42_collection_restore_begin
    XOR A
    LD (PG32_LAST),A
    LD HL,(CT32_DONOR_VECTOR)
    LD DE,(CT32_DONOR_VECTOR+2)
    CALL stash42_collection_vector
stash42_collection_restore_begin:
    EX AF,AF'
    LD HL,PG32_TABLE+63
    LD B,32
stash42_collection_restore:
    POP DE
    LD (HL),D
    DEC HL
    LD (HL),E
    DEC HL
    DJNZ stash42_collection_restore
    EX AF,AF'
    RET
stash42_collection_vector:
    LD (PG32_PARENT),HL
    LD (PG32_PARENT+2),DE
    CALL vec_length
    RET C
    LD (PG32_COUNT),HL
    LD (PG32_COUNT+2),DE
    LD HL,0
    LD (PG32_OFFSET),HL
    LD (PG32_OFFSET+2),HL
stash42_collection_loop:
    LD HL,(PG32_OFFSET)
    LD BC,(PG32_COUNT)
    OR A
    SBC HL,BC
    LD HL,(PG32_OFFSET+2)
    LD BC,(PG32_COUNT+2)
    SBC HL,BC
    JR NC,stash42_collection_done
    LD HL,PG32_OFFSET
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(PG32_PARENT)
    LD DE,(PG32_PARENT+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,CT32_TARGET
    LD DE,H32_ID
    LD BC,4
    LDIR
    LD HL,(VC_ITEM+4)
    LD DE,(VC_ITEM+6)
    LD A,(PG32_LAST)
    CALL stash42_sync
    RET C
    LD HL,PG32_OFFSET
    CALL source32_increment
    RET C
    JR stash42_collection_loop
stash42_collection_done:
    XOR A
    RET
