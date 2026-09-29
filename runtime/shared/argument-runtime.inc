m15_argument_slot:
    LD HL,ARG_CURRENT
    RET
; Runtime context 0=void, 1=scalar, 2=list; preserve BC,HL.
m15_current_context:
    PUSH HL
    PUSH DE
    LD HL,(CALL_SP)
    LD DE,CALL_BASE
    OR A
    SBC HL,DE
    LD A,0
    JR Z,m15_current_done
    CALL m11_frame
    LD DE,12
    ADD HL,DE
    LD A,(HL)
m15_current_done:
    POP DE
    POP HL
    RET
m15_call_context:
    OR A
    JR Z,m15_context_scalar
    CP 1
    JR Z,m15_context_void
    CP 3
    JR Z,m15_context_list_value
    CP 4
    JR Z,m15_context_optional
    JP m20_expression_context
m15_context_optional:
    CALL m20_expression_context
    CP 2
    RET Z
m15_context_void:
    XOR A
    RET
m15_context_scalar:
    LD A,1
    RET
m15_context_list_value:
    LD A,2
    RET
; Return NZ for list execution. Other flags are preserved.
m15_list_context:
    BIT 5,(IX+1)
    JR Z,m15_static_list
    CALL m20_expression_context
    CP 2
    JR Z,m15_dynamic_list
    XOR A
    RET
m15_dynamic_list:
    LD A,1
    OR A
    RET
m15_static_list:
    BIT 6,(IX+1)
    RET
pp_wantarray:
    CALL m20_want_context
    OR A
    JR Z,m15_want_void
    CP 1
    JP Z,m11_push_false
    JP m4_compare_true
m15_want_void:
    CALL sv_alloc_readonly_undef
    CALL push_owned_sv
    JP op_next
; Code reference precedes the argument mark and is evaluated before arguments.
m15_code_argument:
    CALL m14_mark_pop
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
    EX DE,HL
    DEC HL
    LD D,(HL)
    DEC HL
    LD E,(HL)
    EX DE,HL
    RET
; Transfer the marked argument owners into a fresh AV. Localize @_ per call.
m15_enter_arguments:
    LD HL,(ARG_CURRENT)
    LD (ARG_PREVIOUS),HL
    LD HL,(VALUE_SP)
    LD (ARG_END),HL
    CALL m14_mark_pop
    LD (ARG_BEGIN),HL
    XOR A
    CALL m15_pack_range
    LD (ARG_CURRENT),HL
    LD HL,(ARG_BEGIN)
    LD A,(IX+0)
    CP OP_CALLREF
    JR NZ,m15_args_stack_ready
    DEC HL
    DEC HL
m15_args_stack_ready:
    LD (VALUE_SP),HL
    RET
; ARG_BEGIN..ARG_END owned IDs -> owned AV; A=0 transfer, A=1 snapshot.
m15_pack_range:
    LD (RETURN_CONTEXT),A
    CALL sv_alloc
    LD (ARG_NEW),HL
    CALL resolve_sv
    LD (HL),SV_AV
    LD HL,(ARG_NEW)
    CALL m14_av_read
    LD HL,(ARG_END)
    LD DE,(ARG_BEGIN)
    OR A
    SBC HL,DE
    SRL H
    RR L
    PUSH HL
    CALL m14_av_reserve
    POP HL
    CALL m14_av_set_length
    LD HL,(ARG_BEGIN)
    LD (ARG_INDEX),HL
    LD HL,(AV_VECTOR)
    PUSH HL
m15_pack_loop:
    LD HL,(ARG_INDEX)
    LD DE,(ARG_END)
    OR A
    SBC HL,DE
    JR Z,m15_pack_done
    LD HL,(ARG_INDEX)
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD (ARG_INDEX),HL
    EX DE,HL
    LD A,(RETURN_CONTEXT)
    OR A
    CALL NZ,m11_clone
    LD A,(RETURN_CONTEXT)
    OR A
    CALL Z,fold_argument_copy
    POP DE
    EX DE,HL
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    PUSH HL
    JR m15_pack_loop
m15_pack_done:
    POP HL
    LD HL,(ARG_NEW)
    RET
; Discard consumes a marked expression range; tail expressions inherit context.
m15_discard:
    LD HL,(VALUE_SP)
    LD (ARG_END),HL
    CALL m14_mark_pop
    LD (ARG_BEGIN),HL
    CALL m15_collect_result
    JP m3_statement_done
m15_return:
    JP m20_return_check
m20_normal_return:
    LD HL,(CALL_SP)
    LD DE,CALL_BASE
    OR A
    SBC HL,DE
    JP Z,m11_error_return
    LD HL,(VALUE_SP)
    LD (ARG_END),HL
    CALL m14_mark_pop
    LD (ARG_BEGIN),HL
    CALL m15_collect_result
    JP pp_leavesub
; Store a detached return snapshot, then release all expression temporaries.
m15_collect_result:
    CALL m15_current_context
    OR A
    JR Z,m15_collect_release
    CP 2
    JR Z,m15_collect_list
    LD HL,(ARG_END)
    LD DE,(ARG_BEGIN)
    OR A
    SBC HL,DE
    LD HL,0
    JR Z,m15_collect_store
    LD HL,(ARG_END)
    DEC HL
    LD D,(HL)
    DEC HL
    LD E,(HL)
    EX DE,HL
    CALL m11_clone
    JR m15_collect_store
m15_collect_list:
    LD A,1
    CALL m15_pack_range
