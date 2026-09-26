; A list-operator frame shares the checked loop stack, but is not a loop target.
; +24 result AV (map/grep), saved $b (sort); +26 previous VALUE_FLOOR;
; +28 captured block result AV; +30 insertion cursor. Low flags 0/1/2=map/grep/sort.
pp_list_enter:
    CALL m20_enter_context
    CP 1
    JP NZ,m20_enter_context_ready
    LD A,(IX+1)
    AND 3
    CP 2
    JP Z,m20_sort_context_error
m20_enter_context_ready:
    LD HL,(LOOP_SP)
    LD DE,LOOP_END
    OR A
    SBC HL,DE
    JP NC,m16_depth_error
    ADD HL,DE
    PUSH HL
    POP IY
    LD B,LOOP_FRAME
    XOR A
m20_clear_frame:
    LD (HL),A
    INC HL
    DJNZ m20_clear_frame
    LD DE,(CURRENT_OP)
    PUSH IY
    POP HL
    CALL m11_write_word
    LD DE,(SCOPE_SP)
    CALL m11_write_word
    LD DE,(CALL_SP)
    LD (IY+16),E
    LD (IY+17),D
    LD DE,(VALUE_FLOOR)
    LD (IY+26),E
    LD (IY+27),D
    CALL m20_enter_context
    LD B,A
    LD A,(IX+1)
    AND 3
    OR 8
    LD (IY+7),A
    LD A,B
    CP 2
    JP NZ,m20_enter_not_list
    SET 6,(IY+7)
m20_enter_not_list:
    OR A
    JP NZ,m20_enter_scalar
    SET 4,(IY+7)
m20_enter_scalar:
    LD HL,(VALUE_SP)
    LD (ARG_END),HL
    CALL m14_mark_pop
    LD (ARG_BEGIN),HL
    LD (IY+4),L
    LD (IY+5),H
    LD A,(MARK_COUNT)
    LD (IY+6),A
    XOR A
    CALL m15_pack_range
    LD (IY+12),L
    LD (IY+13),H
    LD HL,(ARG_BEGIN)
    LD (VALUE_SP),HL
    LD (VALUE_FLOOR),HL
    LD L,(IX+10)
    LD H,(IX+11)
    LD (IY+8),L
    LD (IY+9),H
    CALL m20_take_binding
    LD (IY+10),E
    LD (IY+11),D
    LD A,(IY+7)
    AND 3
    CP 2
    JP NZ,m20_allocate_output
    LD L,(IX+14)
    LD H,(IX+15)
    CALL m20_take_binding
    LD (IY+24),E
    LD (IY+25),D
    LD (IY+14),1
    LD (IY+30),1
    JP m20_frame_ready
m20_allocate_output:
    CALL sv_alloc
    LD (IY+24),L
    LD (IY+25),H
    CALL resolve_sv
    LD (HL),SV_AV
m20_frame_ready:
    LD L,(IX+4)
    LD H,(IX+5)
    LD (IY+20),L
    LD (IY+21),H
    CALL resolve_op
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (IY+18),E
    LD (IY+19),D
    JP m16_enter_ready
; Move binding owner to caller; global bindings exist in the compile metadata.
m20_take_binding:
    CALL binding_slot
    LD E,(HL)
    LD (HL),0
    INC HL
    LD D,(HL)
    LD (HL),0
    RET
; Find the innermost list block belonging to this call. Carry when found.
m20_find_frame:
    LD HL,(LOOP_SP)
m20_find_loop:
    LD DE,LOOP_BASE
    OR A
    SBC HL,DE
    RET Z
    ADD HL,DE
    LD DE,LOOP_FRAME
    OR A
    SBC HL,DE
    PUSH HL
    POP IY
    PUSH HL
    LD L,(IY+16)
    LD H,(IY+17)
    LD DE,(CALL_SP)
    OR A
    SBC HL,DE
    POP HL
    JP Z,m20_find_same_call
    OR A
    RET
m20_find_same_call:
    BIT 3,(IY+7)
    JP Z,m20_find_loop
    SCF
    RET
pp_list_capture:
    CALL m20_find_frame
    JP NC,error_op
    LD HL,(VALUE_SP)
    LD (ARG_END),HL
    LD HL,(VALUE_FLOOR)
    LD (ARG_BEGIN),HL
    BIT 1,(IX+1)
    CALL NZ,m14_mark_pop
    LD A,1
    CALL m15_pack_range
    PUSH HL
    LD L,(IY+28)
    LD H,(IY+29)
    CALL sv_release
    POP HL
    LD (IY+28),L
    LD (IY+29),H
    CALL m15_collect_release
    JP op_next
