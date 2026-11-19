; Dynamic loop frames use a context-owned vector. A frame owns the displaced
; iterator SV and the input AV; all OP/binding IDs borrow from the active unit.
; Frame64: enter0, scopes4, value floor8, marks12, flags16, binding20,
; saved SV24, input AV28, index32, call depth36, body40, next44, exit48,
; reserved52..63. Language control flow never keeps a CPU CALL pending.
X32_LOOPS EQU 0xC2A8
LP32_INDEX EQU 0xC2AC
LP32_DEPTH EQU 0xC2B0
LP32_CONTROL EQU 0xC2B4
LP32_FRAME EQU 0xC2C0
LP32_BINDING EQU 0xC300
LP32_VALUE EQU 0xC304
MM_E_LOOP_OUTSIDE EQU 25
MM_E_LOOP_STATE EQU 26

loop32_length:
    LD HL,(X32_LOOPS)
    LD DE,(X32_LOOPS+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP vec_length
loop32_call_depth:
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP vec_length
loop32_top:
    CALL loop32_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,loop32_bad_state
    LD A,H
    OR L
    DEC HL
    JR NZ,loop32_top_index
    DEC DE
loop32_top_index:
    LD (LP32_INDEX),HL
    LD (LP32_INDEX+2),DE
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(X32_LOOPS)
    LD DE,(X32_LOOPS+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,LP32_FRAME
    LD BC,64
    LDIR
    XOR A
    RET
loop32_write:
    LD HL,LP32_FRAME
    LD DE,VC_ITEM
    LD BC,64
    LDIR
    LD HL,LP32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_LOOPS)
    LD DE,(X32_LOOPS+2)
    JP vec_write
loop32_bad_state:
    LD A,MM_E_LOOP_STATE
    SCF
    RET

run32_loop_enter:
    LD HL,(X32_LOOPS)
    LD DE,(X32_LOOPS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,loop32_initialize
    LD BC,64
    CALL vec_new
    RET C
    LD (X32_LOOPS),HL
    LD (X32_LOOPS+2),DE
loop32_initialize:
    LD HL,LP32_FRAME
    LD DE,LP32_FRAME+1
    LD BC,63
    LD (HL),0
    LDIR
    LD HL,X32_CURRENT
    LD DE,LP32_FRAME
    LD BC,4
    LDIR
    LD A,(X32_OP+2)
    LD (LP32_FRAME+16),A
    CALL loop32_call_depth
    RET C
    LD (LP32_FRAME+36),HL
    LD (LP32_FRAME+38),DE
    LD HL,(X32_SCOPES)
    LD DE,(X32_SCOPES+2)
    CALL vec_length
    RET C
    LD (LP32_FRAME+4),HL
    LD (LP32_FRAME+6),DE
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_length
    RET C
    LD (LP32_FRAME+8),HL
    LD (LP32_FRAME+10),DE
    LD A,(LP32_FRAME+16)
    AND 1
    JP NZ,loop32_enter_foreach
    LD HL,X32_OP+16
    LD DE,LP32_FRAME+44
    LD BC,4
    LDIR
    LD HL,X32_OP+24
    LD DE,LP32_FRAME+48
    LD BC,4
    LDIR
    LD HL,X32_OP+8
    LD DE,LP32_FRAME+40
    LD BC,4
    LDIR
    LD A,(LP32_FRAME+16)
    AND 4
    JP NZ,loop32_enter_marks
    LD HL,(LP32_FRAME+40)
    LD DE,(LP32_FRAME+42)
    CALL loop32_op
    RET C
    LD DE,4
    ADD HL,DE
    LD DE,LP32_FRAME+40
    LD BC,4
    LDIR
    JP loop32_enter_marks
loop32_enter_foreach:
    CALL run32_mark_pop
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,LP32_FRAME+8
    LD BC,4
    LDIR
    LD HL,X32_LIST_BEGIN
    LD DE,X32_PACK_BEGIN
    LD BC,8
    LDIR
    ; Foreach aliases, like call arguments, preserve delayed element and
    ; substr lvalues, and copy only folded mutable temporaries.
    LD A,2
    LD (X32_PACK_CLONE),A
    CALL run32_pack
    RET C
    LD HL,X32_RIGHT
    LD DE,LP32_FRAME+28
    LD BC,4
    LDIR
    LD HL,X32_OP+16
    LD DE,LP32_FRAME+20
    LD BC,4
    LDIR
    CALL loop32_binding_read
    RET C
    CALL sv32_retain
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    LD (LP32_FRAME+24),HL
    LD (LP32_FRAME+26),DE
    LD (LP32_VALUE),HL
    LD (LP32_VALUE+2),DE
    ; Materialize the slot while the frame is still unpublished. Restoring
    ; this same key later does not need a new pad/HV element allocation.
    CALL loop32_binding_set
    RET C
    LD HL,X32_OP+24
    LD DE,LP32_FRAME+44
    LD BC,4
    LDIR
    LD HL,(LP32_FRAME+44)
    LD DE,(LP32_FRAME+46)
    CALL loop32_op
    RET C
    LD DE,4
    ADD HL,DE
    LD DE,LP32_FRAME+48
    LD BC,4
    LDIR
    LD DE,LP32_FRAME+40
    LD BC,4
    LDIR
    LD HL,LP32_FRAME+8
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
loop32_enter_marks:
    LD HL,(X32_MARKS)
    LD DE,(X32_MARKS+2)
    CALL vec_length
    RET C
    LD (LP32_FRAME+12),HL
    LD (LP32_FRAME+14),DE
    LD HL,LP32_FRAME
    LD DE,VC_ITEM
    LD BC,64
    LDIR
    LD HL,(X32_LOOPS)
    LD DE,(X32_LOOPS+2)
    CALL vec_append
    RET C
    LD HL,0
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),HL
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),HL
    XOR A
    RET
