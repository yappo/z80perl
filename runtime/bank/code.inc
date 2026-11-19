; A CV is an SV subtype. A Perl code reference is an ordinary RV to that CV;
; copying the RV shares the CV and its captured scalar identities. Ordinary
; CVs own their unit. A prototype (flag bit 4) owns its unit only when its
; refcount exceeds the one internal table owner. Captures are {binding, SV}.
; Key 0 owns a private range-state pad whose +28 owns a child-prototype table;
; closures clone their captured scalars but share that child table.
; CV fields: payload8=captures-vector, position12=unit, length16=entry OP,
; aux20=function-metadata ID (borrowed from the unit). Refcount/release link
; use the common SV layout, so deep closure destruction uses the same queue.
; Reserved field28 owns a named CV first-activation pad, transferred on its
; first invocation. Anonymous CVs leave it zero.
; new(DE:HL unit, C32_ENTRY, C32_FUNCTION) -> owned CV ID.
; capture_add/get(DE:HL CV, C32_BINDING, add also C32_VALUE).
; get returns a borrowed SV ID; C32_FOUND distinguishes a captured undef.
V32_CV EQU 3
V32_PAD EQU 10
C32_UNIT EQU 0xE460
C32_ENTRY EQU 0xE464
C32_FUNCTION EQU 0xE468
C32_VECTOR EQU 0xE46C
C32_ID EQU 0xE470
C32_BINDING EQU 0xE474
C32_VALUE EQU 0xE478
C32_INDEX EQU 0xE47C
C32_LENGTH EQU 0xE480
C32_OLD_VALUE EQU 0xE484
C32_FOUND EQU 0xE488
C32_ERRNO EQU 0xE489
C32_DROP_SEEDS EQU 0xE48C
C32_DROP_VECTOR EQU 0xE490
C32_DROP_UNIT EQU 0xE494
C32_DROP_INDEX EQU 0xE498
C32_DROP_LENGTH EQU 0xE49C

