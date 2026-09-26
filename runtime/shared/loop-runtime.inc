; Resident loop frames own the saved iterator binding and the iteration list.
; IY addresses the active frame; IX remains the currently executed OP.
m16_loop_init:
    LD HL,M16_STATE_BASE
    LD DE,M16_STATE_BASE+1
    LD BC,M16_STATE_END-M16_STATE_BASE-1
    LD (HL),0
    LDIR
    LD HL,LOOP_BASE
    LD (LOOP_SP),HL
    LD (LOOP_HIGH_WATER),HL
    RET
m16_frame:
    LD HL,(LOOP_SP)
    LD DE,LOOP_FRAME
    OR A
    SBC HL,DE
    PUSH HL
    POP IY
    RET
pp_loop_enter:
    LD HL,(LOOP_SP)
    LD DE,LOOP_END
    OR A
    SBC HL,DE
    JP NC,m16_depth_error
    ADD HL,DE
    PUSH HL
    POP IY
    LD DE,(CURRENT_OP)
    CALL m11_write_word
    LD DE,(SCOPE_SP)
    CALL m11_write_word
    LD DE,(VALUE_SP)
    CALL m11_write_word
    LD A,(MARK_COUNT)
    LD (HL),A
    INC HL
    LD A,(IX+1)
    LD (HL),A
    INC HL
    LD B,8
    XOR A
m16_clear_frame:
    LD (HL),A
    INC HL
    DJNZ m16_clear_frame
    LD DE,(CALL_SP)
    CALL m11_write_word
    ; +18 body, +20 next, +22 exit.
    BIT 0,(IX+1)
    JP NZ,m16_enter_for
    LD E,(IX+10)
    LD D,(IX+11)
    LD (IY+20),E
    LD (IY+21),D
    LD E,(IX+14)
    LD D,(IX+15)
    LD (IY+22),E
    LD (IY+23),D
    LD L,(IX+6)
    LD H,(IX+7)
    BIT 2,(IX+1)
    JP NZ,m16_enter_body
    CALL resolve_op
    LD DE,4
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
m16_enter_body:
    LD (IY+18),L
    LD (IY+19),H
    JP m16_enter_ready
m16_enter_for:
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
    LD L,(IX+10)
    LD H,(IX+11)
    LD (IY+8),L
    LD (IY+9),H
    CALL binding_slot
    LD E,(HL)
    LD (HL),0
    INC HL
    LD D,(HL)
    LD (HL),0
    LD (IY+10),E
    LD (IY+11),D
    LD L,(IX+14)
    LD H,(IX+15)
    LD (IY+20),L
    LD (IY+21),H
    CALL resolve_op
    LD DE,4
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (IY+22),E
    LD (IY+23),D
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (IY+18),E
    LD (IY+19),D
m16_enter_ready:
    LD HL,(LOOP_SP)
    LD DE,LOOP_FRAME
    ADD HL,DE
    LD (LOOP_SP),HL
    LD DE,(LOOP_HIGH_WATER)
    PUSH HL
    OR A
    SBC HL,DE
    POP HL
    JP C,op_next
    LD (LOOP_HIGH_WATER),HL
    JP op_next
pp_iter:
    CALL m16_frame
    LD L,(IY+12)
    LD H,(IY+13)
    CALL m14_av_read
    LD L,(IY+14)
    LD H,(IY+15)
    LD DE,(AV_LENGTH)
    OR A
    SBC HL,DE
    JP NC,op_next
    ADD HL,DE
    PUSH HL
    INC HL
    LD (IY+14),L
    LD (IY+15),H
    POP HL
    ADD HL,HL
    LD DE,(AV_VECTOR)
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    LD A,H
    OR L
    JP Z,m16_literal_undef
    CALL sv_retain
    JP m16_install_iterator
m16_literal_undef:
    CALL sv_alloc
    PUSH HL
    CALL resolve_sv_raw
    INC HL
    LD (HL),128
    POP HL
m16_install_iterator:
    PUSH HL
    LD L,(IY+8)
    LD H,(IY+9)
    CALL binding_slot
    LD E,(HL)
    INC HL
    LD D,(HL)
    DEC HL
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    EX DE,HL
    CALL sv_release
    LD L,(IY+18)
    LD H,(IY+19)
    RET
; Release statement temporaries, then scopes exited by a control transfer.
m16_unwind:
    LD HL,(VALUE_SP)
    LD E,(IY+4)
    LD D,(IY+5)
    OR A
    SBC HL,DE
    JP Z,m16_unwind_scopes
    JP C,error_underflow
    CALL pop_sv
    CALL sv_release
    JP m16_unwind
