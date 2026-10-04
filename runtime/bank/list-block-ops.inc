; Map/grep share the loop vector but are not targets of last/next/redo.
; Frame64 follows loop-ops through +44. For list blocks +48 owns the output
; AV, +52 saves the previous value floor, +56 owns the captured block AV.
; Low flags distinguish map0/grep1/sort2; bit3 marks a list frame, bit4 void,
; bit6 list. Sort +48 owns saved $b, +60 owns its resumable merge vector.
LS32_WANT EQU 0xC308
LS32_SCAN EQU 0xC30C
LS32_DEPTH EQU 0xC310
LS32_OLD EQU 0xC314
LS32_SOURCE EQU 0xC318
LS32_CURSOR EQU 0xC31C
LS32_COUNT EQU 0xC320
MM_E_SORT_CONTEXT EQU 27

run32_list_enter:
    LD A,(X32_OP+2)
    AND 3
    CP 3
    JP NC,run32_unported
    CALL list32_enter_context
    RET C
    LD (LS32_WANT),A
    CALL sort32_check_context
    RET C
    LD HL,(X32_LOOPS)
    LD DE,(X32_LOOPS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,list32_initialize
    LD BC,64
    CALL vec_new
    RET C
    LD (X32_LOOPS),HL
    LD (X32_LOOPS+2),DE
list32_initialize:
    LD HL,LP32_FRAME
    LD DE,LP32_FRAME+1
    LD BC,63
    LD (HL),0
    LDIR
    LD HL,X32_CURRENT
    LD DE,LP32_FRAME
    LD BC,4
    LDIR
    LD HL,X32_FLOOR
    LD DE,LP32_FRAME+52
    LD BC,4
    LDIR
    LD A,(X32_OP+2)
    AND 3
    OR 8
    LD B,A
    LD A,(LS32_WANT)
    OR A
    LD A,B
    JR NZ,list32_not_void
    OR 16
list32_not_void:
    LD B,A
    LD A,(LS32_WANT)
    CP 2
    LD A,B
    JR NZ,list32_flags_ready
    OR 64
list32_flags_ready:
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
    CALL loop32_binding_set
    RET C
    LD A,(LP32_FRAME+16)
    AND 3
    CP 2
    JR Z,list32_save_sort_b
    CALL av32_new
    JR list32_saved_output
list32_save_sort_b:
    CALL sort32_save_b
list32_saved_output:
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD (LP32_FRAME+48),HL
    LD (LP32_FRAME+50),DE
    LD HL,X32_NEXT
    LD DE,LP32_FRAME+44
    LD BC,4
    LDIR
    LD HL,(X32_NEXT)
    LD DE,(X32_NEXT+2)
    CALL loop32_op
    RET C
    LD DE,8
    ADD HL,DE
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
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),HL
    LD HL,LP32_FRAME+8
    LD DE,X32_FLOOR
    LD BC,4
    LDIR
    XOR A
    RET
list32_enter_context:
    LD A,(X32_OP+2)
    BIT 5,A
    JR Z,list32_static_context
    JP list32_expression_context
list32_static_context:
    BIT 6,A
    LD B,2
    JR NZ,list32_context_ready
    BIT 4,A
    LD B,0
    JR NZ,list32_context_ready
    INC B
list32_context_ready:
    LD A,B
    OR A
    RET

; Find the innermost list block in this Perl call. The result is a copied
; frame in LP32_FRAME and its index; A=1/NC found, A=0/NC absent, error/C.
list32_find:
    XOR A
    LD (SO32_FIND),A
    JR list32_find_begin
list32_find_sort:
    LD A,1
    LD (SO32_FIND),A
list32_find_begin:
    CALL loop32_call_depth
    RET C
    LD (LS32_DEPTH),HL
    LD (LS32_DEPTH+2),DE
    CALL loop32_length
    RET C
    LD (LS32_SCAN),HL
    LD (LS32_SCAN+2),DE
list32_find_next:
    LD HL,(LS32_SCAN)
    LD DE,(LS32_SCAN+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD A,H
    OR L
    DEC HL
    JR NZ,list32_find_index
    DEC DE
list32_find_index:
    LD (LS32_SCAN),HL
    LD (LS32_SCAN+2),DE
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
    LD HL,LS32_DEPTH
    LD DE,LP32_FRAME+36
    LD B,4
list32_find_call:
    LD A,(DE)
    CP (HL)
    JR NZ,list32_absent
    INC HL
    INC DE
    DJNZ list32_find_call
    LD A,(LP32_FRAME+16)
    AND 8
    JR Z,list32_find_next
    LD A,(SO32_FIND)
    OR A
    JR Z,list32_find_found
    LD A,(LP32_FRAME+16)
    AND 3
    CP 2
    JR NZ,list32_find_next
list32_find_found:
    LD A,1
    OR A
    RET
list32_absent:
    XOR A
    RET
list32_require:
    CALL list32_find
    RET C
    OR A
    JP Z,run32_unported
    RET

; Replace the captured result only after the new AV is owned in RIGHT.
list32_replace_capture:
    LD HL,LP32_FRAME+56
    LD DE,LS32_OLD
    LD BC,4
    LDIR
    LD HL,X32_RIGHT
    LD DE,LP32_FRAME+56
    LD BC,4
    LDIR
    CALL loop32_write
    RET C
    LD HL,0
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),HL
    LD HL,(LS32_OLD)
    LD DE,(LS32_OLD+2)
    JP sv32_release
list32_new_capture:
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    RET C
    CALL av32_new
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    XOR A
    RET
list32_block_start:
    LD A,(X32_OP+2)
    AND 16
    RET Z
    CALL list32_require
    RET C
    CALL list32_new_capture
    RET C
    JP list32_replace_capture
