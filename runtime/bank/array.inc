; B4 AV storage. An AV SV owns a vector (width 4); each nonzero slot owns
; one SV reference. Slot insertion below is an ownership primitive, not Perl
; scalar assignment: the language layer copies into an existing element SV
; when an lvalue already exists, preserving references to that scalar.
; new -> DE:HL=AV SV ID. get/set(DE:HL=AV ID, A32_INDEX=u32).
; get returns a borrowed SV ID (0 for an absent slot). set takes A32_VALUE.
; pop transfers the last slot's owner to the caller. Runtime indices here are
; unsigned; conversion of negative Perl indices belongs to the OP handler.

V32_AV EQU 4
V32_E_TYPE EQU 9
V32_E_READONLY EQU 10
A32_ID EQU 0xE280
A32_VECTOR EQU 0xE284
A32_INDEX EQU 0xE288
A32_VALUE EQU 0xE28C
A32_OLD EQU 0xE290
A32_LENGTH EQU 0xE294
A32_ERRNO EQU 0xE298
A32_DROP_VECTOR EQU 0xE2A0
A32_DROP_INDEX EQU 0xE2A4
A32_DROP_COUNT EQU 0xE2A8

av32_new:
    LD BC,4
    CALL vec_new
    RET C
    LD (A32_VECTOR),HL
    LD (A32_VECTOR+2),DE
    CALL sv32_new
    JR C,av32_new_failed
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_AV
    LD DE,8
    ADD HL,DE
    EX DE,HL
    LD HL,A32_VECTOR
    LD BC,4
    LDIR
    POP HL
    POP DE
    XOR A
    RET
av32_new_failed:
    LD (A32_ERRNO),A
    LD HL,(A32_VECTOR)
    LD DE,(A32_VECTOR+2)
    CALL vec_delete
    LD A,(A32_ERRNO)
    SCF
    RET
