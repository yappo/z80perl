; All operands remain owned on the value stack until the result is built.
; These OPs never execute user code while their scratch/views are live.
pp_length:
    LD HL,1
    CALL m19_fixed_range
    XOR A
    CALL m19_arg
    PUSH HL
    CALL resolve_sv
    LD A,(HL)
    POP HL
    OR A
    JP Z,m19_return_undef
    CALL m10_string_view
    LD H,B
    LD L,C
    JP m19_return_number
pp_index:
    CALL m19_op_range
    LD HL,0
    LD (STR_OFFSET),HL
    LD A,(STR_ARG_COUNT)
    CP 3
    JR NZ,m19_index_offset
    LD A,2
    CALL m19_arg
    CALL sv_number
    BIT 7,H
    JR Z,m19_index_save_offset
    LD HL,0
m19_index_save_offset:
    LD (STR_OFFSET),HL
m19_index_offset:
    CALL m19_source_view
    LD A,1
    CALL m19_arg
    CALL m10_string_view
    LD (STR_REPL_PTR),HL
    LD (STR_REPL_LEN),BC
    LD HL,(STR_OFFSET)
    LD DE,(STR_SOURCE_LEN)
    OR A
    SBC HL,DE
    JR C,m19_index_limit
    LD (STR_OFFSET),DE
m19_index_limit:
    LD HL,(STR_SOURCE_LEN)
    LD DE,(STR_REPL_LEN)
    OR A
    SBC HL,DE
    JR C,m19_index_missing
    LD (STR_LIMIT),HL
m19_index_next:
    LD HL,(STR_LIMIT)
    LD DE,(STR_OFFSET)
    OR A
    SBC HL,DE
    JR C,m19_index_missing
    LD HL,(STR_SOURCE_PTR)
    ADD HL,DE
    LD DE,(STR_REPL_PTR)
    LD BC,(STR_REPL_LEN)
m19_index_compare:
    LD A,B
    OR C
    JR Z,m19_index_found
    LD A,(DE)
    CP (HL)
    JR NZ,m19_index_advance
    INC DE
    INC HL
    DEC BC
    JR m19_index_compare
m19_index_advance:
    LD HL,(STR_OFFSET)
    INC HL
    LD (STR_OFFSET),HL
    JR m19_index_next
m19_index_found:
    LD HL,(STR_OFFSET)
    JP m19_return_number
m19_index_missing:
    LD HL,0xFFFF
    JP m19_return_number

pp_substr:
    CALL m19_op_range
    LD A,1
    CALL m19_arg
    CALL sv_number
    LD (STR_OFFSET),HL
    LD A,(STR_ARG_COUNT)
    CP 3
    JR C,m19_substr_source
    LD A,2
    CALL m19_arg
    CALL sv_number
    LD (STR_LIMIT),HL
m19_substr_source:
    BIT 0,(IX+1)
    JP NZ,m19_new_alias
    CALL m19_source_view
    CALL m19_slice_range
    JP C,m19_substr_outside
    LD BC,(STR_SLICE_LEN)
    LD HL,(STR_SOURCE_PTR)
    LD DE,(STR_OFFSET)
    ADD HL,DE
    CALL m19_new_pv
    LD (STR_OLD_RESULT),HL
    LD A,(STR_ARG_COUNT)
    CP 4
    JP NZ,m19_return_owned
    LD A,3
    CALL m19_arg
    CALL m10_string_view
    LD (STR_REPL_PTR),HL
    LD (STR_REPL_LEN),BC
    CALL m19_replace_slice
    LD HL,(STR_OLD_RESULT)
    JP m19_return_owned
m19_slice_range:
    ; Negative position is relative to the end, without 16-bit overflow.
    LD HL,(STR_OFFSET)
    LD DE,(STR_SOURCE_LEN)
    BIT 7,H
    JR Z,m19_substr_positive
    ADD HL,DE
    LD (STR_OFFSET),HL
    BIT 7,H
    JR NZ,m19_substr_end
m19_substr_positive:
    OR A
    SBC HL,DE
    JR Z,m19_substr_end
    JR NC,m19_range_outside
