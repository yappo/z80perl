; B4 managed records. Namespace extends the B3 12-byte header with size:u16
; at +12, allocation class:u8 at +14 and reserved:u8 at +15.
; Sizes 1..1024 use the small allocator.
; new(IX=namespace) -> DE:HL=id, zero-filled record; caller must publish or delete the ID.
; delete(IX, DE:HL=id) removes the identity and storage, never its child owners.
; view(IX, DE:HL=id, A=window 5..13) -> HL=CPU address, BC=record byte width.
; The view remains valid only until that window is remapped or the owner dies.
; It is not an owner. Callers release children before deleting a record.
; IX must point to resident namespace storage, outside windows 5..13.
; All other operations restore window 5; IX/IY preserved, other regs scratch.

RC_DESC EQU 0xE130
RC_ID EQU 0xE134
RC_WINDOW EQU 0xE138
RC_SIZE EQU 0xE13A
RC_ERRNO EQU 0xE13C

record_init:
    ; HL=size, IX=namespace. Validate before changing root/counters.
    PUSH HL
    CALL mm_small_choose
    POP HL
    RET C
    LD (IX+12),L
    LD (IX+13),H
    LD A,(SM_CLASS)
    LD (IX+14),A
    LD (IX+15),0
    JP id_namespace_init
record_new:
    CALL mm_get5
    PUSH HL
    CALL record_new_inner
    JP record_return
record_new_inner:
    LD L,(IX+12)
    LD H,(IX+13)
    LD (RC_SIZE),HL
    LD A,(IX+14)
    CALL mm_small_alloc_class
    RET C
    LD (RC_DESC),HL
    LD (RC_DESC+2),DE
    CALL mm_map5
    LD HL,MM_WINDOW
    ADD HL,DE
    LD BC,(RC_SIZE)
    LD (HL),0
    DEC BC
    LD A,B
    OR C
    JR Z,record_new_zeroed
    LD D,H
    LD E,L
    INC DE
    LDIR
record_new_zeroed:
    LD HL,(RC_DESC)
    LD (ID_VALUE),HL
    LD HL,(RC_DESC+2)
    LD (ID_VALUE+2),HL
    CALL id_new_record
    RET NC
    LD (RC_ERRNO),A
    LD HL,(RC_DESC)
    LD DE,(RC_DESC+2)
    CALL mm_small_free
    LD A,(RC_ERRNO)
    SCF
    RET
record_return:
    EX AF,AF'
    EXX
    POP HL
    CALL mm_map5
    EXX
    EX AF,AF'
    RET
record_delete:
    LD (RC_ID),HL
    LD (RC_ID+2),DE
    CALL mm_get5
    PUSH HL
    CALL record_delete_inner
    JP record_return
record_delete_inner:
    LD HL,(RC_ID)
    LD DE,(RC_ID+2)
    CALL id_get
    RET C
    LD (RC_DESC),HL
    LD (RC_DESC+2),DE
    LD HL,(RC_ID)
    LD DE,(RC_ID+2)
    CALL id_remove
    RET C
    LD HL,(RC_DESC)
    LD DE,(RC_DESC+2)
    JP mm_small_free
record_view:
    CP 5
    JP C,mm_range
    CP 14
    JP NC,mm_range
    LD (RC_WINDOW),A
    CALL id_get
    RET C
    LD A,(RC_WINDOW)
    ADD A,A
    ADD A,0x80
    LD C,A
    LD B,0
    OUT (C),L
    INC C
    OUT (C),H
    LD A,(RC_WINDOW)
    ADD A,A
    ADD A,A
    ADD A,A
    ADD A,A
    LD H,A
    LD L,0
    ADD HL,DE
    LD C,(IX+12)
    LD B,(IX+13)
    XOR A
    RET

; Fixed-window internal views share the same identity validation as record_view.
; Their callers select window 5, 9, A or B statically; the dynamic API above keeps
; its window-range checks. Read the namespace width, never assume SV size.
record_view5:
    CALL id_cached_get
    RET C
    LD A,L
    OUT (0x8A),A
    LD A,H
    OUT (0x8B),A
    LD HL,0x5000
    JR record_view_fixed
record_view9:
    CALL id_cached_get
    RET C
    LD A,L
    OUT (0x92),A
    LD A,H
    OUT (0x93),A
    LD HL,0x9000
    JR record_view_fixed
record_view11:
    CALL id_cached_get
    RET C
    LD A,L
    OUT (0x96),A
    LD A,H
    OUT (0x97),A
    LD HL,0xB000
    JR record_view_fixed
record_view10:
    CALL id_cached_get
    RET C
    LD A,L
    OUT (0x94),A
    LD A,H
    OUT (0x95),A
    LD HL,0xA000
record_view_fixed:
    ADD HL,DE
    LD C,(IX+12)
    LD B,(IX+13)
    XOR A
    RET
