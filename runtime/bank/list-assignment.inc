; Prepared list ranges stay on the owned value stack while targets execute.
; Pack creates a private AV in RIGHT: clone=1 takes scalar snapshots, clone=0
; retains the already frozen RHS owners. RESULT is the in-flight element.
X32_PACK_BEGIN EQU 0xC0D0
X32_PACK_END EQU 0xC0D4
X32_PACK_INDEX EQU 0xC0D8
X32_PACK_CLONE EQU 0xC0DC
X32_ASSIGN_BEGIN EQU 0xC0E0
X32_ASSIGN_LHS EQU 0xC0E4
X32_ASSIGN_END EQU 0xC0E8
X32_ASSIGN_RHS EQU 0xC0EC
X32_ASSIGN_CURSOR EQU 0xC0F0
X32_ASSIGN_COUNT EQU 0xC0F4
X32_ASSIGN_TARGET EQU 0xC0F8
X32_ENUM_STACK EQU 0xC0FC
; Borrowed indices only. Original RHS owners stay in X32_VALUES, including
; while target expressions call another sub or perform nested assignments.
X32_ASSIGN_ORIGINAL EQU 0xC334
X32_ASSIGN_ORIGIN_END EQU 0xC338
X32_ASSIGN_ORIGIN_CURSOR EQU 0xC33C
X32_ASSIGN_RHS_END EQU 0xC340

run32_pack:
    LD HL,X32_RIGHT
    CALL run32_clear_owner
    RET C
    CALL av32_new
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    CALL av32_load
    RET C
    LD HL,(X32_PACK_END)
    LD BC,(X32_PACK_BEGIN)
    OR A
    SBC HL,BC
    LD (VC_COUNT),HL
    LD HL,(X32_PACK_END+2)
    LD BC,(X32_PACK_BEGIN+2)
    SBC HL,BC
    JP C,mm_range
    LD (VC_COUNT+2),HL
    LD HL,(A32_VECTOR)
    LD DE,(A32_VECTOR+2)
    CALL vec_resize
    RET C
    LD HL,X32_PACK_BEGIN
    LD DE,X32_PACK_INDEX
    LD BC,4
    LDIR
run32_pack_next:
    LD HL,(X32_PACK_INDEX)
    LD DE,(X32_PACK_END)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    JR NZ,run32_pack_item
    LD HL,(X32_PACK_INDEX+2)
    LD DE,(X32_PACK_END+2)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    RET Z
run32_pack_item:
    LD HL,X32_PACK_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    LD A,(X32_PACK_CLONE)
    CP 2
    JR Z,run32_pack_argument
    XOR A
    CALL alias32_resolve
    RET C
    LD A,(X32_PACK_CLONE)
    OR A
    JR Z,run32_pack_retain
    CP 3
    JR Z,run32_pack_return
    CALL sv32_clone
    JR run32_pack_owned
run32_pack_return:
    CALL call32_copy
    JR run32_pack_owned
run32_pack_argument:
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,run32_pack_argument_present
    ; A value-list undef is a value, not a writable hole in the new AV.
    CALL sv32_new
    RET C
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    INC HL
    LD (HL),128
    POP HL
    POP DE
    JR run32_pack_owned
run32_pack_argument_present:
    PUSH DE
    PUSH HL
    CALL sv32_view
    JR C,run32_pack_argument_failed
    INC HL
    BIT 6,(HL)
    POP HL
    POP DE
    JR Z,run32_pack_retain
    CALL sv32_clone
    JR run32_pack_owned
run32_pack_argument_failed:
    POP HL
    POP DE
    RET
run32_pack_retain:
    CALL sv32_retain
run32_pack_owned:
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,(X32_PACK_INDEX)
    LD BC,(X32_PACK_BEGIN)
    OR A
    SBC HL,BC
    LD (A32_INDEX),HL
    LD HL,(X32_PACK_INDEX+2)
    LD BC,(X32_PACK_BEGIN+2)
    SBC HL,BC
    LD (A32_INDEX+2),HL
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL av32_set
    RET C
    LD HL,X32_RESULT
    CALL run32_clear_owner
    RET C
    LD HL,X32_PACK_INDEX
    CALL run32_inc_cell
    RET C
    JR run32_pack_next