; Validate the edge before reading a transient OP view.
loop32_op:
    PUSH DE
    PUSH HL
    LD HL,X32_UNIT_ID
    LD DE,U32_OWNER
    LD BC,4
    LDIR
    POP HL
    POP DE
    PUSH DE
    PUSH HL
    CALL unit32_check_op
    POP HL
    POP DE
    RET C
    JP op32_view

loop32_binding_metadata:
    LD HL,(LP32_FRAME+20)
    LD DE,(LP32_FRAME+22)
    LD (LP32_BINDING),HL
    LD (LP32_BINDING+2),DE
    CALL binding32_read
    RET C
    LD HL,B32_CACHE+16
    LD DE,X32_UNIT_ID
    LD B,4
loop32_binding_owner:
    LD A,(DE)
    CP (HL)
    JP NZ,run32_binding_bad
    INC HL
    INC DE
    DJNZ loop32_binding_owner
    LD A,(B32_CACHE+12)
    AND 14
    JP NZ,av32_type_error
    LD HL,B32_CACHE
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,LP32_BINDING
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    XOR A
    RET
loop32_binding_read:
    CALL loop32_binding_metadata
    RET C
    LD A,(B32_CACHE+12)
    AND 1
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    JP NZ,hv32_get
    LD HL,(X32_PAD_ID)
    LD DE,(X32_PAD_ID+2)
    JP pad32_get
loop32_binding_set:
    CALL loop32_binding_metadata
    RET C
    LD HL,LP32_VALUE
    LD DE,H32_VALUE
    LD BC,4
    LDIR
    LD HL,LP32_VALUE
    LD DE,C32_VALUE
    LD BC,4
    LDIR
    LD A,(B32_CACHE+12)
    AND 1
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    JP NZ,hv32_set
    LD HL,(X32_PAD_ID)
    LD DE,(X32_PAD_ID+2)
    JP pad32_set

run32_iter:
    CALL loop32_top
    RET C
    LD A,(LP32_FRAME+16)
    AND 1
    JP Z,loop32_bad_state
    LD HL,(LP32_FRAME+28)
    LD DE,(LP32_FRAME+30)
    CALL av32_length
    RET C
    LD BC,(LP32_FRAME+32)
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    EX DE,HL
    LD DE,(LP32_FRAME+34)
    SBC HL,DE
    JR C,loop32_iter_done
    LD A,H
    OR L
    OR B
    OR C
    JR Z,loop32_iter_done
    LD HL,LP32_FRAME+32
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(LP32_FRAME+28)
    LD DE,(LP32_FRAME+30)
    CALL av32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,loop32_iter_value
    CALL sv32_new
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    INC HL
    SET 7,(HL)
    POP HL
    POP DE
loop32_iter_value:
    LD (LP32_VALUE),HL
    LD (LP32_VALUE+2),DE
    CALL loop32_binding_set
    RET C
    LD HL,LP32_FRAME+32
    CALL call32_increment
    CALL loop32_write
    RET C
    LD HL,LP32_FRAME+40
    LD DE,X32_NEXT
    LD BC,4
    LDIR
loop32_iter_done:
    XOR A
    RET

; Drop statement temporaries and the exited lexical scopes. A scope may be
; left while other expression values remain below the saved loop floor.
loop32_unwind:
    LD HL,LP32_FRAME+8
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
    LD HL,LP32_FRAME+12
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(X32_MARKS)
    LD DE,(X32_MARKS+2)
    CALL vec_resize
    RET C
loop32_unwind_scope:
    LD HL,(X32_SCOPES)
    LD DE,(X32_SCOPES+2)
    CALL vec_length
    RET C
    LD BC,(LP32_FRAME+4)
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    EX DE,HL
    LD DE,(LP32_FRAME+6)
    SBC HL,DE
    JP C,run32_scope_error
    LD A,H
    OR L
    OR B
    OR C
    RET Z
    CALL run32_leave_scope
    RET C
    JR loop32_unwind_scope