pp_list_step:
    CALL m16_frame
    LD A,(IY+7)
    AND 3
    CP 2
    JP Z,m20_sort_step
    LD L,(IY+28)
    LD H,(IY+29)
    LD A,H
    OR L
    JP Z,m20_map_next
    LD A,(IY+7)
    AND 3
    JP Z,m20_map_collect
    CALL m14_av_read
    LD HL,(AV_LENGTH)
    LD A,H
    OR L
    JP Z,m20_collected
    DEC HL
    CALL m20_vector_value
    CALL sv_truth
    OR A
    JP Z,m20_collected
    LD L,(IY+12)
    LD H,(IY+13)
    CALL m14_av_read
    LD L,(IY+14)
    LD H,(IY+15)
    DEC HL
    CALL m20_vector_value
    CALL m20_append
    JP m20_collected
m20_map_collect:
    CALL m14_av_read
    LD HL,(AV_VECTOR)
    LD BC,(AV_LENGTH)
m20_map_copy:
    LD A,B
    OR C
    JP Z,m20_collected
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH HL
    PUSH BC
    EX DE,HL
    CALL m20_append
    POP BC
    POP HL
    DEC BC
    JP m20_map_copy
m20_collected:
    LD L,(IY+28)
    LD H,(IY+29)
    LD (IY+28),0
    LD (IY+29),0
    CALL sv_release
m20_map_next:
    LD L,(IY+12)
    LD H,(IY+13)
    CALL m14_av_read
    LD L,(IY+14)
    LD H,(IY+15)
    LD DE,(AV_LENGTH)
    OR A
    SBC HL,DE
    JP NC,m20_finish
    ADD HL,DE
    PUSH HL
    INC HL
    LD (IY+14),L
    LD (IY+15),H
    POP HL
    CALL m20_vector_value
    LD A,H
    OR L
    JP Z,m16_literal_undef
    CALL sv_retain
    JP m16_install_iterator
; Borrowed ID appended to the output AV, retaining its ownership.
m20_append:
    PUSH HL
    LD L,(IY+24)
    LD H,(IY+25)
    CALL m14_av_read
    LD HL,(AV_LENGTH)
    PUSH HL
    INC HL
    CALL m14_av_reserve
    POP HL
    PUSH HL
    INC HL
    CALL m14_av_set_length
    POP HL
    ADD HL,HL
    LD DE,(AV_VECTOR)
    ADD HL,DE
    POP DE
    LD (HL),E
    INC HL
    LD (HL),D
    EX DE,HL
    JP sv_retain
; HL=index in current AV -> borrowed element ID.
m20_vector_value:
    ADD HL,HL
    LD DE,(AV_VECTOR)
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    RET
m20_finish:
    LD L,(IY+24)
    LD H,(IY+25)
    LD A,(IY+7)
    AND 3
    CP 2
    JP NZ,m20_finish_value
    LD L,(IY+12)
    LD H,(IY+13)
m20_finish_value:
    CALL sv_retain
    PUSH HL
    CALL m20_pop_frame
    POP HL
    PUSH HL
    CALL m14_av_read
    BIT 6,(IY+7)
    JP Z,m20_finish_count
    LD HL,(AV_VECTOR)
    LD BC,(AV_LENGTH)
m20_finish_push:
    LD A,B
    OR C
    JP Z,m20_finish_done
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH HL
    PUSH BC
    EX DE,HL
    CALL push_sv
    POP BC
    POP HL
    DEC BC
    JP m20_finish_push
m20_finish_count:
    LD HL,(AV_LENGTH)
    CALL m3_push_number
m20_finish_done:
    POP HL
    CALL sv_release
    JP op_next
; Restore both localized variables before releasing list/result owners.
m20_pop_frame:
    LD L,(IY+26)
    LD H,(IY+27)
    LD (VALUE_FLOOR),HL
    LD L,(IY+8)
    LD H,(IY+9)
    LD C,(IY+10)
    LD B,(IY+11)
    CALL m20_restore_binding
    LD A,(IY+7)
    AND 3
    CP 2
    JP NZ,m20_pop_output
    CALL m20_sort_b_binding
    LD C,(IY+24)
    LD B,(IY+25)
    CALL m20_restore_binding
    JP m20_pop_input
