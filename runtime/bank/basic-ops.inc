; DO shares lexical pad and arguments, but does not add a Perl call or
; catch return/die. A kind-6 managed frame protects pending expression values.
do32_capture:
    CALL call32_top
    RET C
    LD A,(X32_WANT)
    PUSH AF
    LD A,(VC_ITEM+61)
    LD (X32_WANT),A
    CALL run32_call_discard
    PUSH AF
    POP BC
    POP AF
    LD (X32_WANT),A
    PUSH BC
    POP AF
    RET
do32_leave:
    CALL call32_top
    RET C
    LD A,(VC_ITEM+61)
    LD (X32_WANT),A
    JP run32_leavesub
; Explicit return crosses DO blocks, preserving its already collected value.
do32_return:
    CALL call32_top
    JR NC,do32_return_frame
    CP MM_E_RETURN
    RET NZ
    LD A,(X32_MODULE)
    OR A
    JP Z,call32_outside
    CALL module32_return_unwind
    RET C
    LD HL,0
    LD (X32_NEXT),HL
    LD (X32_NEXT+2),HL
    XOR A
    RET
do32_return_frame:
    LD A,(VC_ITEM+60)
    CP 7
    JR Z,substitute37_return_frame
    CP 6
    JP NZ,run32_leavesub
substitute37_return_frame:
    LD HL,X32_EXTRA
    CALL sv32_clear_owner
    RET C
    LD HL,X32_LAST
    LD DE,X32_EXTRA
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_LAST),HL
    LD (X32_LAST+2),HL
    LD A,(X32_LAST_SINGLE)
    PUSH AF
    CALL call32_restore
    POP BC
    RET C
    LD A,B
    LD (X32_LAST_SINGLE),A
    LD HL,X32_LAST
    CALL sv32_clear_owner
    RET C
    LD HL,X32_EXTRA
    LD DE,X32_LAST
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),HL
    JP do32_return

; Caller counts sub/eval frames, excluding DO's expression-value boundary.
; Input DE:HL vector and CR32_DEPTH; output A=1 row or A=0 remaining depth.
CR32_VECTOR EQU 0xCC90
CR32_DEPTH EQU 0xCC94
CR32_POSITION EQU 0xCC98
caller32_real_frame:
    LD (CR32_VECTOR),HL
    LD (CR32_VECTOR+2),DE
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,vec_length
    RET C
    LD (CR32_POSITION),HL
    LD (CR32_POSITION+2),DE