cv32_new:
    LD (C32_UNIT),HL
    LD (C32_UNIT+2),DE
    LD (U32_OWNER),HL
    LD (U32_OWNER+2),DE
    LD HL,(C32_ENTRY)
    LD DE,(C32_ENTRY+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,cv32_entry_ready
    CALL unit32_check_op
    RET C
cv32_entry_ready:
    LD HL,(C32_FUNCTION)
    LD DE,(C32_FUNCTION+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,cv32_definition_ready
    CALL function32_read
    RET C
    LD HL,FN32_CACHE
    LD DE,C32_UNIT
    LD B,4
cv32_definition_owner:
    LD A,(DE)
    CP (HL)
    JP NZ,mm_range
    INC HL
    INC DE
    DJNZ cv32_definition_owner
    LD HL,FN32_CACHE+12
    LD DE,C32_ENTRY
    LD B,4
cv32_definition_entry:
    LD A,(DE)
    CP (HL)
    JP NZ,mm_range
    INC HL
    INC DE
    DJNZ cv32_definition_entry
    LD A,(FN32_CACHE+24)
    AND 8
    JP Z,function32_incomplete
cv32_definition_ready:
    LD HL,(C32_UNIT)
    LD DE,(C32_UNIT+2)
    CALL code42_retain
    RET C
    LD BC,8
    CALL vec_new
    JR C,cv32_unit_rollback
    LD (C32_VECTOR),HL
    LD (C32_VECTOR+2),DE
    CALL code42_cv_roots
    JR C,cv32_vector_rollback
    CALL sv32_new
    JR C,cv32_vector_rollback
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_CV
    LD DE,8
    ADD HL,DE
    EX DE,HL
    LD HL,C32_VECTOR
    LD BC,4
    LDIR
    LD HL,C32_UNIT
    LD BC,12
    LDIR
    POP HL
    POP DE
    XOR A
    RET
cv32_vector_rollback:
    LD (C32_ERRNO),A
    CALL code42_rollback_captures
    LD HL,(C32_VECTOR)
    LD DE,(C32_VECTOR+2)
    CALL vec_delete
    LD A,(C32_ERRNO)
cv32_unit_rollback:
    LD (C32_ERRNO),A
    LD HL,(C32_UNIT)
    LD DE,(C32_UNIT+2)
    CALL code42_release
    LD A,(C32_ERRNO)
    SCF
    RET

cv32_load:
    LD (C32_ID),HL
    LD (C32_ID+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_CV
    JP NZ,av32_type_error
    CALL sv32_payload_id
    LD (C32_VECTOR),HL
    LD (C32_VECTOR+2),DE
    XOR A
    RET
cv32_find:
    CALL cv32_load
    RET C
cv32_find_loaded:
    LD HL,(C32_VECTOR)
    LD DE,(C32_VECTOR+2)
    CALL vec_length
    RET C
    LD (C32_LENGTH),HL
    LD (C32_LENGTH+2),DE
    LD HL,0
    LD (C32_INDEX),HL
    LD (C32_INDEX+2),HL
    XOR A
    LD (C32_FOUND),A
cv32_find_loop:
    LD HL,(C32_INDEX)
    LD DE,(C32_LENGTH)
    OR A
    SBC HL,DE
    LD HL,(C32_INDEX+2)
    LD DE,(C32_LENGTH+2)
    SBC HL,DE
    JR NC,cv32_find_end
    LD HL,C32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(C32_VECTOR)
    LD DE,(C32_VECTOR+2)
    CALL vec_read
    RET C
    LD HL,(VC_ITEM)
    LD DE,(C32_BINDING)
    OR A
    SBC HL,DE
    JR NZ,cv32_find_next
    LD HL,(VC_ITEM+2)
    LD DE,(C32_BINDING+2)
    OR A
    SBC HL,DE
    JR NZ,cv32_find_next
    LD HL,VC_ITEM+4
    LD DE,C32_OLD_VALUE
    LD BC,4
    LDIR
    LD A,1
    LD (C32_FOUND),A
cv32_find_end:
    XOR A
    RET
cv32_find_next:
    LD HL,(C32_INDEX)
    INC HL
    LD (C32_INDEX),HL
    LD A,H
    OR L
    JR NZ,cv32_find_loop
    LD HL,(C32_INDEX+2)
    INC HL
    LD (C32_INDEX+2),HL
    JR cv32_find_loop
cv32_capture_get:
    CALL cv32_find
    RET C
    LD A,(C32_FOUND)
    OR A
    JP Z,av32_absent
    LD HL,(C32_OLD_VALUE)
    LD DE,(C32_OLD_VALUE+2)
    XOR A
    RET
cv32_capture_add:
    CALL cv32_find
    RET C
    LD A,(C32_FOUND)
    OR A
    JR NZ,cv32_duplicate
cv32_capture_append:
    LD HL,(C32_BINDING)
    LD DE,(C32_BINDING+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,mm_range
cv32_capture_append_internal:
    LD HL,(C32_LENGTH)
    LD DE,(C32_LENGTH+2)
    INC HL
    LD A,H
    OR L
    JR NZ,cv32_capture_count
    INC DE
    LD A,D
    OR E
    JP Z,buf_overflow
cv32_capture_count:
    LD (VC_COUNT),HL
    LD (VC_COUNT+2),DE
    LD HL,(C32_VALUE)
    LD DE,(C32_VALUE+2)
    CALL sv32_retain
    RET C
    LD HL,(C32_VECTOR)
    LD DE,(C32_VECTOR+2)
    CALL vec_resize
    JR C,cv32_capture_rollback
    LD HL,C32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,C32_BINDING
    LD DE,VC_ITEM
    LD BC,8
    LDIR
    LD HL,(C32_VECTOR)
    LD DE,(C32_VECTOR+2)
    CALL vec_write
    RET NC
cv32_capture_rollback:
    LD (C32_ERRNO),A
    LD HL,(C32_VALUE)
    LD DE,(C32_VALUE+2)
    CALL sv32_release
    LD A,(C32_ERRNO)
    SCF
    RET
cv32_duplicate:
    LD A,MM_E_EXISTS
    SCF
    RET

sv32_release_cv:
    INC HL
    BIT 2,(HL)
    DEC HL
    JP NZ,stash42_release_constant
    INC HL
    BIT 6,(HL)
    DEC HL
    RET NZ
    LD DE,8
    ADD HL,DE
    LD DE,C32_DROP_VECTOR
    LD BC,8
    LDIR
    LD DE,12
    ADD HL,DE
    LD DE,C32_DROP_SEEDS
    LD BC,4
    LDIR
    CALL cv35_drop_children
    RET C
    ; Remove the published seed owner before releasing its referent.
    LD HL,(V32_DROPPING)
    LD DE,(V32_DROPPING+2)
    CALL sv32_raw_view
    LD DE,28
    ADD HL,DE
    CALL sv32_clear_owner
    RET C
    LD HL,(V32_DROPPING)
    LD DE,(V32_DROPPING+2)
    CALL sv32_raw_view
    LD DE,12
    ADD HL,DE
    LD B,4
    XOR A
cv32_drop_unit_owner:
    LD (HL),A
    INC HL
    DJNZ cv32_drop_unit_owner
    LD HL,(C32_DROP_UNIT)
    LD DE,(C32_DROP_UNIT+2)
    ; An explicitly undefined named CV keeps its GV, but no compiled unit.
    LD A,H
    OR L
    OR D
    OR E
    JR Z,cv32_drop_vector
    CALL code42_release
    RET C
cv32_drop_vector:
    LD HL,(C32_DROP_VECTOR)
    LD DE,(C32_DROP_VECTOR+2)
    CALL vec_length
    RET C
    LD (C32_DROP_LENGTH),HL
    LD (C32_DROP_LENGTH+2),DE
    LD HL,0
    LD (C32_DROP_INDEX),HL
    LD (C32_DROP_INDEX+2),HL
cv32_drop_loop:
    LD HL,(C32_DROP_INDEX)
    LD DE,(C32_DROP_LENGTH)
    OR A
    SBC HL,DE
    LD HL,(C32_DROP_INDEX+2)
    LD DE,(C32_DROP_LENGTH+2)
    SBC HL,DE
    JR NC,cv32_drop_done
    LD HL,C32_DROP_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(C32_DROP_VECTOR)
    LD DE,(C32_DROP_VECTOR+2)
    CALL vec_chunk
    RET C
    PUSH HL
    LD HL,(C32_DROP_INDEX)
    ADD HL,BC
    LD (C32_DROP_INDEX),HL
    JR NC,cv32_drop_chunk
    LD HL,(C32_DROP_INDEX+2)
    INC HL
    LD (C32_DROP_INDEX+2),HL
cv32_drop_chunk:
    POP HL
cv32_drop_value:
    LD DE,4
    ADD HL,DE
    PUSH BC
    LD C,(HL)
    LD (HL),0
    INC HL
    LD B,(HL)
    LD (HL),0
    INC HL
    LD E,(HL)
    LD (HL),0
    INC HL
    LD D,(HL)
    LD (HL),0
    INC HL
    PUSH HL
    LD H,B
    LD L,C
    CALL sv32_release
    POP HL
    POP BC
    RET C
    DEC BC
    LD A,B
    OR C
    JR NZ,cv32_drop_value
    JR cv32_drop_loop
cv32_drop_done:
    LD HL,(C32_DROP_VECTOR)
    LD DE,(C32_DROP_VECTOR+2)
    JP vec_delete

; Internal pad values use the same {binding ID, owned SV ID} vector as CV
; captures. Their unit is held by the execution/call frame, not by the pad.
sv32_release_pad:
    CALL code42_pad_release
    RET C
    CALL sv32_payload_id
    LD (C32_DROP_VECTOR),HL
    LD (C32_DROP_VECTOR+2),DE
    JP cv32_drop_vector