; Restore the saved binding before releasing the list of aliases. The caller
; must have the correct Perl call/pad active before entering here.
loop32_pop:
    LD A,(LP32_FRAME+16)
    AND 8
    JP NZ,list32_pop
    LD A,(LP32_FRAME+16)
    AND 1
    JR Z,loop32_pop_frame
    LD HL,LP32_FRAME+24
    LD DE,LP32_VALUE
    LD BC,4
    LDIR
    CALL loop32_binding_set
    RET C
loop32_pop_frame:
    LD HL,LP32_INDEX
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(X32_LOOPS)
    LD DE,(X32_LOOPS+2)
    CALL vec_resize
    RET C
    LD HL,LP32_FRAME+24
    CALL sv32_clear_owner
    RET C
    LD HL,LP32_FRAME+28
    JP sv32_clear_owner
run32_loop_exit:
    CALL loop32_top
    RET C
    LD A,(LP32_FRAME+16)
    AND 16
    JR Z,loop32_exit_unwind
    LD A,MM_E_UNSPECIFIED
    SCF
    RET
loop32_exit_unwind:
    CALL loop32_unwind
    RET C
    LD A,(LP32_FRAME+16)
    AND 4
    JR NZ,loop32_exit_pop
    CALL call32_empty
    RET C
    LD A,1
    LD (X32_UNSPECIFIED),A
loop32_exit_pop:
    JP loop32_pop

; Called before a Perl call's pad is discarded (return, control or delete).
loop32_return_loops:
    CALL loop32_call_depth
    RET C
    LD (LP32_DEPTH),HL
    LD (LP32_DEPTH+2),DE
loop32_return_next:
    CALL loop32_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL loop32_top
    RET C
    LD HL,(LP32_FRAME+36)
    LD DE,(LP32_DEPTH)
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,(LP32_FRAME+38)
    LD DE,(LP32_DEPTH+2)
    SBC HL,DE
    JR C,loop32_return_done
    LD A,H
    OR L
    OR B
    OR C
    JP NZ,loop32_bad_state
    CALL loop32_unwind
    RET C
    CALL loop32_pop
    RET C
    JR loop32_return_next
loop32_return_done:
    XOR A
    RET
loop32_destroy:
    CALL loop32_return_loops
    RET C
    LD HL,(X32_LOOPS)
    LD DE,(X32_LOOPS+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL vec_delete
    RET C
    LD HL,0
    LD (X32_LOOPS),HL
    LD (X32_LOOPS+2),HL
    XOR A
    RET
loop32_done:
    CALL loop32_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP loop32_bad_state

run32_loop_control:
    LD A,(X32_OP+2)
    CP 3
    JP NC,run32_unported
    LD (LP32_CONTROL),A
loop32_control_find:
    CALL loop32_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,loop32_control_top
    LD A,MM_E_LOOP_OUTSIDE
    SCF
    RET
loop32_control_top:
    CALL loop32_top
    RET C
    CALL loop32_call_depth
    RET C
    LD BC,(LP32_FRAME+36)
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    EX DE,HL
    LD DE,(LP32_FRAME+38)
    SBC HL,DE
    JP C,loop32_bad_state
    LD A,H
    OR L
    OR B
    OR C
    JR Z,loop32_control_in_call
    ; Discard the intervening call without manufacturing a return value.
    LD HL,X32_FLOOR
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
    CALL call32_restore
    RET C
    JR loop32_control_find
loop32_control_in_call:
    LD A,(LP32_FRAME+16)
    AND 8
    JR Z,loop32_control_regular
    LD A,(LP32_FRAME+16)
    AND 3
    CP 2
    JR NZ,loop32_control_list
    LD A,MM_E_LOOP_OUTSIDE
    SCF
    RET
loop32_control_list:
    CALL loop32_unwind
    RET C
    CALL list32_pop
    RET C
    JP loop32_control_find
loop32_control_regular:
    CALL label59_matches
    RET C
    JR Z,label59_control_match
    CALL loop32_unwind
    RET C
    CALL loop32_pop
    RET C
    JP loop32_control_find
label59_control_match:
    CALL loop32_unwind
    RET C
    LD A,(LP32_FRAME+16)
    AND 2
    JR Z,loop32_control_target
    CALL loop32_pop
    RET C
    JR loop32_control_find
loop32_control_target:
    CALL call32_empty
    RET C
    LD A,(LP32_CONTROL)
    LD HL,LP32_FRAME+48
    OR A
    JR Z,loop32_control_jump
    LD HL,LP32_FRAME+44
    DEC A
    JR Z,loop32_control_jump
    LD HL,LP32_FRAME+40
loop32_control_jump:
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    XOR A
    RET