caller32_real_next:
    LD HL,(CR32_POSITION)
    LD DE,(CR32_POSITION+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,caller32_real_missing
    CALL caller32_depth_decrement
    LD (CR32_POSITION),HL
    LD (CR32_POSITION+2),DE
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(CR32_VECTOR)
    LD DE,(CR32_VECTOR+2)
    CALL vec_read
    RET C
    LD A,(VC_ITEM+60)
    CP 7
    JR Z,caller32_real_next
    CP 6
    JR Z,caller32_real_next
    LD HL,(CR32_DEPTH)
    LD DE,(CR32_DEPTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,caller32_real_found
    CALL caller32_depth_decrement
    LD (CR32_DEPTH),HL
    LD (CR32_DEPTH+2),DE
    CALL caller42_arguments_parent
    JR caller32_real_next
caller32_real_found:
    LD A,1
    OR A
    RET
caller32_real_missing:
    LD HL,(CR32_DEPTH)
    LD DE,(CR32_DEPTH+2)
    XOR A
    RET

; The index list is frozen before any lookup; the stack can then grow with
; results without invalidating the indices. These are per-OP owned roots.
X32_SLICE_BASE EQU 0xCCB4
X32_SLICE_INPUT EQU 0xCCA0
X32_SLICE_INDEX EQU 0xCCA4
X32_SLICE_LENGTH EQU 0xCCA8
X32_SLICE_BEGIN EQU 0xCCAC
X32_SLICE_FLAGS EQU 0xCCB0
slice32_run:
    CALL run32_list_context
    RET C
    LD (X32_SLICE_FLAGS),A
    CALL run32_mark_pop
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_SLICE_BEGIN
    LD BC,4
    LDIR
    LD HL,X32_LIST_BEGIN
    LD DE,X32_PACK_BEGIN
    LD BC,8
    LDIR
    LD A,1
    LD (X32_PACK_CLONE),A
    CALL run32_pack
    RET C
    LD HL,X32_RIGHT
    LD DE,X32_SLICE_INPUT
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),HL
    LD (X32_SLICE_INDEX),HL
    LD (X32_SLICE_INDEX+2),HL
    LD HL,(X32_SLICE_INPUT)
    LD DE,(X32_SLICE_INPUT+2)
    CALL av32_length
    RET C
    LD (X32_SLICE_LENGTH),HL
    LD (X32_SLICE_LENGTH+2),DE
    CALL slice32_truncate
    RET C
    LD A,(X32_OP+2)
    AND 128
    JR Z,slice32_next
    CALL run32_pop
    RET C
    LD (X32_SLICE_BASE),HL
    LD (X32_SLICE_BASE+2),DE
    LD HL,X32_SLICE_BEGIN
    CALL slice32_decrement_cell
    LD A,(X32_OP)
    CP 109
    JR NZ,slice32_next
    LD HL,(X32_SLICE_BASE)
    LD DE,(X32_SLICE_BASE+2)
    CALL av32_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,slice32_next
    LD (X32_SLICE_LENGTH),HL
    LD (X32_SLICE_LENGTH+2),DE
slice32_next:
    LD HL,(X32_SLICE_INDEX)
    LD BC,(X32_SLICE_LENGTH)
    OR A
    SBC HL,BC
    LD HL,(X32_SLICE_INDEX+2)
    LD BC,(X32_SLICE_LENGTH+2)
    SBC HL,BC
    JR NC,slice32_done
    CALL run32_cleanup_values
    RET C
    LD A,(X32_OP+2)
    AND 128
    JR Z,slice32_index_value
    LD HL,(X32_SLICE_BASE)
    LD DE,(X32_SLICE_BASE+2)
    CALL run32_push_borrowed
    RET C
slice32_index_value:
    LD HL,X32_SLICE_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_SLICE_INPUT)
    LD DE,(X32_SLICE_INPUT+2)
    CALL av32_get
    RET C
    CALL run32_push_borrowed
    RET C
    LD A,(X32_OP)
    CP 108
    JR Z,slice32_hash
    CALL run32_element
    JR slice32_item_done
slice32_hash:
    LD A,(X32_OP+3)
    AND 2
    JR Z,slice41_hash_read
    CALL run32_delete
    JR slice32_item_done
slice41_hash_read:
    CALL run32_helem
slice32_item_done:
    RET C
    LD HL,X32_SLICE_INDEX
    CALL run32_inc_cell
    RET C
    JR slice32_next