m19_substr_end:
    LD A,(STR_ARG_COUNT)
    CP 3
    LD HL,(STR_SOURCE_LEN)
    JR C,m19_substr_end_ready
    LD DE,(STR_LIMIT)
    BIT 7,D
    JR NZ,m19_substr_end_negative
    LD HL,(STR_OFFSET)
    BIT 7,H
    JR NZ,m19_substr_end_add
    ; Clamp positive length before addition, avoiding signed overflow.
    LD HL,(STR_SOURCE_LEN)
    LD BC,(STR_OFFSET)
    OR A
    SBC HL,BC
    OR A
    SBC HL,DE
    LD HL,(STR_SOURCE_LEN)
    JR C,m19_substr_end_ready
    LD HL,(STR_OFFSET)
    JR m19_substr_end_add
m19_substr_end_negative:
    LD HL,(STR_SOURCE_LEN)
m19_substr_end_add:
    ADD HL,DE
m19_substr_end_ready:
    BIT 7,H
    JR NZ,m19_substr_clipped_end
    LD DE,(STR_SOURCE_LEN)
    OR A
    SBC HL,DE
    ADD HL,DE
    JR C,m19_substr_clipped_end
    EX DE,HL
m19_substr_clipped_end:
    ; HL=end, DE=start. Clip the intersection or report wholly outside.
    LD DE,(STR_OFFSET)
    BIT 7,H
    JR Z,m19_substr_start_clip
    BIT 7,D
    JR NZ,m19_range_outside
    LD HL,0
m19_substr_start_clip:
    BIT 7,D
    JR Z,m19_substr_length
    LD DE,0
    LD (STR_OFFSET),DE
m19_substr_length:
    OR A
    SBC HL,DE
    JR NC,m19_substr_length_ready
    LD HL,0
m19_substr_length_ready:
    LD (STR_SLICE_LEN),HL
    OR A
    RET
m19_range_outside:
    SCF
    RET
m19_replace_slice:
    LD BC,(STR_REPL_LEN)
    LD HL,(STR_SOURCE_LEN)
    LD DE,(STR_SLICE_LEN)
    OR A
    SBC HL,DE
    ADD HL,BC
    JP C,pv_error_capacity
    LD (STR_LENGTH),HL
    LD B,H
    LD C,L
    CALL pv_alloc
    LD (STR_BUFFER),HL
    EX DE,HL
    LD HL,(STR_SOURCE_PTR)
    LD BC,(STR_OFFSET)
    CALL m19_copy_bytes
    LD HL,(STR_REPL_PTR)
    LD BC,(STR_REPL_LEN)
    CALL m19_copy_bytes
    LD HL,(STR_OFFSET)
    LD BC,(STR_SLICE_LEN)
    ADD HL,BC
    LD BC,(STR_SOURCE_LEN)
    PUSH HL
    OR A
    SBC HL,BC
    CALL m3_neg_hl
    LD B,H
    LD C,L
    POP HL
    PUSH DE
    LD DE,(STR_SOURCE_PTR)
    ADD HL,DE
    POP DE
    CALL m19_copy_bytes
    CALL m19_buffer_sv
    LD (STR_NEW_RESULT),HL
    LD DE,(STR_SOURCE_ID)
    CALL m14_copy_value
    CALL sv_release
    RET
m19_substr_outside:
    LD A,(STR_ARG_COUNT)
    CP 4
    JP NZ,m19_return_undef
m19_substr_error:
    LD A,E_SUBSTR
    LD HL,m19_substr_message
    JP m2_fail
m19_substr_message: DB "substr outside of string",0

; JOIN owns a marked scalar separator followed by a flattened list. Measure
; then copy; use no intermediate concatenation buffers.
pp_string_join:
    CALL m14_mark_pop
    LD (STR_ARG_BEGIN),HL
    LD (STR_START),HL
    LD HL,(VALUE_SP)
    LD (STR_END),HL
    XOR A
    CALL m19_arg
    LD (STR_SEP_ID),HL
    LD HL,0
    LD (STR_LENGTH),HL
    CALL m19_join_reset
