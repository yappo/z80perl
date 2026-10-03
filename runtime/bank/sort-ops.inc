; Stable insertion sort over the frame's owned input AV. Comparison blocks
; return through runops, never through an outstanding recursive CPU CALL.
SO32_BINDING EQU 0xC324
SO32_FIND EQU 0xC328
SO32_RETURN EQU 0xC32C
SO32_ORDER EQU 0xC330

sort32_check_context:
    LD A,(X32_OP+2)
    AND 3
    CP 2
    JR NZ,sort32_context_ok
    LD A,(LS32_WANT)
    CP 1
    JR NZ,sort32_context_ok
    LD A,MM_E_SORT_CONTEXT
    SCF
    RET
sort32_context_ok:
    XOR A
    RET

; Finder touches the shared frame cache, but expression-context inquiries
; preserve the caller's CPU registers. Persistent state stays in the vector.
list32_expression_context:
    PUSH BC
    PUSH DE
    PUSH HL
    CALL list32_find_sort
    JR C,list32_context_restore
    OR A
    LD A,1
    JR NZ,list32_context_restore
    LD A,(X32_WANT)
    OR A
list32_context_restore:
    POP HL
    POP DE
    POP BC
    RET
list32_want_context:
    PUSH BC
    PUSH DE
    PUSH HL
    CALL list32_find_sort
    JR C,list32_context_restore
    OR A
    JR Z,list32_want_outer
    XOR A
    JR list32_context_restore
list32_want_outer:
    LD A,(X32_WANT)
    OR A
    JR list32_context_restore

; Select the second binding only while calling the shared binding helpers.
; Restore the cached first binding on both success and failure.
sort32_select_b:
    LD HL,(LP32_FRAME)
    LD DE,(LP32_FRAME+2)
    CALL loop32_op
    RET C
    LD DE,24
    ADD HL,DE
    PUSH HL
    LD HL,LP32_FRAME+20
    LD DE,SO32_BINDING
    LD BC,4
    LDIR
    POP HL
    LD DE,LP32_FRAME+20
    LD BC,4
    LDIR
    XOR A
    RET
sort32_restore_binding:
    PUSH AF
    PUSH DE
    PUSH HL
    LD HL,SO32_BINDING
    LD DE,LP32_FRAME+20
    LD BC,4
    LDIR
    POP HL
    POP DE
    POP AF
    RET
sort32_read_b:
    CALL sort32_select_b
    RET C
    CALL loop32_binding_read
    JP sort32_restore_binding
sort32_set_b:
    CALL sort32_select_b
    RET C
    CALL loop32_binding_set
    JP sort32_restore_binding
sort32_save_b:
    CALL sort32_read_b
    RET C
    CALL sv32_retain
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD (LP32_VALUE),HL
    LD (LP32_VALUE+2),DE
    CALL sort32_set_b
    RET C
    LD HL,1
    LD (LP32_FRAME+32),HL
    LD (LP32_FRAME+60),HL
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    XOR A
    RET
sort32_restore_b:
    LD HL,LP32_FRAME+48
    LD DE,LP32_VALUE
    LD BC,4
    LDIR
    JP sort32_set_b

sort32_step:
    LD A,(LP32_FRAME+16)
    AND 16
    JP NZ,list32_finish
    LD A,(X32_OP+16)
    OR A
    JR Z,sort32_general_step
    CALL merge32_sort
    RET C
    JP list32_finish
sort32_general_step:
    LD HL,(LP32_FRAME+56)
    LD DE,(LP32_FRAME+58)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,sort32_compare
    CALL av32_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,sort32_zero
    CALL list32_previous_index
    LD HL,(LP32_FRAME+56)
    LD DE,(LP32_FRAME+58)
    CALL av32_get
    RET C
    CALL scalar32_number
    RET C
sort32_zero:
    LD (SO32_ORDER),HL
    LD HL,0
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),HL
    CALL list32_replace_capture
    RET C
    LD HL,(SO32_ORDER)
    BIT 7,H
    JP NZ,sort32_advance
    LD A,H
    OR L
    JP Z,sort32_advance
    JP sort32_swap

