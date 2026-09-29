; Lists are ranges on the owned value stack, delimited by a separate mark stack.
pp_mark:
    CALL m14_mark_push
    JP op_next
m14_mark_push:
    LD A,(MARK_COUNT)
    CP MARK_CAPACITY
    JP NC,m14_error_mark
    LD L,A
    LD H,0
    INC A
    LD (MARK_COUNT),A
    LD B,A
    LD A,(MARK_HIGH_WATER)
    CP B
    JR NC,m14_mark_peak
    LD A,B
    LD (MARK_HIGH_WATER),A
m14_mark_peak:
    ADD HL,HL
    LD DE,MARK_BASE
    ADD HL,DE
    LD DE,(VALUE_SP)
    LD (HL),E
    INC HL
    LD (HL),D
    RET
m14_mark_pop:
    LD A,(MARK_COUNT)
    OR A
    JP Z,m14_error_mark
    DEC A
    LD (MARK_COUNT),A
    LD L,A
    LD H,0
    ADD HL,HL
    LD DE,MARK_BASE
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    RET
pp_list:
    CALL m14_mark_pop
    CALL m15_list_context
    JP NZ,op_next
    LD (LIST_BEGIN),HL
    LD DE,(VALUE_SP)
    OR A
    SBC HL,DE
    LD HL,0
    JR Z,m14_list_result
    CALL pop_sv
m14_list_result:
    LD (LIST_RESULT),HL
m14_list_release:
    LD HL,(VALUE_SP)
    LD DE,(LIST_BEGIN)
    OR A
    SBC HL,DE
    JR Z,m14_list_done
    CALL pop_sv
    CALL sv_release
    JR m14_list_release
m14_list_done:
    LD HL,(LIST_RESULT)
    CALL push_owned_sv
    JP op_next
pp_lvalue:
    CALL m3_target
    LD HL,(ASSIGN_TARGET)
    CALL push_sv
    JP op_next
pp_avref:
    BIT 2,(IX+1)
    JR Z,m14_avref_ready
    CALL m3_target
    CALL pv_release_value
    LD B,6
    XOR A
m14_avref_clear:
    LD (HL),A
    INC HL
    DJNZ m14_avref_clear
m14_avref_ready:
    CALL m14_array_target
    LD HL,(AV_ID)
    CALL push_sv
    JP op_next
m14_array_target:
    BIT 7,(IX+1)
    JP NZ,m18_indirect_container
    CALL m3_target
    LD (HL),SV_AV
    LD HL,(ASSIGN_TARGET)
; HL=array ID (possibly 0 / undef for an uninitialized capture).
m14_av_read:
    LD (AV_ID),HL
    CALL resolve_sv
    LD (AV_ADDR),HL
    LD A,(HL)
    OR A
    JR Z,m14_av_empty
    CP SV_HV
    JR Z,m17_vector_read
    CP SV_AV
    JP NZ,error_type
m17_vector_read:
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (AV_VECTOR),DE
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (AV_LENGTH),DE
    RET
m14_av_empty:
    LD HL,0
    LD (AV_VECTOR),HL
    LD (AV_LENGTH),HL
    RET
m14_av_binding:
    BIT 7,(IX+1)
    JP NZ,m18_indirect_container
    LD L,(IX+10)
    LD H,(IX+11)
    CALL binding_slot
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    JR m14_av_read
pp_array:
    CALL m14_av_binding
    CALL m15_list_context
    JR NZ,m14_av_list
    LD HL,(AV_LENGTH)
    JP m3_push_number
pp_alast:
    CALL m14_av_binding
    LD HL,(AV_LENGTH)
    DEC HL
    JP m3_push_number
m14_av_list:
    LD HL,0
    LD (AV_INDEX),HL
    LD HL,(AV_VECTOR)
    LD BC,(AV_LENGTH)
m14_av_list_loop:
    LD A,B
    OR C
    JP Z,op_next
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH HL
    PUSH BC
    EX DE,HL
    CALL m15_push_argument_element
    LD HL,(AV_INDEX)
    INC HL
    LD (AV_INDEX),HL
    POP BC
    POP HL
    DEC BC
    JR m14_av_list_loop
; Release a sole-owned heap block, preserving no registers.
m14_free_vector:
    LD A,H
    OR L
    RET Z
    CALL pv_header
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD (HL),0
    INC HL
    LD (HL),0
    LD HL,(HEAP_USED)
    OR A
    SBC HL,BC
    LD (HEAP_USED),HL
    LD HL,(HEAP_LIVE)
    DEC HL
    LD (HEAP_LIVE),HL
    JP pv_coalesce