slice32_done:
    LD A,(X32_SLICE_FLAGS)
    OR A
    RET NZ
    ; Scalar slices produce the last selected value, or undef if empty.
    CALL run32_cleanup_values
    RET C
    LD HL,(X32_SLICE_LENGTH)
    LD DE,(X32_SLICE_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,run32_pop_left
    RET C
    LD HL,X32_SLICE_BEGIN
    LD DE,X32_LIST_BEGIN
    LD BC,4
    LDIR
    CALL slice32_truncate
    RET C
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    JP run32_push_borrowed

slice32_truncate:
    LD HL,X32_LIST_BEGIN
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    JP stack32_truncate

slice32_base:
    CALL run32_mark_pop
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_PACK_BEGIN
    LD BC,8
    LDIR
    LD A,2
    LD (X32_PACK_CLONE),A
    CALL run32_pack
    RET C
    CALL slice32_truncate
    RET C
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    JP run32_push_borrowed
slice32_decrement_cell:
    LD A,(HL)
    DEC (HL)
    OR A
    RET NZ
    INC HL
    LD A,(HL)
    DEC (HL)
    OR A
    RET NZ
    INC HL
    LD A,(HL)
    DEC (HL)
    OR A
    RET NZ
    INC HL
    DEC (HL)
    XOR A
    RET

X32_REPEAT_COUNT EQU 0xCCB8
X32_REPEAT_LEFT EQU 0xCCBC
repeat32_run:
    CALL run32_pop_right
    RET C
    CALL n39_magnitude32
    RET C
    OR A
    JR Z,repeat32_positive
    LD HL,0
    LD DE,0
repeat32_positive:
    LD (X32_REPEAT_COUNT),HL
    LD (X32_REPEAT_COUNT+2),DE
    LD HL,X32_RIGHT
    CALL run32_clear_owner
    RET C
    LD A,(X32_OP+2)
    AND 8
    CALL NZ,run32_mark_pop
    RET C
    LD A,(X32_OP+2)
    AND 16
    JR Z,repeat32_string
    CALL run32_list_context
    RET C
    JR NZ,repeat32_list
repeat32_string:
    CALL run32_pop_left
    RET C
    CALL scalar32_string
    RET C
    LD (X32_SLICE_BASE),HL
    LD (X32_SLICE_BASE+2),DE
    CALL unicode51_repeat_flag
    RET C
    LD (X51_JOIN_UTF8),A
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,X32_JOIN_RANGE
    LD BC,12
    LDIR
    LD HL,0
    LD (X32_JOIN_LENGTH),HL
    LD (X32_JOIN_LENGTH+2),HL
    LD (X32_JOIN_OFFSET),HL
    LD (X32_JOIN_OFFSET+2),HL
    XOR A
    LD (X32_JOIN_MODE),A
    LD HL,N39_A
    CALL u64_zero
    LD HL,N39_B
    CALL u64_zero
    LD HL,X32_REPEAT_COUNT
    LD DE,N39_A
    LD BC,4
    LDIR
    LD HL,X32_JOIN_RANGE+8
    LD DE,N39_B
    LD BC,4
    LDIR
    CALL u64_multiply
    LD HL,N39_P+4
    LD B,12
    XOR A
repeat39_measure_check:
    OR (HL)
    INC HL
    DJNZ repeat39_measure_check
    JP NZ,mm_range
    LD HL,N39_P
    LD DE,X32_JOIN_LENGTH
    LD BC,4
    LDIR
repeat32_allocate:
    LD HL,(X32_JOIN_LENGTH)
    LD DE,(X32_JOIN_LENGTH+2)
    CALL buf_new
    RET C
    LD (X32_JOIN_BUFFER),HL
    LD (X32_JOIN_BUFFER+2),DE
    CALL sv32_make_pv
    JP C,run32_join_buffer_failed
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD A,(X51_JOIN_UTF8)
    OR A
    CALL NZ,unicode51_set_utf8
    LD HL,(X32_JOIN_BUFFER)
    LD DE,(X32_JOIN_BUFFER+2)
    CALL buf_release
    RET C
    LD HL,(X32_JOIN_LENGTH)
    LD DE,(X32_JOIN_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,repeat32_string_done
    ; Copy one instance, then double the initialized prefix. This handles
    ; wide counts without one buffer lookup per source repetition.
    CALL run32_join_copy
    RET C
    LD HL,X32_JOIN_BUFFER
    LD DE,X32_JOIN_RANGE
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_JOIN_RANGE+4),HL
    LD (X32_JOIN_RANGE+6),HL
repeat32_copy_next:
    LD HL,(X32_JOIN_LENGTH)
    LD DE,(X32_JOIN_OFFSET)
    OR A
    SBC HL,DE
    LD (X32_REPEAT_LEFT),HL
    LD HL,(X32_JOIN_LENGTH+2)
    LD DE,(X32_JOIN_OFFSET+2)
    SBC HL,DE
    LD (X32_REPEAT_LEFT+2),HL
    LD DE,(X32_REPEAT_LEFT)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,repeat32_string_done
    LD HL,X32_REPEAT_LEFT
    LD DE,X32_JOIN_RANGE+8
    LD BC,4
    LDIR
    LD HL,(X32_REPEAT_LEFT)
    LD DE,(X32_JOIN_OFFSET)
    OR A
    SBC HL,DE
    LD HL,(X32_REPEAT_LEFT+2)
    LD DE,(X32_JOIN_OFFSET+2)
    SBC HL,DE
    JR C,repeat39_copy_chunk
    LD HL,X32_JOIN_OFFSET
    LD DE,X32_JOIN_RANGE+8
    LD BC,4
    LDIR
repeat39_copy_chunk:
    CALL run32_join_copy
    RET C
    JR repeat32_copy_next
repeat32_string_done:
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    JP run32_push_borrowed
repeat32_list:
    LD HL,X32_LIST_BEGIN
    LD DE,X32_PACK_BEGIN
    LD BC,8
    LDIR
    LD A,2
    LD (X32_PACK_CLONE),A
    CALL run32_pack
    RET C
    LD HL,X32_RIGHT
    LD DE,X32_SLICE_INPUT
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),HL
    CALL slice32_truncate
    RET C
    LD HL,(X32_SLICE_INPUT)
    LD DE,(X32_SLICE_INPUT+2)
    CALL av32_length
    RET C
    LD (X32_SLICE_LENGTH),HL
    LD (X32_SLICE_LENGTH+2),DE
    LD A,H
    OR L
    OR D
    OR E
    RET Z