; Keep owners for both adjacent values until both replacement stores finish.
; The AV slots already exist; setting them never grows its backing vector.
sort32_pair:
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    RET C
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    RET C
    LD HL,LP32_FRAME+60
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(LP32_FRAME+28)
    LD DE,(LP32_FRAME+30)
    CALL av32_get
    RET C
    CALL sv32_retain
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    LD HL,(LP32_FRAME+60)
    LD DE,(LP32_FRAME+62)
    CALL list32_previous_index
    LD HL,(LP32_FRAME+28)
    LD DE,(LP32_FRAME+30)
    CALL av32_get
    RET C
    CALL sv32_retain
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    XOR A
    RET
sort32_swap:
    CALL sort32_pair
    RET C
    ; pair leaves A32_INDEX at j-1.
    LD HL,X32_RIGHT
    LD DE,A32_VALUE
    LD BC,4
    LDIR
    LD HL,(LP32_FRAME+28)
    LD DE,(LP32_FRAME+30)
    CALL av32_set
    RET C
    LD HL,LP32_FRAME+60
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,X32_LEFT
    LD DE,A32_VALUE
    LD BC,4
    LDIR
    LD HL,(LP32_FRAME+28)
    LD DE,(LP32_FRAME+30)
    CALL av32_set
    RET C
    LD HL,(LP32_FRAME+60)
    LD DE,(LP32_FRAME+62)
    LD A,H
    OR L
    DEC HL
    JR NZ,sort32_decremented
    DEC DE
sort32_decremented:
    LD (LP32_FRAME+60),HL
    LD (LP32_FRAME+62),DE
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,sort32_compare
sort32_advance:
    LD HL,LP32_FRAME+32
    CALL call32_increment
    LD HL,LP32_FRAME+32
    LD DE,LP32_FRAME+60
    LD BC,4
    LDIR
sort32_compare:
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
    JP C,list32_finish
    LD A,H
    OR L
    OR B
    OR C
    JP Z,list32_finish
    CALL sort32_pair
    RET C
    LD HL,(LP32_FRAME+40)
    LD DE,(LP32_FRAME+42)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,sort32_block
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL scalar32_string
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL scalar32_string
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    CALL run32_string_order
    RET C
    CP 2
    JP Z,sort32_swap
    JP sort32_advance
sort32_block:
    LD HL,X32_LEFT
    LD DE,LP32_VALUE
    LD BC,4
    LDIR
    CALL loop32_binding_set
    RET C
    LD HL,X32_RIGHT
    LD DE,LP32_VALUE
    LD BC,4
    LDIR
    CALL sort32_set_b
    RET C
    CALL list32_new_capture
    RET C
    CALL list32_replace_capture
    RET C
    LD HL,LP32_FRAME+40
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    XOR A
    RET

; RETURN inside a comparator ends that comparator. Intervening map/grep or
; loop frames are unwound, but a RETURN in a real nested call stays local.
sort32_return:
    LD HL,LP32_INDEX
    LD DE,SO32_RETURN
    LD BC,4
    LDIR
    CALL run32_mark_pop
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_PACK_BEGIN
    LD BC,8
    LDIR
    LD A,1
    LD (X32_PACK_CLONE),A
    CALL run32_pack
    RET C
    CALL list32_replace_capture
    RET C
sort32_return_unwind:
    CALL loop32_top
    RET C
    CALL loop32_unwind
    RET C
    LD HL,LP32_INDEX
    LD DE,SO32_RETURN
    LD B,4
sort32_return_match:
    LD A,(DE)
    CP (HL)
    JR NZ,sort32_return_pop
    INC HL
    INC DE
    DJNZ sort32_return_match
    LD HL,LP32_FRAME+44
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    XOR A
    RET
sort32_return_pop:
    CALL loop32_pop
    RET C
    JR sort32_return_unwind