run32_inc_cell:
    INC (HL)
    JR NZ,run32_inc_done
    INC HL
    INC (HL)
    JR NZ,run32_inc_done
    INC HL
    INC (HL)
    JR NZ,run32_inc_done
    INC HL
    INC (HL)
    JP Z,buf_overflow
run32_inc_done:
    XOR A
    RET
run32_apush:
    CALL run32_pop_left
    RET C
    XOR A
    CALL alias32_resolve
    RET C
    LD (X32_CONTAINER),HL
    LD (X32_CONTAINER+2),DE
    CALL av32_load
    RET C
    CALL run32_mark_pop
    RET C
    LD A,(X32_OP+2)
    AND 1
    JR NZ,run32_apush_mutable
    LD HL,(X32_LIST_END)
    LD DE,(X32_LIST_BEGIN)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    JR NZ,run32_apush_mutable
    LD HL,(X32_LIST_END+2)
    LD DE,(X32_LIST_BEGIN+2)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    JR Z,run32_apush_result
run32_apush_mutable:
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    CALL av32_mutable
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_PACK_BEGIN
    LD BC,8
    LDIR
    LD A,1
    LD (X32_PACK_CLONE),A
    CALL run32_pack
    RET C
    LD HL,X32_RIGHT
    LD DE,CT32_DONOR
    LD BC,4
    LDIR
    LD A,(X32_OP+2)
    AND 1
    LD (CT32_FRONT),A
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    CALL av32_insert_owned
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
run32_apush_result:
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    CALL av32_length
    RET C
    JP run39_count

run32_lassign:
    CALL alast42_list_resume
    OR A
    JP NZ,run42_assign_after_warning
    CALL run32_mark_pop
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_ASSIGN_LHS
    LD BC,8
    LDIR
    CALL run32_mark_pop
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_ASSIGN_BEGIN
    LD BC,4
    LDIR
    LD HL,X32_LIST_BEGIN
    LD DE,X32_ASSIGN_RHS
    LD BC,4
    LDIR
    LD HL,X32_ASSIGN_LHS
    LD DE,X32_ASSIGN_RHS_END
    LD BC,4
    LDIR
    LD HL,X32_ASSIGN_LHS
    LD DE,X32_ASSIGN_CURSOR
    LD BC,4
    LDIR
    LD HL,(X32_ASSIGN_LHS)
    LD BC,(X32_ASSIGN_BEGIN)
    OR A
    SBC HL,BC
    LD (X32_ASSIGN_COUNT),HL
    LD HL,(X32_ASSIGN_LHS+2)
    LD BC,(X32_ASSIGN_BEGIN+2)
    SBC HL,BC
    JP C,run32_mark_error
    LD (X32_ASSIGN_COUNT+2),HL
    LD A,(X32_OP+2)
    AND 2
    JR Z,run32_assign_next
run32_assign_freeze_late:
    LD HL,X32_ASSIGN_BEGIN
    LD DE,X32_LIST_BEGIN
    LD BC,4
    LDIR
    LD HL,X32_ASSIGN_LHS
    LD DE,X32_LIST_END
    LD BC,4
    LDIR
    LD A,(X32_OP+2)
    AND 1
    JR Z,run32_assign_freeze_in_place
    LD HL,X32_ASSIGN_BEGIN
    LD DE,X32_ASSIGN_ORIGINAL
    LD BC,4
    LDIR
    LD HL,X32_ASSIGN_LHS
    LD DE,X32_ASSIGN_ORIGIN_END
    LD BC,4
    LDIR
    LD HL,X32_ASSIGN_END
    LD DE,X32_ASSIGN_RHS
    LD BC,4
    LDIR