; Entered from pv_release_value's register-saving prologue. Nested SV release
; may recursively destroy captured arrays, so the walk lives on the CPU stack.
m14_release_array:
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    EX DE,HL
    PUSH HL
m14_release_elements:
    LD A,B
    OR C
    JR Z,m14_release_vector
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH HL
    EX DE,HL
    CALL sv_release
    POP HL
    DEC BC
    JR m14_release_elements
m14_release_vector:
    POP HL
    CALL m14_free_vector
    JP pv_owner_done
; HL=required length, grow capacity geometrically. Live IDs move, never clone.
m14_av_reserve:
    LD (AV_REQUEST),HL
    LD DE,2047
    OR A
    SBC HL,DE
    JP NC,pv_error_capacity
    LD HL,(AV_VECTOR)
    LD A,H
    OR L
    LD BC,0
    JR Z,m14_capacity_known
    CALL pv_header
    LD C,(HL)
    INC HL
    LD B,(HL)
    DEC BC
    DEC BC
    DEC BC
    DEC BC
    SRL B
    RR C
m14_capacity_known:
    LD HL,(AV_REQUEST)
    OR A
    SBC HL,BC
    RET C
    RET Z
    LD H,B
    LD L,C
    LD A,H
    OR L
    JR NZ,m14_capacity_grow
    LD HL,4
m14_capacity_grow:
    LD DE,(AV_REQUEST)
    PUSH HL
    OR A
    SBC HL,DE
    POP HL
    JR NC,m14_capacity_ready
    ADD HL,HL
    JR m14_capacity_grow
m14_capacity_ready:
    LD DE,2047
    PUSH HL
    OR A
    SBC HL,DE
    POP HL
    JR C,m14_capacity_allocate
    LD HL,2046
m14_capacity_allocate:
    ADD HL,HL
    LD (AV_NEW_CAP),HL
    LD B,H
    LD C,L
    CALL pv_alloc
    LD (AV_NEW_VECTOR),HL
    LD BC,(AV_NEW_CAP)
    LD D,H
    LD E,L
    INC DE
    LD (HL),0
    DEC BC
    LDIR
    LD BC,(AV_LENGTH)
    LD A,B
    OR C
    JR Z,m14_capacity_replace
    SLA C
    RL B
    LD HL,(AV_VECTOR)
    LD DE,(AV_NEW_VECTOR)
    LDIR
m14_capacity_replace:
    LD HL,(AV_VECTOR)
    CALL m14_free_vector
    LD HL,(AV_NEW_VECTOR)
    LD (AV_VECTOR),HL
    EX DE,HL
    LD HL,(AV_ADDR)
    INC HL
    INC HL
    LD (HL),E
    INC HL
    LD (HL),D
    RET
m14_av_set_length:
    LD (AV_LENGTH),HL
    EX DE,HL
    LD HL,(AV_ADDR)
    LD BC,4
    ADD HL,BC
    LD (HL),E
    INC HL
    LD (HL),D
    RET
; AV_INDEX -> address of its element ID cell.
m14_av_cell:
    LD HL,(AV_INDEX)
    ADD HL,HL
    LD DE,(AV_VECTOR)
    ADD HL,DE
    RET
pp_element:
    CALL m9_pop_number
    LD (AV_INDEX),HL
    LD A,(IX+1)
    AND 3
    JR Z,m14_element_read
    CALL m14_array_target
    JR m14_element_index
m14_element_read:
    CALL m14_av_binding
m14_element_index:
    LD HL,(AV_INDEX)
    BIT 7,H
    JR Z,m14_element_positive
    LD DE,(AV_LENGTH)
    ADD HL,DE
    BIT 7,H
    JR NZ,m14_element_negative
    LD (AV_INDEX),HL
m14_element_positive:
    LD DE,(AV_LENGTH)
    OR A
    SBC HL,DE
    JR C,m14_element_exists
    BIT 0,(IX+1)
    JR Z,m14_element_undef
    LD HL,(AV_INDEX)
    INC HL
    CALL m14_av_reserve
    LD HL,(AV_INDEX)
    INC HL
    CALL m14_av_set_length
m14_element_exists:
    CALL m14_av_cell
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD A,D
    OR E
    JR NZ,m14_element_value
    BIT 0,(IX+1)
    JR Z,m14_element_undef
    DEC HL
    PUSH HL
    CALL sv_alloc
    EX DE,HL
    POP HL
    LD (HL),E
    INC HL
    LD (HL),D
m14_element_value:
    EX DE,HL
    CALL push_sv
    JP op_next