repeat32_list_again:
    LD HL,X32_REPEAT_COUNT
    CALL format32_dec
    RET Z
    LD HL,0
    LD (X32_SLICE_INDEX),HL
    LD (X32_SLICE_INDEX+2),HL
repeat32_list_next:
    LD HL,(X32_SLICE_INDEX)
    LD BC,(X32_SLICE_LENGTH)
    OR A
    SBC HL,BC
    LD HL,(X32_SLICE_INDEX+2)
    LD BC,(X32_SLICE_LENGTH+2)
    SBC HL,BC
    JR NC,repeat32_list_again
    LD HL,X32_SLICE_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_SLICE_INPUT)
    LD DE,(X32_SLICE_INPUT+2)
    CALL av32_get
    RET C
    CALL run32_push_borrowed
    RET C
    LD HL,X32_SLICE_INDEX
    CALL run32_inc_cell
    RET C
    JR repeat32_list_next

X32_RANGE_FROM EQU 0xCCC0
X32_RANGE_TO EQU 0xCCC8
range32_run:
    CALL run32_list_context
    RET C
    JP Z,module32_unsupported
    CALL run32_pop_right
    RET C
    CALL run32_pop_left
    RET C
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_PV
    JP Z,range32_strings
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL n39_integer
    RET C
    LD A,(N39_R+8)
    OR A
    JP NZ,mm_range
    LD HL,X32_RANGE_TO
    LD DE,N39_R
    CALL u64_copy
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL n39_integer
    RET C
    LD A,(N39_R+8)
    OR A
    JP NZ,mm_range
    LD HL,X32_RANGE_FROM
    LD DE,N39_R
    CALL u64_copy
range39_test:
    LD HL,N39_A
    LD DE,X32_RANGE_FROM
    CALL u64_copy
    LD HL,N39_B
    LD DE,X32_RANGE_TO
    CALL u64_copy
    XOR A
    LD (N39_A+8),A
    LD (N39_B+8),A
    CALL n39_compare
    LD A,C
    CP 2
    JR NZ,range32_next
    XOR A
    RET
range32_next:
    LD HL,N39_R
    LD DE,X32_RANGE_FROM
    CALL u64_copy
    XOR A
    LD (N39_R+8),A
    CALL n39_make
    RET C
    CALL run32_push_owned
    RET C
    LD HL,X32_RANGE_FROM
    LD DE,X32_RANGE_TO
    CALL u64_compare
    RET Z
    LD HL,X32_RANGE_FROM
    CALL u64_increment
    JR range39_test

; ASCII string ranges use Perl's alphabetic prefix / decimal suffix carry.
; Every result owns an immutable byte range. Increment copies before writing.
R32_RANGE EQU 0xCCD0
R32_END_LENGTH EQU 0xCCDC
R32_POSITION EQU 0xCCE0
R32_MODE EQU 0xCCE4
R32_CARRY EQU 0xCCE5
range32_strings:
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_PV
    JP NZ,av32_type_error
    LD DE,16
    ADD HL,DE
    LD DE,R32_END_LENGTH
    LD BC,4
    LDIR
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL sv32_clone
    RET C
    LD (X32_SLICE_BASE),HL
    LD (X32_SLICE_BASE+2),DE
    CALL range32_capture
    RET C
    ; Validate once. Numeric conversion remains outside the language subset.
    LD HL,R32_RANGE+4
    LD DE,R32_POSITION
    LD BC,4
    LDIR
    LD HL,R32_RANGE+8
    LD DE,X32_JOIN_LENGTH
    LD BC,4
    LDIR
    XOR A
    LD (R32_MODE),A
    LD HL,(R32_RANGE+8)
    LD DE,(R32_RANGE+10)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,range32_validate
    CALL range32_byte
    RET C
    LD A,(HL)
    CP 48
    JR C,range32_validate
    CP 58
    JR NC,range32_validate
    CP 48
    JP NZ,module32_unsupported
    LD HL,(R32_RANGE+8)
    DEC HL
    LD DE,(R32_RANGE+10)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,module32_unsupported