m20_pop_output:
    LD L,(IY+24)
    LD H,(IY+25)
    CALL sv_release
m20_pop_input:
    LD L,(IY+12)
    LD H,(IY+13)
    CALL sv_release
    LD L,(IY+28)
    LD H,(IY+29)
    CALL sv_release
    JP m16_pop_done
m20_restore_binding:
    CALL binding_slot
    LD E,(HL)
    LD (HL),C
    INC HL
    LD D,(HL)
    LD (HL),B
    EX DE,HL
    JP sv_release
m20_sort_b_binding:
    LD L,(IY+0)
    LD H,(IY+1)
    CALL resolve_op
    LD DE,14
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    RET
m20_sort_context_error:
    LD A,E_SORT_CONTEXT
    LD HL,m20_sort_context_msg
    JP m2_fail
m20_sort_context_msg: DB "Z80 sort requires list or void context",0
; Stable insertion sort: adjacent swaps only when left > right. The vector
; owns the original IDs; swapping cells transfers no ownership.
m20_sort_step:
    BIT 4,(IY+7)
    JP NZ,m20_finish
    LD L,(IY+28)
    LD H,(IY+29)
    LD A,H
    OR L
    JP Z,m20_sort_compare
    CALL m14_av_read
    LD HL,(AV_LENGTH)
    LD A,H
    OR L
    JP Z,m20_sort_zero
    DEC HL
    CALL m20_vector_value
    CALL sv_number
m20_sort_zero:
    PUSH HL
    LD L,(IY+28)
    LD H,(IY+29)
    LD (IY+28),0
    LD (IY+29),0
    CALL sv_release
    POP HL
    BIT 7,H
    JP NZ,m20_sort_advance
    LD A,H
    OR L
    JP Z,m20_sort_advance
m20_sort_swap:
    LD L,(IY+12)
    LD H,(IY+13)
    CALL m14_av_read
    LD L,(IY+30)
    LD H,(IY+31)
    DEC HL
    LD (IY+30),L
    LD (IY+31),H
    ADD HL,HL
    LD DE,(AV_VECTOR)
    ADD HL,DE
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    LD (HL),C
    INC HL
    LD D,(HL)
    LD (HL),B
    DEC HL
    DEC HL
    LD (HL),D
    DEC HL
    LD (HL),E
    LD A,(IY+30)
    OR (IY+31)
    JP NZ,m20_sort_compare
m20_sort_advance:
    LD L,(IY+14)
    LD H,(IY+15)
    INC HL
    LD (IY+14),L
    LD (IY+15),H
    LD (IY+30),L
    LD (IY+31),H
m20_sort_compare:
    LD L,(IY+12)
    LD H,(IY+13)
    CALL m14_av_read
    LD L,(IY+14)
    LD H,(IY+15)
    LD DE,(AV_LENGTH)
    OR A
    SBC HL,DE
    JP NC,m20_finish
    LD L,(IY+30)
    LD H,(IY+31)
    PUSH HL
    CALL m20_vector_value
    LD (EXPR_RIGHT_ID),HL
    POP HL
    DEC HL
    CALL m20_vector_value
    LD (EXPR_LEFT_ID),HL
    LD A,(IY+18)
    OR (IY+19)
    JP NZ,m20_sort_block
    CALL m13_string_order
    LD A,C
    CP 2
    JP Z,m20_sort_swap
    JP m20_sort_advance
m20_sort_block:
    CALL sv_alloc
    LD (IY+28),L
    LD (IY+29),H
    CALL resolve_sv
    LD (HL),SV_AV
    LD HL,(EXPR_LEFT_ID)
    CALL sv_retain
    PUSH HL
    LD L,(IY+8)
    LD H,(IY+9)
    CALL binding_slot
    POP BC
    CALL m20_install_cell
    LD HL,(EXPR_RIGHT_ID)
    CALL sv_retain
    PUSH HL
    CALL m20_sort_b_binding
    CALL binding_slot
    POP BC
    CALL m20_install_cell
    LD L,(IY+18)
    LD H,(IY+19)
    RET
m20_install_cell:
    LD E,(HL)
    LD (HL),C
    INC HL
    LD D,(HL)
    LD (HL),B
    EX DE,HL
    JP sv_release