m14_element_negative:
    BIT 0,(IX+1)
    JP NZ,m14_error_index
m14_element_undef:
    BIT 1,(IX+1)
    JP NZ,m15_new_alias
    LD HL,0
    CALL push_sv
    JP op_next
pp_dup:
    CALL pop_sv
    PUSH HL
    CALL push_sv
    POP HL
    CALL push_owned_sv
    JP op_next
; STORE flags 0: RHS,target; flags 1: target,RHS (compound assignment).
pp_store:
    CALL m16_validate_store
    CALL pop_sv
    PUSH HL
    CALL pop_sv
    POP DE
    BIT 0,(IX+1)
    JR Z,m14_store_ordered
    EX DE,HL
m14_store_ordered:
    LD (TARGET_ID),DE
    CALL m14_copy_value
    CALL sv_release
    LD HL,(TARGET_ID)
    CALL push_owned_sv
    JP op_next
; Borrowed source ID HL, destination ID DE. Preserve source ID.
m14_copy_value:
    PUSH HL
    EX DE,HL
    CALL m15_writable
    PUSH HL
    CALL resolve_sv_raw
    LD A,(HL)
    CP SV_SUBSTR
    JP Z,m19_copy_alias
    POP DE
    POP HL
    PUSH HL
    PUSH DE
    CALL resolve_sv
    CALL pv_retain_value
    POP DE
    PUSH HL
    EX DE,HL
    CALL resolve_sv
    CALL pv_release_value
    EX DE,HL
    POP HL
    CALL sv_copy_payload
    POP HL
    RET
; Freeze the most recent marked RHS before any LHS side effects.
pp_freeze:
    CALL m14_mark_pop
    LD (LIST_CURSOR),HL
    PUSH HL
    CALL m14_mark_push
    POP DE
    LD A,(MARK_COUNT)
    DEC A
    LD L,A
    LD H,0
    ADD HL,HL
    LD BC,MARK_BASE
    ADD HL,BC
    LD (HL),E
    INC HL
    LD (HL),D
m14_freeze_loop:
    LD HL,(LIST_CURSOR)
    LD DE,(VALUE_SP)
    OR A
    SBC HL,DE
    JP Z,op_next
    LD HL,(LIST_CURSOR)
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    PUSH HL
    CALL m11_clone
    EX DE,HL
    LD HL,(LIST_CURSOR)
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    LD (LIST_CURSOR),HL
    POP HL
    CALL sv_release
    JR m14_freeze_loop
; LASSIGN: mark(RHS), RHS snapshots, mark(LHS), writable target IDs.
pp_lassign:
    LD HL,(VALUE_SP)
    LD (LIST_END),HL
    CALL m14_mark_pop
    LD (LIST_LHS),HL
    LD (LIST_CURSOR),HL
    CALL m14_mark_pop
    LD (LIST_BEGIN),HL
    LD (LIST_RHS),HL
    EX DE,HL
    LD HL,(LIST_LHS)
    OR A
    SBC HL,DE
    SRL H
    RR L
    LD (LIST_COUNT),HL
m14_assign_target_loop:
    LD HL,(LIST_CURSOR)
    LD DE,(LIST_END)
    OR A
    SBC HL,DE
    JP Z,m14_assign_complete
    LD HL,(LIST_CURSOR)
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD (LIST_CURSOR),HL
    LD (TARGET_ID),DE
    EX DE,HL
    CALL resolve_sv
    LD A,(HL)
    CP SV_HV
    JP Z,m17_assign_hash
    CP SV_AV
    JR Z,m14_assign_array
    CALL m14_rhs_next
    LD DE,(TARGET_ID)
    CALL m14_copy_value
    JR m14_assign_target_loop
m14_rhs_next:
    LD HL,(LIST_RHS)
    LD DE,(LIST_LHS)
    OR A
    SBC HL,DE
    LD HL,0
    RET Z
    LD HL,(LIST_RHS)
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD (LIST_RHS),HL
    EX DE,HL
    RET
m14_assign_array:
    LD HL,(TARGET_ID)
    CALL m14_av_read
    LD HL,(AV_ADDR)
    CALL pv_release_value
    LD HL,(AV_ADDR)
    INC HL
    INC HL
    LD B,4
    XOR A
m14_assign_clear:
    LD (HL),A
    INC HL
    DJNZ m14_assign_clear
    LD HL,(TARGET_ID)
    CALL m14_av_read
    LD HL,(LIST_LHS)
    LD DE,(LIST_RHS)
    OR A
    SBC HL,DE
    SRL H
    RR L
    LD (AV_NEW_CAP),HL
    PUSH HL
    CALL m14_av_reserve
    POP HL
    CALL m14_av_set_length
    LD HL,0
    LD (AV_INDEX),HL
