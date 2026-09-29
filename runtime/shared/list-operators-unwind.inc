; Controls may leave map/grep, but cannot cross a sort comparator boundary.
m20_control_frame:
    LD A,(IY+7)
    AND 3
    CP 2
    JP Z,m16_outside_error
    CALL m16_unwind
    CALL m20_pop_frame
    JP m16_control_find
; Search through map/grep/ordinary loops to the nearest sort in this sub.
m20_find_sort:
    LD HL,(LOOP_SP)
m20_sort_find_loop:
    CALL m20_find_loop
    RET NC
    LD A,(IY+7)
    AND 3
    CP 2
    JR Z,m20_found_sort
    PUSH IY
    POP HL
    JR m20_sort_find_loop
m20_found_sort:
    SCF
    RET
m20_expression_context:
    PUSH BC
    PUSH DE
    PUSH HL
    PUSH IY
    CALL m20_find_sort
    LD A,1
    JR C,m20_expression_ready
    CALL m15_current_context
m20_expression_ready:
    POP IY
    POP HL
    POP DE
    POP BC
    RET
m20_return_check:
    CALL m20_find_sort
    JP NC,m20_normal_return
    PUSH IY
    POP HL
    LD (LIST_SORT_B),HL
    LD HL,(VALUE_SP)
    LD (ARG_END),HL
    CALL m14_mark_pop
    LD (ARG_BEGIN),HL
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
m20_return_unwind:
    CALL m16_frame
    CALL m16_unwind
    PUSH IY
    POP HL
    LD DE,(LIST_SORT_B)
    OR A
    SBC HL,DE
    JR Z,m20_return_ready
    CALL m16_pop_loop
    JR m20_return_unwind
m20_return_ready:
    LD L,(IY+20)
    LD H,(IY+21)
    RET
m20_enter_context:
    BIT 5,(IX+1)
    JR NZ,m20_expression_context
    BIT 6,(IX+1)
    LD A,2
    RET NZ
    BIT 4,(IX+1)
    LD A,0
    RET NZ
    INC A
    RET
m20_want_context:
    CALL m20_find_sort
    JP NC,m15_current_context
    XOR A
    RET
m20_block_start:
    BIT 4,(IX+1)
    RET Z
    CALL m20_find_frame
    JP NC,error_op
    JR m20_empty_capture
m20_empty_capture:
    LD L,(IY+28)
    LD H,(IY+29)
    CALL sv_release
    CALL sv_alloc
    LD (IY+28),L
    LD (IY+29),H
    CALL resolve_sv
    LD (HL),SV_AV
    RET
; Tail condition values survive the branch which has no selected body.
m20_capture_one:
    PUSH AF
    PUSH BC
    PUSH DE
    PUSH HL
    PUSH IY
    PUSH HL
    CALL m20_find_frame
    JP NC,error_op
    CALL m20_empty_capture
    LD L,(IY+28)
    LD H,(IY+29)
    CALL m14_av_read
    LD HL,1
    CALL m14_av_reserve
    LD HL,1
    CALL m14_av_set_length
    POP HL
    CALL m11_clone
    LD DE,(AV_VECTOR)
    EX DE,HL
    LD (HL),E
    INC HL
    LD (HL),D
    POP IY
    POP HL
    POP DE
    POP BC
    POP AF
    RET
m20_capture_warn:
    CALL sv_alloc
    PUSH HL
    CALL resolve_sv
    LD DE,1
    CALL m3_write_iv
    POP HL
    CALL m20_capture_one
    JP sv_release