m15_collect_store:
    CALL m11_store_result
m15_collect_release:
    LD HL,(VALUE_SP)
    LD DE,(ARG_BEGIN)
    OR A
    SBC HL,DE
    RET Z
    CALL pop_sv
    CALL sv_release
    JR m15_collect_release
; CALL_SP already points at the frame being removed; preserve its result context.
m15_return_arguments:
    LD HL,(CALL_CURSOR)
    LD DE,12
    ADD HL,DE
    LD A,(HL)
    LD (RETURN_CONTEXT),A
    LD DE,4
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD HL,(ARG_CURRENT)
    LD (ARG_CURRENT),DE
    JP sv_release
m15_push_return:
    LD A,(RETURN_CONTEXT)
    CP 2
    LD HL,(RETURN_VALUE)
    JP NZ,push_owned_sv
    LD A,H
    OR L
    RET Z
    PUSH HL
    CALL m14_av_read
    CALL m14_av_list
    POP HL
    JP sv_release
; Deferred element aliases hold their array owner and a signed index. Reads do
; not allocate an element. Writes resolve against the current array contents.
m15_read_alias:
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    PUSH BC
    EX DE,HL
    CALL resolve_sv
    LD DE,4
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    POP BC
    PUSH HL
    LD H,B
    LD L,C
    BIT 7,H
    JR Z,m15_read_alias_positive
    ADD HL,DE
    BIT 7,H
    JR NZ,m15_read_alias_missing
m15_read_alias_positive:
    PUSH HL
    OR A
    SBC HL,DE
    POP BC
    JR NC,m15_read_alias_missing
    POP HL
    DEC HL
    DEC HL
    LD D,(HL)
    DEC HL
    LD E,(HL)
    LD H,B
    LD L,C
    ADD HL,HL
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    JP resolve_sv
m15_read_alias_missing:
    POP HL
    LD HL,SHARED_UNDEF
    RET
m15_release_alias:
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL sv_release
    JP pv_owner_done
; HL owned possibly-deferred ID -> owned writable ID.
m15_owned_writable:
    ; Keep the input owner visible if writable validation terminates execution.
    PUSH HL
    CALL push_owned_sv
    POP HL
    CALL m15_writable
    CALL sv_retain
    PUSH HL
    CALL pop_sv
    CALL sv_release
    POP HL
    RET
; HL borrowed possibly-deferred ID -> borrowed writable ID.
m15_writable:
    LD A,H
    CP 1
    JP C,m15_readonly
    JR NZ,m15_writable_pool
    LD A,L
    OR A
    JP Z,m15_readonly
m15_writable_pool:
    PUSH HL
    CALL resolve_sv_raw
    INC HL
    BIT 7,(HL)
    JP NZ,m15_readonly
    DEC HL
    LD A,(HL)
    CP SV_HALIAS
    JP Z,m17_write_alias
    CP SV_ALIAS
    JR Z,m15_write_alias
    POP HL
    RET
m15_write_alias:
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    LD (ALIAS_INDEX),BC
    EX DE,HL
    CALL m14_av_read
    LD HL,(ALIAS_INDEX)
    BIT 7,H
    JR Z,m15_alias_positive
    LD DE,(AV_LENGTH)
    ADD HL,DE
    BIT 7,H
    JP NZ,m14_error_index
m15_alias_positive:
    LD (AV_INDEX),HL
    LD DE,(AV_LENGTH)
    OR A
    SBC HL,DE
    JR C,m15_alias_cell
    LD HL,(AV_INDEX)
    INC HL
    PUSH HL
    CALL m14_av_reserve
    POP HL
    CALL m14_av_set_length
m15_alias_cell:
    CALL m14_av_cell
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD A,D
    OR E
    JR NZ,m15_alias_ready
    DEC HL
    PUSH HL
    CALL sv_alloc
    EX DE,HL
    POP HL
    LD (HL),E
    INC HL
    LD (HL),D
m15_alias_ready:
    POP HL
    EX DE,HL
    JR m15_writable
m15_new_alias:
    LD HL,(AV_ID)
    LD (ALIAS_ARRAY),HL
    CALL sv_retain
    CALL sv_alloc
    PUSH HL
    CALL resolve_sv_raw
    LD (HL),SV_ALIAS
    INC HL
    INC HL
    LD DE,(ALIAS_ARRAY)
    CALL m11_write_word
    LD DE,(AV_INDEX)
    CALL m11_write_word
    POP HL
    CALL push_owned_sv
    JP op_next
m15_readonly:
    LD A,E_READONLY
    LD HL,m15_msg_readonly
    JP m2_fail
m15_msg_readonly: DB "Modification of a read-only value attempted",0

m15_push_argument_element:
    LD A,H
    OR L
    JP NZ,push_sv
    BIT 1,(IX+1)
    JR NZ,m15_new_alias
    JP push_sv

; A branch condition or warn result is one value even in list context.
m15_record_value:
    CALL m15_current_context
    CP 2
    JP NZ,fold_return_copy
    CALL fold_return_copy
    PUSH HL
    CALL sv_alloc
    PUSH HL
    LD BC,2
    CALL pv_alloc
    POP DE
    POP BC
    PUSH DE
    LD (HL),C
    INC HL
    LD (HL),B
    DEC HL
    PUSH HL
    EX DE,HL
    CALL resolve_sv
    LD (HL),SV_AV
    INC HL
    INC HL
    POP DE
    CALL m11_write_word
    LD DE,1
    CALL m11_write_word
    POP HL
    RET