run32_assign_freeze_in_place:
    CALL run32_freeze_range
    RET C
    LD A,(X32_OP+2)
    AND 1
    JR Z,run32_assign_next
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_length
    RET C
    LD (X32_ASSIGN_RHS_END),HL
    LD (X32_ASSIGN_RHS_END+2),DE
run32_assign_next:
    CALL run32_assign_target
    RET C
    JR Z,run32_assign_finished
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,run32_assign_writable
    LD A,(X32_OP+2)
    AND 1
    JP Z,sv32_assign_readonly
    CALL run32_rhs_next
    RET C
    JR run32_assign_next
run32_assign_writable:
    LD A,1
    CALL alias32_resolve
    RET C
    LD (X32_TARGET),HL
    LD (X32_TARGET+2),DE
    CALL alast42_list_warning
    RET C
    OR A
    RET NZ
run42_assign_after_warning:
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_AV
    JR Z,run32_assign_array
    CP V32_HV
    JP Z,run32_assign_hash
    CALL run32_rhs_next
    RET C
    XOR A
    CALL alias32_resolve
    RET C
    LD (V32_SOURCE_ID),HL
    LD (V32_SOURCE_ID+2),DE
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_assign
    RET C
    JR run32_assign_next
run32_assign_array:
    LD HL,X32_ASSIGN_RHS
    LD DE,X32_PACK_BEGIN
    LD BC,4
    LDIR
    LD HL,X32_ASSIGN_RHS_END
    LD DE,X32_PACK_END
    LD BC,4
    LDIR
    XOR A
    LD (X32_PACK_CLONE),A
    CALL run32_pack
    RET C
run32_assign_replace_collection:
    LD HL,X32_RIGHT
    LD DE,CT32_DONOR
    LD BC,4
    LDIR
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL collection32_exchange
    RET C
    LD HL,X32_RIGHT
    CALL run32_clear_owner
    RET C
    LD HL,X32_ASSIGN_RHS_END
    LD DE,X32_ASSIGN_RHS
    LD BC,4
    LDIR
    JR run32_assign_next
; Return the next LHS value, borrowing its owner still on the value stack.
; End is signalled with Z, not an ID. ID 0 is a placeholder only when the
; compiler has selected the original-RHS form (flag bit 0).
run32_assign_target:
    LD HL,(X32_ASSIGN_CURSOR)
    LD DE,(X32_ASSIGN_END)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    JR NZ,run32_assign_target_get
    LD HL,(X32_ASSIGN_CURSOR+2)
    LD DE,(X32_ASSIGN_END+2)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    JP Z,av32_absent
run32_assign_target_get:
    LD HL,X32_ASSIGN_CURSOR
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    LD (X32_ASSIGN_TARGET),HL
    LD (X32_ASSIGN_TARGET+2),DE
    PUSH DE
    PUSH HL
    LD HL,X32_ASSIGN_CURSOR
    CALL run32_inc_cell
    POP HL
    POP DE
    RET C
    LD A,1
    OR A
    RET
run32_rhs_next:
    LD HL,(X32_ASSIGN_RHS)
    LD DE,(X32_ASSIGN_RHS_END)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    JR NZ,run32_rhs_get
    LD HL,(X32_ASSIGN_RHS+2)
    LD DE,(X32_ASSIGN_RHS_END+2)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    JP Z,av32_absent
run32_rhs_get:
    LD HL,X32_ASSIGN_RHS
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    PUSH DE
    PUSH HL
    LD HL,X32_ASSIGN_RHS
    CALL run32_inc_cell
    POP HL
    POP DE
    RET
run32_assign_finished:
    CALL run32_list_context
    RET C
    JR Z,run32_assign_scalar
    CALL av32_new
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD (X32_ENUM_STACK),HL
    LD (X32_ENUM_STACK+2),DE
    LD HL,X32_ASSIGN_LHS
    LD DE,X32_ASSIGN_CURSOR
    LD BC,4
    LDIR
    LD HL,X32_ASSIGN_ORIGINAL
    LD DE,X32_ASSIGN_ORIGIN_CURSOR
    LD BC,4
    LDIR
