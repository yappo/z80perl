; Anonymous prototypes are owned by their defining CV's child table, or
; the main unit at +60. CV flag bit 4 marks that internal owner. The CV retains its unit only while an
; external owner also exists (refcount > 1), avoiding an internal cycle.
; Unit flags bit 7 is a temporary teardown owner.
; All decisions and reference transitions execute on the Z80.

; HL=CV view before retain. Preserve the view; acquire the unit only on 1->2.
cv35_before_retain:
    LD A,(HL)
    CP V32_CV
    JR NZ,cv35_no_transition
    INC HL
    BIT 4,(HL)
    DEC HL
    RET Z
    PUSH HL
    LD DE,4
    ADD HL,DE
    LD A,(HL)
    DEC A
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    JR NZ,cv35_retain_done
    LD DE,5
    ADD HL,DE
    CALL named32_read_id
    CALL code42_retain
cv35_retain_done:
    POP HL
    RET C
    XOR A
    RET

cv35_no_transition:
    XOR A
    RET

; DESTROY's temporary pin is decremented without enqueuing the object.
; Apply the same cached-CV unit transition after that manual decrement.
cv35_after_unpin:
    CALL sv32_raw_view
    RET C
    LD A,(HL)
    CP V32_CV
    JR NZ,cv35_unpin_done
    INC HL
    BIT 5,(HL)
    JP NZ,code42_stub_unpin
    BIT 4,(HL)
    JR Z,cv35_unpin_done
    LD DE,3
    ADD HL,DE
    LD A,(HL)
    DEC A
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    JR NZ,cv35_unpin_done
    LD DE,5
    ADD HL,DE
    CALL named32_read_id
    JP code42_release
cv35_unpin_done:
    XOR A
    RET

C35_TABLE EQU 0xC2F0
C35_PROTO EQU 0xC2F4
C35_CHILDREN EQU 0xC2F8
C35_PARENT EQU 0xC2FC

; CV capture key 0 owns its private range-state pad. That pad's +28 owns
; a child-prototype table. Clones share the child table, never range state.
; X32_EXTRA covers an unpublished allocation on every failure path.
cv35_aux:
    LD (C35_PARENT),HL
    LD (C35_PARENT+2),DE
    LD BC,0
    LD (C32_BINDING),BC
    LD (C32_BINDING+2),BC
    CALL cv32_capture_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    CALL pad32_new
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD HL,0
    LD (C32_BINDING),HL
    LD (C32_BINDING+2),HL
    LD HL,(C35_PARENT)
    LD DE,(C35_PARENT+2)
    CALL cv32_find
    RET C
    LD HL,X32_EXTRA
    LD DE,C32_VALUE
    LD BC,4
    LDIR
    CALL cv32_capture_append_internal
    RET C
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    PUSH DE
    PUSH HL
    LD HL,X32_EXTRA
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET
cv35_children:
    CALL cv35_aux
    RET C
    LD (C35_PARENT),HL
    LD (C35_PARENT+2),DE
    CALL sv32_view
    LD DE,28
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    CALL pad32_new
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD HL,(C35_PARENT)
    LD DE,(C35_PARENT+2)
    CALL sv32_view
    LD DE,28
    ADD HL,DE
    JR cv35_publish_table
cv35_root_table:
    CALL cv35_root_field
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    CALL pad32_new
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    CALL cv35_root_field
cv35_publish_table:
    EX DE,HL
    LD HL,X32_EXTRA
    LD BC,4
    LDIR
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    LD BC,0
    LD (X32_EXTRA),BC
    LD (X32_EXTRA+2),BC
    XOR A
    RET
cv35_root_field:
    LD HL,(X32_UNIT_ID)
    LD DE,(X32_UNIT_ID+2)
    CALL unit32_view
    LD DE,60
    ADD HL,DE
    RET