av32_load:
    LD (A32_ID),HL
    LD (A32_ID+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_AV
    JP NZ,av32_type_error
    PUSH HL
    CALL sv32_payload_id
    LD (A32_VECTOR),HL
    LD (A32_VECTOR+2),DE
    POP HL
    INC HL
    BIT 6,(HL)
    DEC HL
    JP NZ,regex37_array_view
    XOR A
    RET
av32_mutable:
    CALL av32_load
    RET C
    CALL inheritance34_mutating
    INC HL
    BIT 7,(HL)
    DEC HL
    RET Z
    LD A,V32_E_READONLY
    SCF
    RET
av32_type_error:
    LD A,V32_E_TYPE
    SCF
    RET
av32_length:
    CALL stack32_is_active
    JP Z,stack32_direct_length
    CALL av32_load
    RET C
    LD HL,(A32_VECTOR)
    LD DE,(A32_VECTOR+2)
    JP vec_length
av32_get:
    CALL stack32_is_active
    JP Z,stack32_direct_get
    CALL av32_load
    RET C
; Continuation for callers that already hold a validated av32_load of this
; same AV (A32_VECTOR current) with no intervening allocation, release or
; callback. Index, width and range checks below are unchanged.
av32_get_loaded:
    LD HL,(A32_VECTOR)
    LD DE,(A32_VECTOR+2)
    CALL vec_length
    RET C
    LD (A32_LENGTH),HL
    LD (A32_LENGTH+2),DE
    LD HL,(A32_INDEX)
    LD DE,(A32_LENGTH)
    OR A
    SBC HL,DE
    LD HL,(A32_INDEX+2)
    LD DE,(A32_LENGTH+2)
    SBC HL,DE
    JR NC,av32_absent
    ; vec_length has loaded the descriptor. Only index comparison intervened.
av32_get_slot_loaded:
    LD HL,A32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    CALL vec_read_loaded
    JR av32_get_result
av32_get_slot:
    LD HL,A32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(A32_VECTOR)
    LD DE,(A32_VECTOR+2)
    CALL vec_read
av32_get_result:
    RET C
    LD HL,(VC_ITEM)
    LD DE,(VC_ITEM+2)
    XOR A
    RET
av32_absent:
    LD HL,0
    LD DE,0
    XOR A
    RET
; Return a borrowed element identity, creating mutable undef only on write.
av32_ensure:
    CALL av32_load
    RET C
    CALL inheritance34_mutating
    ; Array readonly protects structural changes, not fetching an existing
    ; element as an lvalue (Perl av_fetch). Its own SV controls writability.
    ; av32_set below still checks readonly when a missing slot is created.
    LD HL,(A32_ID)
    LD DE,(A32_ID+2)
    CALL stack32_is_active
    JR Z,av32_ensure_stack
    CALL av32_get_loaded
    JR av32_ensure_checked
av32_ensure_stack:
    ; stack32_direct_get ends in RET (and its absent path through
    ; av32_absent RETs as well), so it must be called, not jumped to:
    ; control has to come back for the shared error/absence check below,
    ; exactly as it did when this code called av32_get. A tail jump here
    ; returned an absent stack slot as ID 0 without creating the element.
    CALL stack32_direct_get
av32_ensure_checked:
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,av32_ensure_new
    XOR A
    RET
av32_ensure_new:
    CALL sv32_new
    RET C
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    PUSH DE
    PUSH HL
    LD HL,(A32_ID)
    LD DE,(A32_ID+2)
    CALL av32_set
    LD (A32_ERRNO),A
    POP HL
    POP DE
    CALL sv32_release
    LD A,(A32_ERRNO)
    OR A
    RET Z
    SCF
    RET
av32_set:
    CALL av32_load
    RET C
    CALL inheritance34_mutating
    INC HL
    BIT 7,(HL)
    JR Z,av32_set_allowed
    ; Like av_store, a readonly AV may replace/fill an existing slot,
    ; but may not grow. The element's scalar readonly is checked by assign.
    LD HL,(A32_VECTOR)
    LD DE,(A32_VECTOR+2)
    CALL vec_length
    RET C
    LD BC,(A32_INDEX)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(A32_INDEX+2)
    SBC HL,BC
    JR C,av32_set_readonly
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,av32_set_allowed
av32_set_readonly:
    LD A,V32_E_READONLY
    SCF
    RET
av32_set_allowed:
    ; Compute index+1 without wrapping, before taking an extra owner.
    LD HL,(A32_INDEX)
    LD DE,(A32_INDEX+2)
    INC HL
    LD A,H
    OR L
    JR NZ,av32_set_count
    INC DE
    LD A,D
    OR E
    JP Z,buf_overflow
av32_set_count:
    LD (VC_COUNT),HL
    LD (VC_COUNT+2),DE
    LD HL,(A32_VALUE)
    LD DE,(A32_VALUE+2)
    CALL sv32_retain
    RET C
    LD HL,(A32_VECTOR)
    LD DE,(A32_VECTOR+2)
    CALL vec_length
    JP C,av32_set_rollback
    LD (A32_LENGTH),HL
    LD (A32_LENGTH+2),DE
    LD BC,(VC_COUNT)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(VC_COUNT+2)
    SBC HL,BC
    JR NC,av32_set_existing
    LD HL,(A32_VECTOR)
    LD DE,(A32_VECTOR+2)
    CALL vec_resize
    JP C,av32_set_rollback
av32_set_existing:
    ; Both vec_length and successful vec_resize leave the descriptor current.
    ; Retention preceded them; no SV release or callback occurs until after
    ; the replacement is written. Keep the mapped slot for both transfers.
    LD HL,A32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    CALL vec_get_loaded
    JR C,av32_set_rollback
    PUSH HL
    LD DE,A32_OLD
    LD BC,4
    LDIR
    POP DE
    LD HL,A32_VALUE
    LD BC,4
    LDIR
    LD HL,(A32_OLD)
    LD DE,(A32_OLD+2)
    JP sv32_release
av32_set_rollback:
    LD (A32_ERRNO),A
    LD HL,(A32_VALUE)
    LD DE,(A32_VALUE+2)
    CALL sv32_release
    LD A,(A32_ERRNO)
    SCF
    RET
av32_pop:
    CALL av32_mutable
    RET C
    LD HL,(A32_VECTOR)
    LD DE,(A32_VECTOR+2)
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,av32_absent
    LD A,H
    OR L
    DEC HL
    JR NZ,av32_pop_index
    DEC DE
av32_pop_index:
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    LD (VC_COUNT),HL
    LD (VC_COUNT+2),DE
    CALL av32_get_slot_loaded
    RET C
    LD (A32_OLD),HL
    LD (A32_OLD+2),DE
    LD HL,(A32_VECTOR)
    LD DE,(A32_VECTOR+2)
    CALL vec_resize
    RET C
    LD HL,(A32_OLD)
    LD DE,(A32_OLD+2)
    XOR A
    RET
; Remove the first owner and move the remaining ID bytes forward. The
; buffer operation does not retain/release IDs: this is one ownership move.
av32_shift:
    CALL av32_mutable
    RET C
    LD HL,(A32_VECTOR)
    LD DE,(A32_VECTOR+2)
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,av32_absent
    LD A,H
    OR L
    DEC HL
    JR NZ,av32_shift_count
    DEC DE
av32_shift_count:
    LD (A32_LENGTH),HL
    LD (A32_LENGTH+2),DE
    LD HL,0
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),HL
    CALL av32_get_slot_loaded
    RET C
    LD (A32_OLD),HL
    LD (A32_OLD+2),DE
    CALL args42_shift
    RET C
    LD HL,(A32_VECTOR)
    LD DE,(A32_VECTOR+2)
    CALL vec_length
    RET C
    LD HL,VC_CACHE+8
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,VC_CACHE+8
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_SRC_POS+2),HL
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    LD HL,4
    LD (BF_SRC_POS),HL
    LD HL,(A32_LENGTH)
    LD DE,(A32_LENGTH+2)
    ADD HL,HL
    RL E
    RL D
    ADD HL,HL
    RL E
    RL D
    LD (BF_COUNT),HL
    LD (BF_COUNT+2),DE
    CALL buf_copy
    RET C
    LD HL,A32_LENGTH
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(A32_VECTOR)
    LD DE,(A32_VECTOR+2)
    CALL vec_resize
    RET C
    LD HL,(A32_OLD)
    LD DE,(A32_OLD+2)
    XOR A
    RET