m14_assign_array_loop:
    LD HL,(AV_INDEX)
    LD DE,(AV_LENGTH)
    OR A
    SBC HL,DE
    JP Z,m14_assign_target_loop
    CALL m14_rhs_next
    CALL sv_retain
    PUSH HL
    CALL m14_av_cell
    POP DE
    LD (HL),E
    INC HL
    LD (HL),D
    LD HL,(AV_INDEX)
    INC HL
    LD (AV_INDEX),HL
    JR m14_assign_array_loop
m14_assign_complete:
    ; RHS owns the snapshots. List result borrows assigned targets and flattens AVs.
    LD HL,(LIST_BEGIN)
    LD (LIST_RHS),HL
m14_assign_release_rhs:
    LD HL,(LIST_RHS)
    LD DE,(LIST_LHS)
    OR A
    SBC HL,DE
    JR Z,m14_assign_return_targets
    CALL m14_rhs_next
    CALL sv_release
    JR m14_assign_release_rhs
m14_assign_return_targets:
    LD HL,(LIST_LHS)
    LD (LIST_CURSOR),HL
m14_assign_return_loop:
    LD HL,(LIST_CURSOR)
    LD DE,(LIST_END)
    OR A
    SBC HL,DE
    JR Z,m14_assign_return_done
    LD HL,(LIST_CURSOR)
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD (LIST_CURSOR),HL
    EX DE,HL
    PUSH HL
    CALL m15_list_context
    JR Z,m14_assign_return_release
    CALL resolve_sv
    LD A,(HL)
    CP SV_HV
    JR Z,m17_assign_return_hv
    CP SV_AV
    JR Z,m14_assign_return_av
    POP HL
    CALL push_owned_sv
    JR m14_assign_return_loop
m17_assign_return_hv:
    POP HL
    PUSH HL
    CALL m14_av_read
    XOR A
    LD (HASH_MODE),A
    CALL m17_hash_list
    JR m14_assign_return_release
m14_assign_return_av:
    POP HL
    PUSH HL
    CALL m14_av_read
    ; pp_array's loop returns op_next; CALL is safe: its HL result is ignored.
    CALL m14_av_list
m14_assign_return_release:
    POP HL
    CALL sv_release
    JR m14_assign_return_loop
m14_assign_return_done:
    CALL m15_list_context
    JR Z,m14_assign_scalar_done
    LD HL,(VALUE_SP)
    LD DE,(LIST_END)
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,(LIST_END)
    LD DE,(LIST_BEGIN)
    LD A,B
    OR C
    JR Z,m14_assign_move_done
    LDIR
m14_assign_move_done:
    LD (VALUE_SP),DE
    JP op_next
m14_assign_scalar_done:
    LD HL,(LIST_BEGIN)
    LD (VALUE_SP),HL
    LD HL,(LIST_COUNT)
    JP m3_push_number
; APUSH: marked argument values followed by an array owner. flag 1=unshift.
pp_apush:
    CALL pop_sv
    LD (TARGET_ID),HL
    CALL m14_av_read
    LD HL,(VALUE_SP)
    LD (LIST_END),HL
    CALL m14_mark_pop
    LD (LIST_BEGIN),HL
    LD (LIST_CURSOR),HL
    EX DE,HL
    LD HL,(LIST_END)
    OR A
    SBC HL,DE
    SRL H
    RR L
    LD (LIST_COUNT),HL
    LD DE,(AV_LENGTH)
    ADD HL,DE
    JP C,pv_error_capacity
    CALL m14_av_reserve
    BIT 0,(IX+1)
    JR Z,m14_push_at_end
    LD HL,(AV_LENGTH)
    ADD HL,HL
    LD B,H
    LD C,L
    LD A,B
    OR C
    JR Z,m14_push_front_ready
    LD DE,(AV_VECTOR)
    ADD HL,DE
    DEC HL
    PUSH HL
    LD HL,(LIST_COUNT)
    ADD HL,HL
    POP DE
    ADD HL,DE
    EX DE,HL
    LDDR
m14_push_front_ready:
    LD HL,0
    JR m14_push_index
m14_push_at_end:
    LD HL,(AV_LENGTH)
m14_push_index:
    LD (AV_INDEX),HL
    LD HL,(AV_LENGTH)
    LD DE,(LIST_COUNT)
    ADD HL,DE
    CALL m14_av_set_length