range32_validate:
    LD HL,(X32_JOIN_LENGTH)
    LD DE,(X32_JOIN_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,range32_string_next
    CALL range32_byte
    RET C
    LD A,(HL)
    CP 48
    JP C,module32_unsupported
    CP 58
    JR C,range32_digit
    LD A,(R32_MODE)
    OR A
    JP NZ,module32_unsupported
    LD A,(HL)
    CP 65
    JP C,module32_unsupported
    CP 91
    JR C,range32_valid_byte
    CP 97
    JP C,module32_unsupported
    CP 123
    JP NC,module32_unsupported
    JR range32_valid_byte
range32_digit:
    LD A,1
    LD (R32_MODE),A
range32_valid_byte:
    LD HL,R32_POSITION
    CALL run32_inc_cell
    RET C
    LD HL,X32_JOIN_LENGTH
    CALL slice32_decrement_cell
    JR range32_validate
range32_string_next:
    CALL range32_capture
    RET C
    LD HL,(R32_END_LENGTH)
    LD BC,(R32_RANGE+8)
    OR A
    SBC HL,BC
    LD HL,(R32_END_LENGTH+2)
    LD BC,(R32_RANGE+10)
    SBC HL,BC
    JR NC,range32_string_emit
    XOR A
    RET
range32_string_emit:
    LD HL,(X32_SLICE_BASE)
    LD DE,(X32_SLICE_BASE+2)
    CALL run32_push_borrowed
    RET C
    ; The comparison helper consumes its two temporary owners.
    LD HL,(X32_SLICE_BASE)
    LD DE,(X32_SLICE_BASE+2)
    CALL sv32_retain
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL sv32_retain
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    CALL run32_string_order
    PUSH AF
    LD HL,0
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),HL
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),HL
    POP AF
    RET C
    OR A
    JP Z,range32_strings_done
    LD HL,(R32_RANGE+8)
    LD DE,(R32_RANGE+10)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    INC HL
    LD A,H
    OR L
    JR NZ,range32_new_length
    INC DE
range32_new_length:
    CALL buf_new
    RET C
    LD (X32_JOIN_BUFFER),HL
    LD (X32_JOIN_BUFFER+2),DE
    CALL sv32_make_pv
    JP C,run32_join_buffer_failed
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD HL,(X32_JOIN_BUFFER)
    LD DE,(X32_JOIN_BUFFER+2)
    CALL buf_release
    RET C
    LD HL,X32_JOIN_BUFFER
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,1
    LD (BF_DST_POS),HL
    LD HL,0
    LD (BF_DST_POS+2),HL
    LD HL,R32_RANGE
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD DE,BF_SRC_POS
    LD BC,4
    LDIR
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL buf_copy
    RET C
    LD HL,X32_JOIN_BUFFER
    LD DE,R32_RANGE
    LD BC,4
    LDIR
    LD HL,R32_RANGE+8
    LD DE,R32_POSITION
    LD BC,4
    LDIR
range32_carry_next:
    CALL range32_byte
    RET C
    LD A,(HL)
    CP 57
    JR Z,range32_carry_digit
    CP 90
    JR Z,range32_carry_upper
    CP 122
    JR Z,range32_carry_lower
    INC (HL)
    JR range32_no_growth
range32_carry_digit:
    LD (HL),48
    LD A,49
    JR range32_carry_byte
range32_carry_upper:
    LD (HL),65
    LD A,65
    JR range32_carry_byte
range32_carry_lower:
    LD (HL),97
    LD A,97
range32_carry_byte:
    LD (R32_CARRY),A
    LD HL,R32_POSITION
    CALL slice32_decrement_cell
    LD HL,(R32_POSITION)
    LD DE,(R32_POSITION+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,range32_carry_next
    CALL range32_byte
    RET C
    LD A,(R32_CARRY)
    LD (HL),A
    JR range32_publish_string
range32_no_growth:
    ; Drop the unused leading byte from the published range.
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    CALL sv32_view
    RET C
    LD DE,12
    ADD HL,DE
    LD (HL),1
    LD DE,4
    ADD HL,DE
    EX DE,HL
    LD HL,R32_RANGE+8
    LD BC,4
    LDIR
range32_publish_string:
    LD HL,X32_SLICE_BASE
    CALL run32_clear_owner
    RET C
    LD HL,X32_EXTRA
    LD DE,X32_SLICE_BASE
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),HL
    JP range32_string_next