; Obtain the template from the defining CV's shared child table, or from
; the main unit's table. Capturing templates are cloned at each evaluation.
cv35_prototype:
    LD HL,(X32_CODE)
    LD DE,(X32_CODE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,cv35_main_parent
    CALL cv35_children
    JR cv35_parent_ready
cv35_main_parent:
    CALL cv35_root_table
cv35_parent_ready:
    RET C
    LD (C35_TABLE),HL
    LD (C35_TABLE+2),DE
    PUSH DE
    PUSH HL
    LD HL,X32_OP+16
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    POP HL
    POP DE
    CALL pad32_get
    RET C
    LD (C35_PROTO),HL
    LD (C35_PROTO+2),DE
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    LD HL,(X32_OP+16)
    LD DE,(X32_OP+18)
    CALL cv32_from_function
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    LD (C35_PROTO),HL
    LD (C35_PROTO+2),DE
    ; Create the child table before any clone, including an empty table.
    CALL cv35_children
    RET C
    LD HL,X32_OP+16
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    LD HL,C35_PROTO
    LD DE,C32_VALUE
    LD BC,4
    LDIR
    LD HL,(C35_TABLE)
    LD DE,(C35_TABLE+2)
    CALL pad32_set
    RET C
    LD HL,(C35_PROTO)
    LD DE,(C35_PROTO+2)
    CALL sv32_view
    INC HL
    SET 4,(HL)
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    RET C
    LD HL,(C35_PROTO)
    LD DE,(C35_PROTO+2)
    RET
cv35_clone:
    LD HL,(C35_PROTO)
    LD DE,(C35_PROTO+2)
    CALL cv35_children
    RET C
    LD (C35_CHILDREN),HL
    LD (C35_CHILDREN+2),DE
    LD HL,(X32_OP+16)
    LD DE,(X32_OP+18)
    CALL cv32_from_function
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    CALL cv35_aux
    RET C
    PUSH DE
    PUSH HL
    LD HL,(C35_CHILDREN)
    LD DE,(C35_CHILDREN+2)
    CALL sv32_retain
    POP HL
    POP DE
    RET C
    CALL sv32_view
    LD DE,28
    ADD HL,DE
    EX DE,HL
    LD HL,C35_CHILDREN
    LD BC,4
    LDIR
    XOR A
    RET

; Convert children to ordinary unit-owning CVs before a final table release.
; No callback/allocation occurs here. The release queue may drain later, so
; each CV must protect its code even after the parent owner has disappeared.
cv35_detach_table:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD DE,4
    ADD HL,DE
    LD A,(HL)
    DEC A
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    POP HL
    POP DE
    JR Z,cv35_detach_table_final
    XOR A
    RET
cv35_detach_table_final:
    PUSH IX
    PUSH IY
    PUSH DE
    PUSH HL
    LD IX,0
    LD IY,0
cv35_detach_loop:
    POP HL
    POP DE
    PUSH DE
    PUSH HL
    CALL sv32_view
    CALL sv32_payload_id
    PUSH DE
    PUSH HL
    CALL vec_length
    PUSH IX
    POP BC
    OR A
    SBC HL,BC
    LD A,H
    OR L
    JR NZ,cv35_detach_item
    EX DE,HL
    PUSH IY
    POP BC
    OR A
    SBC HL,BC
    LD A,H
    OR L
    JR Z,cv35_detach_end
cv35_detach_item:
    POP HL
    POP DE
    LD (VC_INDEX),IX
    LD (VC_INDEX+2),IY
    CALL vec_read
    JR C,cv35_detach_return
    LD HL,(VC_ITEM+4)
    LD DE,(VC_ITEM+6)
    CALL sv32_view
    INC HL
    RES 4,(HL)
    LD DE,3
    ADD HL,DE
    LD A,(HL)
    DEC A
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    JR NZ,cv35_detach_next
    LD DE,5
    ADD HL,DE
    CALL named32_read_id
    CALL code42_retain
    JR C,cv35_detach_return
cv35_detach_next:
    INC IX
    PUSH IX
    POP HL
    LD A,H
    OR L
    JR NZ,cv35_detach_loop
    INC IY
    JR cv35_detach_loop
cv35_detach_end:
    POP HL
    POP DE
    XOR A
cv35_detach_return:
    POP HL
    POP DE
    POP IY
    POP IX
    RET

; Root unit release retains its last owner while the table is detached.
cv35_detach_unit:
    PUSH DE
    PUSH HL
    CALL unit32_view
    LD DE,40
    ADD HL,DE
    SET 7,(HL)
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    CALL cv35_detach_table
    JR C,cv35_unit_detached
    POP HL
    POP DE
    PUSH DE
    PUSH HL
    CALL unit32_view
    LD DE,60
    ADD HL,DE
    CALL sv32_clear_owner
cv35_unit_detached:
    PUSH AF
    POP BC
    POP HL
    POP DE
    PUSH DE
    PUSH HL
    PUSH BC
    CALL unit32_view
    LD DE,40
    ADD HL,DE
    RES 7,(HL)
    POP AF
    POP HL
    POP DE
    RET

; A dead CV's capture key 0 contains its auxiliary pad. Detach its shared
; child table before releasing the CV's unit or enqueuing the auxiliary pad.
cv35_drop_children:
    LD HL,(C32_DROP_VECTOR)
    LD DE,(C32_DROP_VECTOR+2)
    ; Destruction can run inside a live pad scan. Do not borrow its C32
    ; vector, binding or cursor to find the private (zero-key) capture.
    CALL vec_length
    RET C
cv35_drop_find:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD A,H
    OR L
    DEC HL
    JR NZ,cv35_drop_index
    DEC DE
cv35_drop_index:
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    PUSH DE
    PUSH HL
    CALL vec_read_loaded
    POP HL
    POP DE
    RET C
    LD BC,(VC_ITEM)
    LD A,B
    OR C
    LD BC,(VC_ITEM+2)
    OR B
    OR C
    JR NZ,cv35_drop_find
    LD HL,(VC_ITEM+4)
    LD DE,(VC_ITEM+6)
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD DE,28
    ADD HL,DE
    CALL named32_read_id
    CALL cv35_detach_table
    POP HL
    POP DE
    RET C
    CALL sv32_view
    LD DE,28
    ADD HL,DE
    JP sv32_clear_owner