; Private destructor: HL points at the zero-refcount AV SV. Descendants are
; queued by sv32_release; it will not recursively drain while this runs.
sv32_release_av:
    CALL alast42_detach
    RET C
    CALL args42_drop_history
    RET C
    LD HL,(V32_DROPPING)
    LD DE,(V32_DROPPING+2)
    CALL sv32_raw_view
    RET C
    CALL sv32_payload_id
    LD (A32_DROP_VECTOR),HL
    LD (A32_DROP_VECTOR+2),DE
    CALL vec_length
    RET C
    LD (A32_DROP_COUNT),HL
    LD (A32_DROP_COUNT+2),DE
    LD HL,0
    LD (A32_DROP_INDEX),HL
    LD (A32_DROP_INDEX+2),HL
av32_drop_loop:
    LD HL,(A32_DROP_INDEX)
    LD DE,(A32_DROP_COUNT)
    OR A
    SBC HL,DE
    LD HL,(A32_DROP_INDEX+2)
    LD DE,(A32_DROP_COUNT+2)
    SBC HL,DE
    JR NC,av32_drop_done
    LD HL,A32_DROP_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(A32_DROP_VECTOR)
    LD DE,(A32_DROP_VECTOR+2)
    CALL vec_chunk
    RET C
    PUSH HL
    LD HL,(A32_DROP_INDEX)
    ADD HL,BC
    LD (A32_DROP_INDEX),HL
    JR NC,av32_drop_chunk
    LD HL,(A32_DROP_INDEX+2)
    INC HL
    LD (A32_DROP_INDEX+2),HL
av32_drop_chunk:
    POP HL
    ; A nested DESTROY saves and restores window D and release scratch.
    ; Clear each consumed owner before invoking any child destructor.
av32_drop_element:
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
    JR NZ,av32_drop_element
    JR av32_drop_loop
av32_drop_done:
    LD HL,(A32_DROP_VECTOR)
    LD DE,(A32_DROP_VECTOR+2)
    JP vec_delete
