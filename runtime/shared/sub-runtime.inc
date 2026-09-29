; Named, argument-free calls. Perl calls use resident frames, not recursive
; Z80 CALLs. SV ownership moves to/from pad-save cells on recursive entry.
m11_init:
    LD HL,M14_STATE_BASE
    LD DE,M14_STATE_BASE+1
    LD BC,M14_STATE_END-M14_STATE_BASE-1
    LD (HL),0
    LDIR
    LD HL,M11_STATE_BASE
    LD DE,M11_STATE_BASE+1
    LD BC,M11_STATE_END-M11_STATE_BASE-1
    LD (HL),0
    LDIR
    LD HL,FUNC_BASE
    LD DE,FUNC_BASE+1
    LD BC,FUNC_END-FUNC_BASE-1
    LD (HL),0
    LDIR
    LD HL,CALL_BASE
    LD (CALL_SP),HL
    LD (CALL_HIGH_WATER),HL
    LD HL,PAD_SAVE_BASE
    LD (PAD_SAVE_SP),HL
    LD (PAD_SAVE_HIGH_WATER),HL
    LD HL,VALUE_BASE
    LD (VALUE_FLOOR),HL
    JP m12_init
m11_frame:
    LD HL,(CALL_SP)
    LD DE,CALL_FRAME
    OR A
    SBC HL,DE
    RET
; Carry = current call wants a scalar result. Preserve HL,BC.
m11_wants_result:
    PUSH HL
    LD HL,(CALL_SP)
    LD DE,CALL_BASE
    OR A
    SBC HL,DE
    JR Z,m11_wants_no
    CALL m11_frame
    LD DE,12
    ADD HL,DE
    LD A,(HL)
    OR A
    JR Z,m11_wants_no
    POP HL
    SCF
    RET
m11_wants_no:
    POP HL
    OR A
    RET
; Borrowed ID -> an owned snapshot. PV bytes stay immutable/shared.
m11_clone:
    CALL resolve_sv
    LD A,(HL)
    OR A
    JR Z,m11_clone_undef
    PUSH HL
    CALL sv_alloc
    PUSH HL
    CALL resolve_sv
    EX DE,HL
    POP BC
    POP HL
    PUSH BC
    CALL pv_retain_value
    CALL sv_copy_payload
    POP HL
    RET
m11_clone_undef:
    LD HL,0
    RET
; Preserve caller registers while saving a statement value in scalar calls.
m11_record_result:
    PUSH AF
    PUSH BC
    PUSH DE
    PUSH HL
    CALL m11_wants_result
    JR NC,m11_record_done
    CALL m15_record_value
    CALL m11_store_result
m11_record_done:
    POP HL
    POP DE
    POP BC
    POP AF
    RET
; HL=new owned scalar; replace the frame's previous statement value.
m11_store_result:
    PUSH HL
    CALL m11_frame
    LD DE,10
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    DEC HL
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    INC HL
    LD (HL),0
    EX DE,HL
    JP sv_release
m11_record_iv:
    CALL m11_wants_result
    RET NC
    PUSH HL
    CALL sv_alloc
    PUSH HL
    CALL resolve_sv
    POP BC
    POP DE
    PUSH BC
    CALL m3_write_iv
    POP HL
    CALL m11_record_result
    JP sv_release
m11_assignment_result:
    LD L,(IX+10)
    LD H,(IX+11)
    CALL binding_slot
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    BIT 2,(IX+1)
    JP NZ,m13_assignment_result
    CALL m11_record_result
    JP m3_statement_done
m11_update_result:
    ; Select the array/argument result as a tail path. Do not discard a raw
    ; return address inside the helper: bank calls carry a saved mapping too.
    BIT 3,(IX+1)
    JP NZ,m14_update_result
    BIT 1,(IX+1)
    JR Z,m11_assignment_result
    BIT 2,(IX+1)
    JP NZ,m13_update_result
    JP m3_statement_done
; Preserve the old scalar for postfix. Perl special-cases undef++ to 0,
; while undef-- returns undef (pp.c S_postincdec_common).
m11_before_update:
    BIT 1,(IX+1)
    RET Z
    BIT 2,(IX+1)
    JP NZ,m13_before_update
    LD A,(HL)
    OR A
    JR NZ,m11_before_copy
    LD A,(IX+0)
    CP OP_INC
    JR NZ,m11_before_copy
    LD HL,0
    JR m11_record_iv