range32_strings_done:
    XOR A
    RET
range32_capture:
    LD HL,(X32_SLICE_BASE)
    LD DE,(X32_SLICE_BASE+2)
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,R32_RANGE
    LD BC,12
    LDIR
    XOR A
    RET
range32_byte:
    LD HL,R32_POSITION
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(R32_RANGE)
    LD DE,(R32_RANGE+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    OR A
    RET

LC32_ARRAY_INDEX EQU 0xCCF0
LC32_ARRAY_LENGTH EQU 0xCCF4
local32_array_element:
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    CALL sv32_retain
    RET C
    LD (LC32_HASH),HL
    LD (LC32_HASH+2),DE
    CALL av32_length
    JP C,local32_failed
    LD (LC32_ARRAY_LENGTH),HL
    LD (LC32_ARRAY_LENGTH+2),DE
    LD A,(X32_ELEMENT_NEGATIVE)
    OR A
    JR Z,local32_array_positive
    LD BC,(X32_ELEMENT_INDEX)
    OR A
    SBC HL,BC
    LD (LC32_ARRAY_INDEX),HL
    EX DE,HL
    LD BC,(X32_ELEMENT_INDEX+2)
    SBC HL,BC
    LD (LC32_ARRAY_INDEX+2),HL
    JR NC,local32_array_clipped
    LD A,MM_E_RANGE
    JP local32_failed
local32_array_positive:
    LD HL,X32_ELEMENT_INDEX
    LD DE,LC32_ARRAY_INDEX
    LD BC,4
    LDIR
local32_array_clipped:
    LD HL,LC32_ARRAY_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(LC32_HASH)
    LD DE,(LC32_HASH+2)
    CALL av32_get
    JP C,local32_failed
    CALL sv32_retain
    JP C,local32_failed
    LD (LC32_OLD),HL
    LD (LC32_OLD+2),DE
    LD HL,X32_EXTRA
    CALL run32_clear_owner
    JP C,local32_failed
    LD A,32
    LD (LC32_KIND),A
    JP local32_make_value
local32_install_array:
    LD HL,(LC32_HASH)
    LD DE,(LC32_HASH+2)
    LD BC,0
    LD (LC32_HASH),BC
    LD (LC32_HASH+2),BC
    PUSH DE
    PUSH HL
    LD HL,LC32_ARRAY_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,LC32_NEW
    LD DE,A32_VALUE
    LD BC,4
    LDIR
    POP HL
    POP DE
    CALL av32_set
    JP C,local32_failed
    LD HL,LC32_NEW
    JP sv32_clear_owner
local32_restore_nokey:
    LD A,(VC_ITEM+20)
    CP 128
    JP Z,regex36_restore
    CP 64
    JP Z,local32_restore_glob
    LD HL,(LC32_RESTORE_HASH)
    LD DE,(LC32_RESTORE_HASH+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,local32_restore_arguments
    LD HL,VC_ITEM+12
    LD DE,LC32_ARRAY_INDEX
    LD BC,8
    LDIR
    LD HL,LC32_ARRAY_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,H32_VALUE
    LD DE,A32_VALUE
    LD BC,4
    LDIR
    LD HL,(LC32_RESTORE_HASH)
    LD DE,(LC32_RESTORE_HASH+2)
    CALL av32_set
    RET C
local32_trim_array:
    LD HL,(LC32_RESTORE_HASH)
    LD DE,(LC32_RESTORE_HASH+2)
    CALL av32_length
    RET C
    LD BC,(LC32_ARRAY_LENGTH)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    LD B,A
    EX DE,HL
    LD DE,(LC32_ARRAY_LENGTH+2)
    SBC HL,DE
    JP C,local32_restored
    LD A,H
    OR L
    OR B
    JP Z,local32_restored
    LD HL,(LC32_RESTORE_HASH)
    LD DE,(LC32_RESTORE_HASH+2)
    CALL av32_length
    RET C
    CALL caller32_depth_decrement
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    LD HL,(LC32_RESTORE_HASH)
    LD DE,(LC32_RESTORE_HASH+2)
    CALL av32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,local32_restored
    LD HL,(LC32_RESTORE_HASH)
    LD DE,(LC32_RESTORE_HASH+2)
    CALL av32_pop
    RET C
    CALL sv32_release
    RET C
    JR local32_trim_array