m14_push_loop:
    LD HL,(LIST_CURSOR)
    LD DE,(LIST_END)
    OR A
    SBC HL,DE
    JR Z,m14_push_done
    LD HL,(LIST_CURSOR)
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD (LIST_CURSOR),HL
    EX DE,HL
    PUSH HL
    CALL m11_clone
    PUSH HL
    CALL m14_av_cell
    POP DE
    LD (HL),E
    INC HL
    LD (HL),D
    POP HL
    CALL sv_release
    LD HL,(AV_INDEX)
    INC HL
    LD (AV_INDEX),HL
    JR m14_push_loop
m14_push_done:
    LD HL,(LIST_BEGIN)
    LD (VALUE_SP),HL
    LD HL,(TARGET_ID)
    CALL sv_release
    LD HL,(AV_LENGTH)
    JP m3_push_number
pp_apop:
    CALL pop_sv
    LD (TARGET_ID),HL
    CALL m14_av_read
    LD HL,(AV_LENGTH)
    LD A,H
    OR L
    LD HL,0
    JR Z,m14_pop_done
    LD HL,(AV_LENGTH)
    DEC HL
    CALL m14_av_set_length
    LD HL,(AV_LENGTH)
    BIT 0,(IX+1)
    JR Z,m14_pop_index
    LD HL,0
m14_pop_index:
    LD (AV_INDEX),HL
    CALL m14_av_cell
    LD E,(HL)
    LD (HL),0
    INC HL
    LD D,(HL)
    LD (HL),0
    PUSH DE
    BIT 0,(IX+1)
    JR Z,m14_pop_ready
    LD HL,(AV_LENGTH)
    ADD HL,HL
    LD B,H
    LD C,L
    LD A,B
    OR C
    JR Z,m14_pop_ready
    LD HL,(AV_VECTOR)
    LD D,H
    LD E,L
    INC HL
    INC HL
    LDIR
    XOR A
    LD (DE),A
    INC DE
    LD (DE),A
m14_pop_ready:
    POP HL
m14_pop_done:
    PUSH HL
    LD HL,(TARGET_ID)
    CALL sv_release
    POP HL
    CALL push_owned_sv
    JP op_next
m14_error_index:
    LD A,E_ARRAY_INDEX
    LD HL,m14_msg_index
    JP m2_fail
m14_error_mark:
    LD A,E_MARK
    LD HL,m14_msg_mark
    JP m2_fail
m14_msg_index: DB "Z80 array index out of range",0
m14_msg_mark: DB "Z80 list mark stack error",0
; Dynamic output setup leaves cursor at the marked start, including empty lists.
m14_output_range:
    LD HL,(VALUE_SP)
    LD (PRINT_END),HL
    CALL m14_mark_pop
    LD (PRINT_CURSOR),HL
    LD (VALUE_SP),HL
    LD HL,0
    LD (OUTPUT_OWNER),HL
    RET
m14_update_target:
    BIT 3,(IX+1)
    JP Z,m3_target
    CALL pop_sv
    CALL m15_owned_writable
    LD (ASSIGN_TARGET),HL
    JP resolve_sv
m14_update_result:
    BIT 3,(IX+1)
    RET Z
    BIT 1,(IX+1)
    LD HL,(ASSIGN_TARGET)
    JR Z,m14_update_push
    CALL sv_release
    LD HL,(UPDATE_OLD)
m14_update_push:
    CALL push_owned_sv
    POP HL
    JP op_next
; Save mark depth outside the existing call frame (byte 13 already tracks an
; unspecified implicit return). Return releases marks owned by the callee only.
m14_save_marks:
    LD HL,(CALL_SP)
    LD DE,CALL_BASE
    OR A
    SBC HL,DE
    LD B,5
m14_mark_frame_shift:
    SRL H
    RR L
    DJNZ m14_mark_frame_shift
    LD DE,CALL_MARKS
    ADD HL,DE
    LD A,(MARK_COUNT)
    LD (HL),A
    RET
m14_restore_marks:
    LD HL,(CALL_SP)
    LD DE,CALL_BASE+CALL_FRAME
    OR A
    SBC HL,DE
    LD B,5
m14_restore_frame_shift:
    SRL H
    RR L
    DJNZ m14_restore_frame_shift
    LD DE,CALL_MARKS
    ADD HL,DE
    LD A,(HL)
    LD (MARK_COUNT),A
    RET

m19_copy_alias:
    POP DE
    POP DE
    PUSH DE
    CALL m19_write_alias
    POP HL
    RET
