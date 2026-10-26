; Debugger argument elements do not keep the callee's scalars alive. Managed
; IDs are never recycled: a removed/zero-refcount target reads as undef.
V32_DBARG EQU 23
CR42_ARGS EQU 0xEFE8
DB42_SOURCE EQU 0xCF00
DB42_INDEX EQU 0xCF04
DB42_COUNT EQU 0xCF08
DB42_OUTPUT EQU 0xCF0C
DB42_HISTORY EQU 0xCF10
DB42_TARGET EQU 0xCF14
DB42_VALUE EQU 0xCF18
DB42_VECTOR EQU 0xCF1C
weak42_resolve:
    LD HL,(L32_VIEW)
    CALL sv32_payload_id
    CALL weak42_live
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,alias32_resolve_next
    LD HL,(L32_CURRENT)
    LD DE,(L32_CURRENT+2)
    CALL sv32_view
    RET C
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,alias32_resolve_next
    LD A,(L32_MODE)
    AND 1
    JP Z,alias32_resolve_next
    CALL sv32_new
    RET C
    PUSH DE
    PUSH HL
    LD HL,(L32_CURRENT)
    LD DE,(L32_CURRENT+2)
    CALL sv32_view
    LD DE,20
    ADD HL,DE
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    DEC HL
    DEC HL
    DEC HL
    CALL named32_read_id
    JP alias32_resolve_next
weak42_live:
    PUSH DE
    PUSH HL
    CALL sv32_view
    POP HL
    POP DE
    RET NC
    CP MM_E_ABSENT
    JR Z,weak42_dead
    CP MM_E_FREE
    JR Z,weak42_dead
    SCF
    RET
weak42_dead:
    LD HL,0
    LD DE,0
    XOR A
    RET
weak42_new:
    LD A,2
    CALL alias32_resolve
    RET C
    LD (DB42_VALUE),HL
    LD (DB42_VALUE+2),DE
    CALL sv32_new
    RET C
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_DBARG
    LD DE,8
    ADD HL,DE
    EX DE,HL
    LD HL,DB42_VALUE
    LD BC,4
    LDIR
    POP HL
    POP DE
    XOR A
    RET
; Called with the calling execution page mapped, even for module traversal.
caller42_arguments_begin:
    LD HL,X32_ARGS
    LD DE,CR42_ARGS
    LD BC,4
    LDIR
    LD HL,X32_LOCALS
    LD DE,CR42_LOCALS
    LD BC,4
    LDIR
    LD HL,(X32_LOCALS)
    LD DE,(X32_LOCALS+2)
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,vec_length
    RET C
    LD (CR42_LOCAL_END),HL
    LD (CR42_LOCAL_END+2),DE
    RET
caller42_arguments_parent:
    LD HL,VC_ITEM+16
    LD DE,CR42_ARGS
    LD BC,4
    LDIR
    LD HL,VC_ITEM+56
    LD DE,CR42_LOCAL_END
    LD BC,4
    LDIR
    RET