m16_unwind_scopes:
    LD A,(IY+6)
    LD (MARK_COUNT),A
    LD HL,(SCOPE_SP)
    LD E,(IY+2)
    LD D,(IY+3)
    OR A
    SBC HL,DE
    RET Z
    JP C,m3_error_scope
    CALL pp_leave
    JP m16_unwind_scopes
; Detach the alias before restoring the caller's original binding.
m16_pop_loop:
    CALL m16_frame
    BIT 3,(IY+7)
    JP NZ,m20_pop_frame
    BIT 0,(IY+7)
    JP Z,m16_pop_done
    LD L,(IY+8)
    LD H,(IY+9)
    CALL binding_slot
    LD E,(HL)
    INC HL
    LD D,(HL)
    DEC HL
    LD A,(IY+10)
    LD (HL),A
    INC HL
    LD A,(IY+11)
    LD (HL),A
    EX DE,HL
    CALL sv_release
    LD L,(IY+12)
    LD H,(IY+13)
    CALL sv_release
m16_pop_done:
    PUSH IY
    POP HL
    LD (LOOP_SP),HL
    RET
pp_loop_exit:
    CALL m16_frame
    BIT 4,(IY+7)
    JP NZ,m11_error_unspecified
    CALL m16_unwind
    BIT 2,(IY+7)
    CALL Z,m11_unspecified_result
    CALL m16_pop_loop
    JP op_next
; On return, restore loop-local aliases before restoring the saved pads.
m16_return_loops:
    LD HL,(LOOP_SP)
    LD DE,LOOP_BASE
    OR A
    SBC HL,DE
    RET Z
    CALL m16_frame
    LD L,(IY+16)
    LD H,(IY+17)
    LD DE,(CALL_SP)
    OR A
    SBC HL,DE
    RET NZ
    CALL m16_pop_loop
    JP m16_return_loops
pp_loop_control:
    LD A,(IX+1)
    LD (LOOP_CONTROL),A
m16_control_find:
    LD HL,(LOOP_SP)
    LD DE,LOOP_BASE
    OR A
    SBC HL,DE
    JP Z,m16_outside_error
    CALL m16_frame
m16_control_target:
    LD L,(IY+16)
    LD H,(IY+17)
    LD DE,(CALL_SP)
    OR A
    SBC HL,DE
    JP Z,m16_control_in_call
    ; Perl permits an unlabelled control to unwind intervening sub calls.
    CALL m11_frame
    LD DE,12
    ADD HL,DE
    LD (HL),0
    INC HL
    LD (HL),0
    CALL pp_leavesub
    CALL pop_sv
    CALL sv_release
    JP m16_control_find
m16_control_in_call:
    BIT 3,(IY+7)
    JP NZ,m20_control_frame
    ; Unwind calls before touching a caller's modifier frame or scopes.
    BIT 1,(IY+7)
    JP Z,m16_control_reached
    CALL m16_unwind
    CALL m16_pop_loop
    JP m16_control_find
m16_control_reached:
    CALL m16_unwind
    CALL m11_block_result
    LD A,(LOOP_CONTROL)
    OR A
    JP Z,m16_control_last
    CP 1
    JP Z,m16_control_next
    LD L,(IY+18)
    LD H,(IY+19)
    RET
m16_control_next:
    LD L,(IY+20)
    LD H,(IY+21)
    RET
m16_control_last:
    LD L,(IY+22)
    LD H,(IY+23)
    RET
m16_outside_error:
    LD A,(LOOP_CONTROL)
    LD HL,m16_msg_last
    OR A
    JP Z,m16_outside_selected
    LD HL,m16_msg_next
    CP 1
    JP Z,m16_outside_selected
    LD HL,m16_msg_redo
m16_outside_selected:
    LD A,E_LOOP_OUTSIDE
    JP m2_fail
m16_depth_error:
    LD A,E_LOOP_DEPTH
    LD HL,m16_msg_depth
    JP m2_fail
m16_msg_last: DB "Can't ",34,"last",34," outside a loop block",0
m16_msg_next: DB "Can't ",34,"next",34," outside a loop block",0
m16_msg_redo: DB "Can't ",34,"redo",34," outside a loop block",0
m16_msg_depth: DB "Z80 loop stack capacity error",0

; Validate while both owners are still visible on the value stack.
m16_validate_store:
    LD HL,(VALUE_SP)
    DEC HL
    DEC HL
    BIT 0,(IX+1)
    JP Z,m16_store_top
    DEC HL
    DEC HL
m16_store_top:
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    JP m15_writable