list32_capture_one:
    LD (LS32_SOURCE),HL
    LD (LS32_SOURCE+2),DE
    CALL list32_require
    RET C
    CALL list32_new_capture
    RET C
    LD HL,(LS32_SOURCE)
    LD DE,(LS32_SOURCE+2)
    XOR A
    CALL alias32_resolve
    RET C
    CALL sv32_clone
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,0
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),HL
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL av32_set
    RET C
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
    JP list32_replace_capture
run32_list_capture:
    CALL list32_require
    RET C
    LD A,(X32_OP+2)
    AND 2
    JR NZ,list32_capture_marked
    LD HL,X32_FLOOR
    LD DE,X32_LIST_BEGIN
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_length
    RET C
    LD (X32_LIST_END),HL
    LD (X32_LIST_END+2),DE
    JR list32_capture_range
list32_capture_marked:
    CALL run32_mark_pop
    RET C
list32_capture_range:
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
    LD HL,X32_PACK_BEGIN
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    JP stack32_truncate

run32_list_step:
    CALL loop32_top
    RET C
    LD A,(LP32_FRAME+16)
    AND 8
    JP Z,loop32_bad_state
    LD A,(LP32_FRAME+16)
    AND 3
    CP 2
    JP Z,sort32_step
    JP NC,run32_unported
    LD HL,(LP32_FRAME+56)
    LD DE,(LP32_FRAME+58)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,list32_next
    CALL av32_length
    RET C
    LD (LS32_COUNT),HL
    LD (LS32_COUNT+2),DE
    LD A,(LP32_FRAME+16)
    AND 3
    JR NZ,list32_grep_collect
    LD HL,0
    LD (LS32_CURSOR),HL
    LD (LS32_CURSOR+2),HL
list32_map_collect:
    LD HL,(LS32_CURSOR)
    LD DE,(LS32_COUNT)
    OR A
    SBC HL,DE
    JR NZ,list32_map_item
    LD HL,(LS32_CURSOR+2)
    LD DE,(LS32_COUNT+2)
    OR A
    SBC HL,DE
    JP Z,list32_collected
list32_map_item:
    LD HL,LS32_CURSOR
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(LP32_FRAME+56)
    LD DE,(LP32_FRAME+58)
    CALL av32_get
    RET C
    CALL list32_append
    RET C
    LD HL,LS32_CURSOR
    CALL call32_increment
    JR list32_map_collect
list32_grep_collect:
    LD HL,(LS32_COUNT)
    LD DE,(LS32_COUNT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,list32_collected
    CALL list32_previous_index
    LD HL,(LP32_FRAME+56)
    LD DE,(LP32_FRAME+58)
    CALL av32_get
    RET C
    CALL scalar32_truth
    RET C
    OR A
    JR Z,list32_collected
    LD HL,(LP32_FRAME+32)
    LD DE,(LP32_FRAME+34)
    CALL list32_previous_index
    LD HL,(LP32_FRAME+28)
    LD DE,(LP32_FRAME+30)
    CALL av32_get
    RET C
    CALL list32_append
    RET C
list32_collected:
    LD HL,0
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),HL
    CALL list32_replace_capture
    RET C
list32_next:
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
    JR NZ,list32_iterator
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
list32_iterator:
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
    XOR A
    RET
list32_previous_index:
    LD A,H
    OR L
    DEC HL
    JR NZ,list32_previous_ready
    DEC DE
list32_previous_ready:
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    RET
list32_append:
    LD (LS32_SOURCE),HL
    LD (LS32_SOURCE+2),DE
    LD HL,(LP32_FRAME+48)
    LD DE,(LP32_FRAME+50)
    CALL av32_length
    RET C
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    LD HL,LS32_SOURCE
    LD DE,A32_VALUE
    LD BC,4
    LDIR
    LD HL,(LP32_FRAME+48)
    LD DE,(LP32_FRAME+50)
    JP av32_set

list32_finish:
    LD A,(LP32_FRAME+16)
    LD (LS32_WANT),A
    AND 3
    CP 2
    LD HL,(LP32_FRAME+48)
    LD DE,(LP32_FRAME+50)
    JR NZ,list32_finish_value
    LD HL,(LP32_FRAME+28)
    LD DE,(LP32_FRAME+30)
list32_finish_value:
    CALL sv32_retain
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    CALL list32_pop
    RET C
    LD HL,X32_RESULT
    LD DE,X32_CONTAINER
    LD BC,4
    LDIR
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    CALL av32_length
    RET C
    LD (X32_ARRAY_LENGTH),HL
    LD (X32_ARRAY_LENGTH+2),DE
    LD A,(LS32_WANT)
    AND 64
    JR Z,list32_finish_count
    LD HL,X32_VALUES
    LD DE,X32_ENUM_STACK
    LD BC,4
    LDIR
    LD HL,X32_OP+2
    RES 1,(HL)
    JP run32_array_enumerate
list32_finish_count:
    LD (X32_NUMBER),HL
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
    LD HL,(X32_NUMBER)
    JP run32_number
list32_pop:
    LD HL,LP32_FRAME+52
    LD DE,X32_FLOOR
    LD BC,4
    LDIR
    LD HL,LP32_FRAME+24
    LD DE,LP32_VALUE
    LD BC,4
    LDIR
    CALL loop32_binding_set
    RET C
    LD A,(LP32_FRAME+16)
    AND 3
    CP 2
    JR NZ,list32_pop_vector
    CALL sort32_restore_b
    RET C
    CALL merge32_frame_cleanup
    RET C
list32_pop_vector:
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
    CALL sv32_clear_owner
    RET C
    LD HL,LP32_FRAME+48
    CALL sv32_clear_owner
    RET C
    LD HL,LP32_FRAME+56
    JP sv32_clear_owner