m11_before_copy:
    LD HL,(ASSIGN_TARGET)
    JP m11_record_result
m11_block_result:
    CALL m11_wants_result
    RET NC
    LD HL,0
    JP m11_store_result
m11_unspecified_result:
    CALL m11_block_result
    CALL m11_wants_result
    RET NC
    CALL m11_frame
    LD DE,13
    ADD HL,DE
    LD (HL),1
    RET
; Function records: name ID, entry OP, root OP, compilation-unit ID.
m11_function_address:
    LD A,H
    OR L
    JP Z,error_op
    PUSH HL
    LD DE,(FUNC_COUNT)
    OR A
    SBC HL,DE
    JR C,m11_function_valid
    JP NZ,error_op
m11_function_valid:
    POP HL
    DEC HL
    LD DE,FUNC_BASE
    JP m3_sv_address
pp_entersub:
    LD L,(IX+10)
    LD H,(IX+11)
    LD (FUNC_ID),HL
    CALL m11_function_address
    LD (FUNC_CURSOR),HL
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD A,D
    OR E
    JP Z,m11_undefined
    LD HL,(FUNC_CURSOR)
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL m12_unit_address
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL m12_cv_retain
    LD (CALL_CODE),HL
    JR m12_enter_code
m12_enter_code:
    LD HL,(CALL_CODE)
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (CALL_UNIT),DE
    EX DE,HL
    CALL m12_unit_address
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    PUSH DE
    LD HL,(CALL_SP)
    LD DE,CALL_END
    OR A
    SBC HL,DE
    JP NC,m11_error_depth
    CALL m15_enter_arguments
    CALL m14_save_marks
    LD HL,(CALL_SP)
    LD (CALL_CURSOR),HL
    LD E,(IX+4)
    LD D,(IX+5)
    CALL m11_write_word
    LD DE,(VALUE_FLOOR)
    CALL m11_write_word
    LD DE,(SCOPE_SP)
    CALL m11_write_word
    LD DE,(PAD_SAVE_SP)
    CALL m11_write_word
    LD DE,(CALL_CODE)
    CALL m11_write_word
    LD DE,0
    CALL m11_write_word
    ; flags: scalar, void, inherited, list, inherited-list-or-void.
    PUSH HL
    LD A,(IX+1)
    CALL m15_call_context
    POP HL
    LD (HL),A
    INC HL
    LD (HL),0
    INC HL
    LD DE,(CURRENT_OP)
    CALL m11_write_word
    LD DE,(ARG_PREVIOUS)
    CALL m11_write_word
    LD DE,14
    ADD HL,DE
    LD (CALL_SP),HL
    LD DE,(CALL_HIGH_WATER)
    PUSH HL
    OR A
    SBC HL,DE
    POP HL
    JR C,m11_call_peak_ready
    LD (CALL_HIGH_WATER),HL
m11_call_peak_ready:
    LD HL,(VALUE_SP)
    LD (VALUE_FLOOR),HL
    LD HL,(CALL_UNIT)
    LD (FUNC_UNIT),HL
    LD HL,PAD_BASE
    LD BC,(PAD_COUNT)
m11_call_save_loop:
    LD A,B
    OR C
    JR Z,m11_call_saved
    PUSH BC
    PUSH HL
    LD DE,7
    ADD HL,DE
    LD A,(FUNC_UNIT)
    CP (HL)
    JR NZ,m11_call_save_next
    POP HL
    PUSH HL
    LD DE,4
    ADD HL,DE
    CALL m12_save_pad
    PUSH HL
    LD DE,PAD_BASE+4
    OR A
    SBC HL,DE
    SRL H
    RR L
    SRL H
    RR L
    LD DE,SEED_BASE
    ADD HL,DE
    LD E,(HL)
    LD (HL),0
    INC HL
    LD D,(HL)
    LD (HL),0
    POP HL
    LD (HL),E
    INC HL
    LD (HL),D
m11_call_save_next:
    POP HL
    LD DE,8
    ADD HL,DE
    POP BC
    DEC BC
    JR m11_call_save_loop
m11_call_saved:
    CALL m12_install_captures
    POP HL
    RET
; Write DE to HL and advance HL by two. Preserve DE,BC.
m11_write_word:
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    RET
pp_return:
    JP m15_return