caller42_dbargs:
    LD A,(OB32_FRAME+60)
    OR A
    RET NZ
    LD A,(OB32_FRAME+62)
    OR A
    RET Z
    LD HL,(X32_OP+24)
    LD DE,(X32_OP+26)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL pv32_capture
    RET C
    LD HL,(P32_LEFT+8)
    LD DE,2
    OR A
    SBC HL,DE
    LD A,H
    OR L
    RET NZ
    LD HL,(P32_LEFT+10)
    LD A,H
    OR L
    RET NZ
    LD HL,P32_LEFT+4
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(P32_LEFT)
    LD DE,(P32_LEFT+2)
    CALL buf_page
    RET C
    CALL byte32_map
    LD A,(HL)
    CP 68
    JP NZ,caller42_not_db
    INC HL
    LD A,(HL)
    CP 66
    JP NZ,caller42_not_db
    CALL caller42_original_args
    RET C
    LD HL,CR42_ARGS
    LD DE,DB42_SOURCE
    LD BC,4
    LDIR
    CALL av32_new
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD HL,0
    LD (DB42_OUTPUT),HL
    LD (DB42_OUTPUT+2),HL
    LD HL,(DB42_SOURCE)
    LD DE,(DB42_SOURCE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,caller42_publish
    CALL sv32_view
    RET C
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    LD (DB42_HISTORY),HL
    LD (DB42_HISTORY+2),DE
    LD A,H
    OR L
    OR D
    OR E
    JR Z,caller42_current
    CALL vec_length
    RET C
    CALL caller42_set_count
caller42_history_loop:
    CALL caller42_more
    JR NC,caller42_current
    LD HL,DB42_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(DB42_HISTORY)
    LD DE,(DB42_HISTORY+2)
    CALL vec_read
    RET C
    LD HL,(VC_ITEM)
    LD DE,(VC_ITEM+2)
    CALL weak42_live
    RET C
    CALL caller42_append
    RET C
    JR caller42_history_loop
caller42_current:
    LD HL,(DB42_SOURCE)
    LD DE,(DB42_SOURCE+2)
    CALL av32_length
    RET C
    CALL caller42_set_count
caller42_current_loop:
    CALL caller42_more
    JR NC,caller42_publish
    LD HL,DB42_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(DB42_SOURCE)
    LD DE,(DB42_SOURCE+2)
    CALL av32_get
    RET C
    CALL caller42_append
    RET C
    JR caller42_current_loop
caller42_publish:
    LD HL,caller42_key
    LD DE,S32_BYTES
    LD BC,9
    LDIR
    LD HL,9
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    CALL sv32_view
    CALL sv32_payload_id
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    CALL hv32_ensure
    RET C
    LD A,V32_AV
    LD (X32_CONTAINER_TYPE),A
    LD A,1
    LD (X32_CONTAINER_MODE),A
    CALL run32_array_value
    RET C
    LD HL,X32_EXTRA
    LD DE,CT32_DONOR
    LD BC,4
    LDIR
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    CALL collection32_exchange
    RET C
    LD HL,X32_EXTRA
    JP sv32_clear_owner
caller42_set_count:
    LD (DB42_COUNT),HL
    LD (DB42_COUNT+2),DE
    LD HL,0
    LD (DB42_INDEX),HL
    LD (DB42_INDEX+2),HL
    RET
caller42_more:
    LD HL,(DB42_INDEX)
    LD DE,(DB42_COUNT)
    OR A
    SBC HL,DE
    LD HL,(DB42_INDEX+2)
    LD DE,(DB42_COUNT+2)
    SBC HL,DE
    RET
caller42_append:
    CALL weak42_new
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,DB42_OUTPUT
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    CALL av32_set
    RET C
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
    LD HL,DB42_OUTPUT
    CALL run32_inc_cell
    LD HL,DB42_INDEX
    CALL run32_inc_cell
    XOR A
    RET
caller42_key:
    DB "@DB::args"

; Shift history is allocated only for argument AVs and only on first shift.
; Save the array primitive's scratch while resolving the outgoing alias.
args42_shift:
    LD HL,(A32_ID)
    LD DE,(A32_ID+2)
    CALL sv32_view
    RET C
    LD DE,3
    ADD HL,DE
    BIT 2,(HL)
    RET Z
    PUSH IX
    LD B,16
    LD HL,A32_ID
args42_save:
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH DE
    DJNZ args42_save
    CALL args42_shift_inner
    PUSH AF
    POP IX
    LD HL,A32_ID+31
    LD B,16
args42_restore:
    POP DE
    LD (HL),D
    DEC HL
    LD (HL),E
    DEC HL
    DJNZ args42_restore
    PUSH IX
    POP AF
    POP IX
    RET
args42_shift_inner:
    LD HL,A32_ID
    LD DE,DB42_TARGET
    LD BC,4
    LDIR
    LD HL,(A32_OLD)
    LD DE,(A32_OLD+2)
    LD A,2
    CALL alias32_resolve
    RET C
    LD (DB42_VALUE),HL
    LD (DB42_VALUE+2),DE
    LD HL,(DB42_TARGET)
    LD DE,(DB42_TARGET+2)
    CALL sv32_view
    RET C
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,args42_history_ready
    LD BC,4
    CALL vec_new
    RET C
    PUSH DE
    PUSH HL
    LD HL,(DB42_TARGET)
    LD DE,(DB42_TARGET+2)
    CALL sv32_view
    LD DE,12
    ADD HL,DE
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    DEC HL
    DEC HL
    DEC HL
    CALL named32_read_id
args42_history_ready:
    LD (DB42_VECTOR),HL
    LD (DB42_VECTOR+2),DE
    LD HL,DB42_VALUE
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,(DB42_VECTOR)
    LD DE,(DB42_VECTOR+2)
    JP vec_append
args42_mark:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD DE,3
    ADD HL,DE
    SET 2,(HL)
    POP HL
    POP DE
    XOR A
    RET
args42_drop_history:
    LD HL,(V32_DROPPING)
    LD DE,(V32_DROPPING+2)
    CALL sv32_raw_view
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP vec_delete

; Whole-array assignment discards Perl's shifted allocation prefix.
args42_reset_history:
    LD A,(CT32_TAG)
    CP V32_AV
    RET NZ
    LD HL,(CT32_TARGET)
    LD DE,(CT32_TARGET+2)
    CALL sv32_view
    RET C
    LD DE,12
    ADD HL,DE
    LD C,(HL)
    LD (HL),0
    INC HL
    LD B,(HL)
    LD (HL),0
    INC HL
    LD E,(HL)
    LD (HL),0
    INC HL
    LD D,(HL)
    LD (HL),0
    LD H,B
    LD L,C
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP vec_delete
; Unshift reuses the shifted prefix before allocating earlier slots.
args42_unshift_history:
    LD A,(CT32_FRONT)
    OR A
    RET Z
    LD HL,(CT32_TARGET)
    LD DE,(CT32_TARGET+2)
    CALL sv32_view
    RET C
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD (DB42_HISTORY),HL
    LD (DB42_HISTORY+2),DE
    CALL vec_length
    RET C
    LD BC,(CT32_DONOR_COUNT)
    OR A
    SBC HL,BC
    LD (VC_COUNT),HL
    EX DE,HL
    LD BC,(CT32_DONOR_COUNT+2)
    SBC HL,BC
    LD (VC_COUNT+2),HL
    JR NC,args42_unshift_resize
    LD HL,0
    LD (VC_COUNT),HL
    LD (VC_COUNT+2),HL
args42_unshift_resize:
    LD HL,(DB42_HISTORY)
    LD DE,(DB42_HISTORY+2)
    CALL vec_resize
    RET C
    ; Perl av_reify clears the shifted prefix when unshift makes @_ real.
    LD HL,(DB42_HISTORY)
    LD DE,(DB42_HISTORY+2)
    CALL vec_length
    RET C
    CALL caller42_set_count
args42_unshift_clear:
    CALL caller42_more
    RET NC
    LD HL,DB42_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,0
    LD (VC_ITEM),HL
    LD (VC_ITEM+2),HL
    LD HL,(DB42_HISTORY)
    LD DE,(DB42_HISTORY+2)
    CALL vec_write
    RET C
    LD HL,DB42_INDEX
    CALL run32_inc_cell
    JR args42_unshift_clear

CR42_LOCALS EQU 0xEFEC
CR42_LOCAL_END EQU 0xEFF0
; The first local @_ in this activation owns the original argument AV.
caller42_original_args:
    LD HL,OB32_FRAME+56
    LD DE,DB42_INDEX
    LD BC,4
    LDIR
caller42_local_loop:
    LD HL,(DB42_INDEX)
    LD DE,(CR42_LOCAL_END)
    OR A
    SBC HL,DE
    LD HL,(DB42_INDEX+2)
    LD DE,(CR42_LOCAL_END+2)
    SBC HL,DE
    RET NC
    LD HL,DB42_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(CR42_LOCALS)
    LD DE,(CR42_LOCALS+2)
    CALL vec_read
    RET C
    LD A,(VC_ITEM+20)
    CP 8
    JR Z,caller42_original_found
    LD HL,DB42_INDEX
    CALL run32_inc_cell
    JR caller42_local_loop
caller42_original_found:
    LD HL,VC_ITEM+4
    LD DE,CR42_ARGS
    LD BC,4
    LDIR
    XOR A
    RET

caller42_not_db:
    XOR A
    RET