m19_join_measure:
    CALL m19_join_next
    JR C,m19_join_measured
    LD HL,(STR_LENGTH)
    ADD HL,BC
    JP C,pv_error_capacity
    LD (STR_LENGTH),HL
    JR m19_join_measure
m19_join_measured:
    LD BC,(STR_LENGTH)
    CALL pv_alloc
    LD (STR_BUFFER),HL
    LD (STR_DEST),HL
    CALL m19_join_reset
m19_join_copy:
    CALL m19_join_next
    JR C,m19_join_done
    LD DE,(STR_DEST)
    CALL m19_copy_bytes
    LD (STR_DEST),DE
    JR m19_join_copy
m19_join_done:
    CALL m19_buffer_sv
    JP m19_return_owned
m19_join_reset:
    LD HL,(STR_ARG_BEGIN)
    INC HL
    INC HL
    LD (STR_CURSOR),HL
    XOR A
    LD (STR_PIECE),A
    RET
m19_join_next:
    LD HL,(STR_CURSOR)
    LD DE,(STR_END)
    OR A
    SBC HL,DE
    JP Z,m10_views_end
    LD A,(STR_PIECE)
    OR A
    JR Z,m19_join_item
    XOR A
    LD (STR_PIECE),A
    LD HL,(STR_SEP_ID)
    CALL m10_string_view
    OR A
    RET
m19_join_item:
    LD A,1
    LD (STR_PIECE),A
    JP m10_next_view

; Capture first argument string and protect the small conversion scratch from
; the second m10_string_view. Existing PV buffers remain owned and immutable.
m19_source_view:
    XOR A
    CALL m19_arg
m19_source_id_view:
    LD (STR_SOURCE_ID),HL
    PUSH HL
    CALL resolve_sv
    LD A,(HL)
    POP HL
    PUSH AF
    CALL m10_string_view
    LD (STR_SOURCE_LEN),BC
    POP AF
    CP SV_PV
    JR Z,m19_source_ready
    LD A,B
    OR C
    JR Z,m19_source_ready
    LD DE,EXPR_VIEW_BUFFER
    LDIR
    LD HL,EXPR_VIEW_BUFFER
m19_source_ready:
    LD (STR_SOURCE_PTR),HL
    RET
m19_op_range:
    LD L,(IX+10)
    LD H,(IX+11)
m19_fixed_range:
    LD (STR_ARG_COUNT),HL
    ADD HL,HL
    EX DE,HL
    LD HL,(VALUE_SP)
    OR A
    SBC HL,DE
    JP C,error_underflow
    LD (STR_ARG_BEGIN),HL
    LD DE,(VALUE_FLOOR)
    OR A
    SBC HL,DE
    JP C,error_underflow
    RET
; A=zero-based argument -> borrowed SV ID.
m19_arg:
    LD L,A
    LD H,0
    ADD HL,HL
    LD DE,(STR_ARG_BEGIN)
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    RET
m19_return_number:
    PUSH HL
    CALL m19_release_args
    POP HL
    JP m3_push_number
m19_return_undef:
    LD HL,0
m19_return_owned:
    PUSH HL
    CALL m19_release_args
    POP HL
    CALL push_owned_sv
    JP op_next
m19_release_args:
    LD HL,(VALUE_SP)
    LD DE,(STR_ARG_BEGIN)
    OR A
    SBC HL,DE
    RET Z
    CALL pop_sv
    CALL sv_release
    JR m19_release_args
; HL=bytes, BC=count -> one owned new PV SV. The source survives allocation.
m19_new_pv:
    PUSH HL
    LD (STR_LENGTH),BC
    CALL pv_alloc
    LD (STR_BUFFER),HL
    EX DE,HL
    POP HL
    LD BC,(STR_LENGTH)
    CALL m19_copy_bytes
m19_buffer_sv:
    CALL sv_alloc
    PUSH HL
    CALL resolve_sv
    LD (HL),SV_PV
    INC HL
    LD (HL),0
    INC HL
    LD DE,(STR_BUFFER)
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    LD DE,(STR_LENGTH)
    LD (HL),E
    INC HL
    LD (HL),D
    POP HL
    RET
m19_copy_bytes:
    LD A,B
    OR C
    RET Z
    LDIR
    RET