m15_old_return:
    LD HL,(CALL_SP)
    LD DE,CALL_BASE
    OR A
    SBC HL,DE
    JP Z,m11_error_return
    BIT 0,(IX+1)
    JR Z,m11_return_empty
    CALL pop_sv
    PUSH HL
    CALL m11_wants_result
    JR NC,m11_return_discard
    CALL m11_clone
    LD (RETURN_VALUE),HL
    POP HL
    CALL sv_release
    JR m11_return_finish
m11_return_discard:
    POP HL
    CALL sv_release
m11_return_empty:
    LD HL,0
    LD (RETURN_VALUE),HL
    JR m11_return_finish
pp_leavesub:
    CALL m11_frame
    LD DE,13
    ADD HL,DE
    LD A,(HL)
    OR A
    JP NZ,m11_error_unspecified
    DEC HL
    DEC HL
    LD D,(HL)
    LD (HL),0
    DEC HL
    LD E,(HL)
    LD (HL),0
    LD (RETURN_VALUE),DE
m11_return_finish:
    ; Remove only callee temporaries. Caller's pending operands remain below.
    LD HL,(VALUE_SP)
    LD DE,(VALUE_FLOOR)
    OR A
    SBC HL,DE
    JR Z,m11_return_restore
    JP C,error_underflow
    CALL pop_sv
    CALL sv_release
    JR m11_return_finish
m11_return_restore:
    CALL m16_return_loops
    CALL m14_restore_marks
    CALL m11_frame
    LD (CALL_CURSOR),HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD (RETURN_OP),DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD (VALUE_FLOOR),DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD (SCOPE_SP),DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD (SAVED_PAD_FLOOR),DE
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL sv_release
m11_restore_pad_loop:
    LD HL,(PAD_SAVE_SP)
    LD DE,(SAVED_PAD_FLOOR)
    OR A
    SBC HL,DE
    JR Z,m11_return_restored
    LD HL,(PAD_SAVE_SP)
    DEC HL
    LD B,(HL)
    DEC HL
    LD C,(HL)
    DEC HL
    LD D,(HL)
    DEC HL
    LD E,(HL)
    LD (PAD_SAVE_SP),HL
    EX DE,HL
    LD E,(HL)
    LD (HL),C
    INC HL
    LD D,(HL)
    LD (HL),B
    EX DE,HL
    CALL sv_release
    JR m11_restore_pad_loop
m11_return_restored:
    LD HL,(CALL_CURSOR)
    LD (CALL_SP),HL
    LD DE,8
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL m12_cv_release
    CALL m15_return_arguments
    CALL m15_push_return
    LD HL,(RETURN_OP)
    RET
m11_undefined:
    LD HL,m11_msg_undefined
    CALL m2_write_message
    LD HL,(FUNC_CURSOR)
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL m3_name_address
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    EX DE,HL
m11_undefined_name:
    LD A,(HL)
    OUT (PORT_STDERR),A
    INC HL
    DEC BC
    LD A,B
    OR C
    JR NZ,m11_undefined_name
    LD A,E_UNDEFINED_SUB
    LD HL,m11_msg_called
    JP m2_fail
m11_error_return:
    LD A,E_RETURN_OUTSIDE
    LD HL,m11_msg_return
    JP m2_fail
m11_error_depth:
    LD A,E_CALL_DEPTH
    LD HL,m11_msg_depth
    JP m2_fail
m11_error_pad_save:
    LD A,E_PAD_SAVE
    LD HL,m11_msg_pad_save
    JP m2_fail
m11_error_unspecified:
    LD A,E_UNSPECIFIED_RETURN
    LD HL,m11_msg_unspecified
    JP m2_fail
m11_msg_undefined: DB "Undefined subroutine &main::",0
m11_msg_called: DB " called",0
m11_msg_return: DB "Can't return outside a subroutine",0
m11_msg_depth: DB "Z80 call stack capacity error",0
m11_msg_pad_save: DB "Z80 saved pad capacity error",0
m11_msg_unspecified: DB "Z80 unspecified loop return value; use explicit return",0
; Perl's false comparison value has numeric 0 and textual empty. Keep IV as
; numeric payload; bit0 of IV's second byte marks this boolean string form.
m11_push_false:
    LD DE,0
    LD C,129
m11_push_boolean:
    PUSH BC
    PUSH DE
    CALL sv_alloc
    POP DE
    POP BC
    PUSH HL
    PUSH DE
    CALL resolve_sv
    POP DE
    PUSH HL
    CALL m3_write_iv
    POP HL
    INC HL
    LD (HL),C
    POP HL
    CALL push_owned_sv
    JP op_next