run32_assign_collect:
    CALL run32_assign_target
    RET C
    JR Z,run32_assign_collected
    LD A,(X32_OP+2)
    AND 1
    JR Z,run32_assign_collect_value
    CALL run32_assign_original_next
    RET C
    LD BC,(X32_ASSIGN_TARGET)
    LD A,B
    OR C
    LD BC,(X32_ASSIGN_TARGET+2)
    OR B
    OR C
    JR NZ,run32_assign_collect_target
    CALL run32_enum_borrowed
    RET C
    JR run32_assign_collect
run32_assign_collect_target:
    LD HL,(X32_ASSIGN_TARGET)
    LD DE,(X32_ASSIGN_TARGET+2)
run32_assign_collect_value:
    XOR A
    CALL alias32_resolve
    RET C
    LD (X32_CONTAINER),HL
    LD (X32_CONTAINER+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_AV
    JR Z,run32_assign_collect_array
    CP V32_HV
    JR Z,run32_assign_collect_hash_rest
    LD HL,(X32_ASSIGN_TARGET)
    LD DE,(X32_ASSIGN_TARGET+2)
    CALL run32_enum_borrowed
    RET C
    JR run32_assign_collect
run32_assign_collect_array:
    CALL run32_assign_original_rest
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    CALL av32_length
    RET C
    LD (X32_ARRAY_LENGTH),HL
    LD (X32_ARRAY_LENGTH+2),DE
    CALL run32_array_enumerate
    RET C
    JR run32_assign_collect
run32_assign_collect_hash_rest:
    CALL run32_assign_original_rest
    JP run32_assign_collect_hash
run32_assign_original_rest:
    LD HL,X32_ASSIGN_ORIGIN_END
    LD DE,X32_ASSIGN_ORIGIN_CURSOR
    LD BC,4
    LDIR
    RET
; Consume one original RHS slot, borrowing it without changing readonly or
; aliases. An exhausted RHS supplies the shared undef ID and no new owner.
run32_assign_original_next:
    LD HL,(X32_ASSIGN_ORIGIN_CURSOR)
    LD DE,(X32_ASSIGN_ORIGIN_END)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    JR NZ,run32_assign_original_get
    LD HL,(X32_ASSIGN_ORIGIN_CURSOR+2)
    LD DE,(X32_ASSIGN_ORIGIN_END+2)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    JP Z,av32_absent
run32_assign_original_get:
    LD HL,X32_ASSIGN_ORIGIN_CURSOR
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    PUSH DE
    PUSH HL
    LD HL,X32_ASSIGN_ORIGIN_CURSOR
    CALL run32_inc_cell
    POP HL
    POP DE
    RET
run32_assign_collected:
    CALL run32_assign_truncate
    RET C
    LD HL,X32_EXTRA
    LD DE,CT32_DONOR
    LD BC,4
    LDIR
    XOR A
    LD (CT32_FRONT),A
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    JP av32_insert_owned
run32_assign_scalar:
    CALL run32_assign_truncate
    RET C
    LD HL,(X32_ASSIGN_COUNT)
    LD DE,(X32_ASSIGN_COUNT+2)
    JP run39_count
run32_assign_truncate:
    LD HL,X32_ASSIGN_BEGIN
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    JP stack32_truncate

run32_enum_borrowed:
    LD (ST32_VALUE),HL
    LD (ST32_VALUE+2),DE
    LD HL,(X32_ENUM_STACK)
    LD DE,(X32_ENUM_STACK+2)
    JP stack32_push
run32_enum_owned:
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD (ST32_VALUE),HL
    LD (ST32_VALUE+2),DE
    LD HL,(X32_ENUM_STACK)
    LD DE,(X32_ENUM_STACK+2)
    CALL stack32_push_owned
    RET C
    LD HL,0
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),HL
    XOR A
    RET
