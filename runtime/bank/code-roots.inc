; Code operands have a lifetime independent of the physical OP arena.
; Unit128 +64 counts non-CV owners; +68 owns the static-GV pool.
; A completed function +56 owns an AV of its constants, GVs and nested
; anonymous function roots until the last non-CV unit owner leaves. After
; that it borrows the AV held by its CVs / enclosing anonymous definitions.
; CV capture key 0 owns an auxiliary PAD; PAD flag2 makes +12 own this AV.
; The existing ordinary SV refcounts remain responsible for user cycles.

; These wrappers separate an arena owner from a compiler/main-code owner.
; DE:HL and IX/IY are preserved, as with the public unit count operations.
code42_retain:
    JP unit32_retain_count
code42_release:
    PUSH DE
    PUSH HL
    CALL unit32_release_count
    POP HL
    POP DE
    RET
code42_root_retain:
    PUSH DE
    PUSH HL
    CALL unit32_view
    JR C,code42_count_return
    LD A,(HL)
    INC HL
    AND (HL)
    INC HL
    AND (HL)
    INC HL
    AND (HL)
    CP 255
    JP Z,unit32_count_overflow
    DEC HL
    DEC HL
    DEC HL
    LD DE,64
    ADD HL,DE
    LD A,(HL)
    INC HL
    AND (HL)
    INC HL
    AND (HL)
    INC HL
    AND (HL)
    CP 255
    JP Z,unit32_count_overflow
    DEC HL
    DEC HL
    DEC HL
    LD B,4
code42_root_increment:
    INC (HL)
    JR NZ,code42_count_ok
    INC HL
    DJNZ code42_root_increment
    JP unit32_count_overflow
code42_count_ok:
    XOR A
code42_count_return:
    POP HL
    POP DE
    RET
code42_root_release:
    PUSH DE
    PUSH HL
    CALL unit32_view
    JR C,code42_count_return
    LD DE,64
    ADD HL,DE
    PUSH HL
    LD B,4
code42_root_decrement:
    LD A,(HL)
    DEC (HL)
    OR A
    JR NZ,code42_root_decremented
    INC HL
    DJNZ code42_root_decrement
code42_root_decremented:
    POP HL
    LD A,(HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    JR NZ,code42_count_ok
    POP HL
    POP DE
    JP code42_drop_roots

; Local frame: unit0, function vector4, index8, length12.
code42_drop_roots:
    PUSH IY
    PUSH DE
    PUSH HL
    LD BC,0
    PUSH BC
    PUSH BC
    PUSH BC
    PUSH BC
    PUSH BC
    PUSH BC
    PUSH DE
    PUSH HL
    LD IY,0
    ADD IY,SP
    CALL unit32_view
    LD DE,40
    ADD HL,DE
    BIT 6,(HL)
    JR NZ,code42_drop_done
    SET 6,(HL)
    ; Detach main prototypes while the caller still holds the arena.
    CALL code42_frame_unit
    CALL cv35_detach_unit
    JR C,code42_drop_done
    CALL code42_frame_unit
    CALL unit32_view
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    LD (IY+4),L
    LD (IY+5),H
    LD (IY+6),E
    LD (IY+7),D
    LD A,H
    OR L
    OR D
    OR E
    JR Z,code42_drop_pools
    CALL vec_length
    LD (IY+12),L
    LD (IY+13),H
    LD (IY+14),E
    LD (IY+15),D
code42_drop_function:
    CALL code42_frame_next
    JR C,code42_drop_done
    OR A
    JR Z,code42_drop_pools
    CALL function32_view
    JR C,code42_drop_done
    LD DE,56
    ADD HL,DE
    ; Keep the weak metadata ID for CVs that still own this code.
    CALL named32_read_id
    CALL sv32_release
    JR C,code42_drop_done
    JR code42_drop_function
code42_drop_pools:
    CALL code42_frame_unit
    CALL unit32_view
    LD DE,12
    ADD HL,DE
    CALL sv32_clear_owner
    JR C,code42_drop_done
    CALL code42_frame_unit
    CALL unit32_view
    LD DE,68
    ADD HL,DE
    CALL sv32_clear_owner
code42_drop_done:
    PUSH AF
    POP BC
    LD HL,16
    ADD HL,SP
    LD SP,HL
    POP HL
    POP DE
    POP IY
    PUSH BC
    POP AF
    RET
code42_frame_unit:
    LD L,(IY+0)
    LD H,(IY+1)
    LD E,(IY+2)
    LD D,(IY+3)
    RET
code42_frame_next:
    LD L,(IY+8)
    LD H,(IY+9)
    LD E,(IY+12)
    LD D,(IY+13)
    OR A
    SBC HL,DE
    LD L,(IY+10)
    LD H,(IY+11)
    LD E,(IY+14)
    LD D,(IY+15)
    SBC HL,DE
    JR C,code42_frame_read
    XOR A
    RET
code42_frame_read:
    LD L,(IY+8)
    LD H,(IY+9)
    LD (VC_INDEX),HL
    LD L,(IY+10)
    LD H,(IY+11)
    LD (VC_INDEX+2),HL
    PUSH IY
    POP HL
    LD DE,8
    ADD HL,DE
    CALL source32_increment
    LD L,(IY+4)
    LD H,(IY+5)
    LD E,(IY+6)
    LD D,(IY+7)
    CALL vec_read
    RET C
    LD HL,(VC_ITEM)
    LD DE,(VC_ITEM+2)
    LD A,1
    OR A
    RET

; Attach the function's code roots to the newly allocated capture vector.
; Called before CV publication; failure releases every unpublished owner.
code42_cv_roots:
    LD HL,(C32_FUNCTION)
    LD DE,(C32_FUNCTION+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL function32_view
    RET C
    LD DE,56
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL sv32_retain
    RET C
    PUSH DE
    PUSH HL
    LD BC,(C32_VECTOR+2)
    PUSH BC
    LD BC,(C32_VECTOR)
    PUSH BC
    CALL pad32_new
    POP BC
    LD (C32_VECTOR),BC
    POP BC
    LD (C32_VECTOR+2),BC
    JR C,code42_cv_pad_failed
    PUSH DE
    PUSH HL
    CALL sv32_view
    INC HL
    SET 2,(HL)
    LD DE,11
    ADD HL,DE
    EX DE,HL
    LD HL,4
    ADD HL,SP
    LD BC,4
    LDIR
    POP HL
    POP DE
    POP BC
    POP BC
    PUSH DE
    PUSH HL
    LD (VC_ITEM+4),HL
    LD (VC_ITEM+6),DE
    LD HL,0
    LD (VC_ITEM),HL
    LD (VC_ITEM+2),HL
    LD HL,(C32_VECTOR)
    LD DE,(C32_VECTOR+2)
    CALL vec_append
    POP HL
    POP DE
    RET NC
    PUSH AF
    CALL sv32_release
    POP AF
    RET
code42_cv_pad_failed:
    POP HL
    POP DE
    PUSH AF
    CALL sv32_release
    POP AF
    RET

code42_rollback_captures:
    LD HL,(C32_VECTOR)
    LD DE,(C32_VECTOR+2)
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,0
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),HL
    LD HL,(C32_VECTOR)
    LD DE,(C32_VECTOR+2)
    CALL vec_read
    RET C
    LD HL,(VC_ITEM+4)
    LD DE,(VC_ITEM+6)
    JP sv32_release

code42_pad_release:
    INC HL
    BIT 2,(HL)
    DEC HL
    RET Z
    LD DE,12
    ADD HL,DE
    CALL sv32_clear_owner
    RET C
    LD HL,(V32_DROPPING)
    LD DE,(V32_DROPPING+2)
    JP sv32_raw_view

; Build roots once after a function body is complete, before publication.
; IY frame56: function0, work4, index8, length12, roots16, OP20, cache24.
; A managed work vector holds graph traversal; bit15 is cleared on every
; exit, including allocation failure. No recursion proportional to OP depth.
code42_function_roots:
    PUSH IY
    PUSH DE
    PUSH HL
    LD BC,0
    LD A,26
code42_function_frame:
    PUSH BC
    DEC A
    JR NZ,code42_function_frame
    PUSH DE
    PUSH HL
    LD IY,0
    ADD IY,SP
    CALL function32_view
    JR C,code42_function_return
    LD DE,56
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,code42_function_ok
    CALL av32_new
    JR C,code42_function_return
    LD (IY+16),L
    LD (IY+17),H
    LD (IY+18),E
    LD (IY+19),D
    CALL code42_frame_unit
    CALL function32_view
    LD DE,56
    ADD HL,DE
    EX DE,HL
    PUSH IY
    POP HL
    LD BC,16
    ADD HL,BC
    LD BC,4
    LDIR
    LD BC,4
    CALL vec_new
    JR C,code42_function_return
    LD (IY+4),L
    LD (IY+5),H
    LD (IY+6),E
    LD (IY+7),D
    CALL code42_frame_unit
    CALL function32_view
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    CALL code42_push_op
    JP C,code42_function_finish
    CALL code42_frame_unit
    CALL function32_view
    LD DE,32
    ADD HL,DE
    CALL named32_read_id
    CALL code42_keep
    JP C,code42_function_finish
    CALL code42_frame_unit
    CALL function32_view
    LD DE,48
    ADD HL,DE
    CALL named32_read_id
    CALL code42_keep
    JP C,code42_function_finish
code42_function_walk:
    LD L,(IY+4)
    LD H,(IY+5)
    LD E,(IY+6)
    LD D,(IY+7)
    CALL vec_length
    LD (IY+12),L
    LD (IY+13),H
    LD (IY+14),E
    LD (IY+15),D
    CALL code42_frame_next
    JP C,code42_function_finish
    OR A
    JP Z,code42_function_finish
    CALL draft32_view
    JP C,code42_function_finish
    INC HL
    INC HL
    INC HL
    BIT 7,(HL)
    JR NZ,code42_function_walk
    SET 7,(HL)
    DEC HL
    DEC HL
    DEC HL
    PUSH IY
    POP DE
    LD BC,24
    EX DE,HL
    ADD HL,BC
    EX DE,HL
    LD BC,32
    LDIR
    PUSH IY
    POP HL
    LD DE,28
    ADD HL,DE
    CALL named32_read_id
    CALL code42_push_op
    JP C,code42_function_finish
    PUSH IY
    POP HL
    LD DE,32
    ADD HL,DE
    CALL named32_read_id
    CALL code42_push_op
    JP C,code42_function_finish
    PUSH IY
    POP HL
    LD DE,36
    ADD HL,DE
    CALL named32_read_id
    CALL code42_push_op
    JP C,code42_function_finish
    CALL code42_operands
    JP NC,code42_function_walk
code42_function_finish:
    PUSH AF
    LD (IY+8),0
    LD (IY+9),0
    LD (IY+10),0
    LD (IY+11),0
    LD L,(IY+4)
    LD H,(IY+5)
    LD E,(IY+6)
    LD D,(IY+7)
    CALL vec_length
    LD (IY+12),L
    LD (IY+13),H
    LD (IY+14),E
    LD (IY+15),D
code42_unmark:
    CALL code42_frame_next
    OR A
    JR Z,code42_unmarked
    CALL op32_view
    INC HL
    INC HL
    INC HL
    RES 7,(HL)
    JR code42_unmark
code42_unmarked:
    LD L,(IY+4)
    LD H,(IY+5)
    LD E,(IY+6)
    LD D,(IY+7)
    CALL vec_delete
    POP AF
    JR code42_function_return
code42_function_ok:
    XOR A
code42_function_return:
    PUSH AF
    POP BC
    LD HL,56
    ADD HL,SP
    LD SP,HL
    POP HL
    POP DE
    POP IY
    PUSH BC
    POP AF
    RET
code42_push_op:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD (VC_ITEM),HL
    LD (VC_ITEM+2),DE
    LD L,(IY+4)
    LD H,(IY+5)
    LD E,(IY+6)
    LD D,(IY+7)
    JP vec_append
code42_keep:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD (ST32_VALUE),HL
    LD (ST32_VALUE+2),DE
    LD L,(IY+16)
    LD H,(IY+17)
    LD E,(IY+18)
    LD D,(IY+19)
    JP stack32_push
code42_operand:
    PUSH IY
    POP HL
    LD DE,40
    ADD HL,DE
    JP named32_read_id
code42_auxiliary:
    PUSH IY
    POP HL
    LD DE,48
    ADD HL,DE
    JP named32_read_id
code42_operands:
    LD A,(IY+24)
    CP 1
    JR Z,code42_literal
    ; A CV may outlive the defining file's constant pool. Named loop
    ; controls, label declarations and goto borrow the name PV at +16.
    CP 68
    JR Z,code42_literal
    CP 155
    JR Z,code42_literal
    CP 156
    JR Z,code42_literal
    CP 96
    JR Z,code42_eval
    CP 140
    JR Z,code42_eval
    CP 33
    JR Z,code42_nested
    CP 23
    JR Z,code42_alternate
    CP 48
    JR Z,code42_alternate
    CP 35
    JR C,code42_check_aux
    CP 38
    JR C,code42_alternate
    CP 65
    JR NZ,code42_check_aux
    CALL code42_auxiliary
    CALL code42_push_op
    RET C
    BIT 0,(IY+26)
    RET NZ
code42_alternate:
    CALL code42_operand
    JP code42_push_op
code42_literal:
    CALL code42_operand
    JP code42_keep
code42_eval:
    CALL code42_operand
    CALL code42_keep
    RET C
    JR code42_keep_aux
code42_nested:
    CALL code42_operand
    CALL function32_view
    RET C
    LD DE,56
    ADD HL,DE
    CALL named32_read_id
    JP code42_keep
code42_check_aux:
    CP 137
    JR Z,code42_aux_op
    CP 30
    JR Z,code42_keep_aux
    CP 85
    JR Z,code42_keep_aux
    CP 57
    JR Z,code42_keep_aux
    CP 127
    JR Z,code42_keep_aux
    CP 128
    JR Z,code42_keep_aux
    CP 129
    JR Z,code42_keep_aux
    CP 76
    JR Z,code42_keep_aux
    CP 77
    JR Z,code42_keep_aux
    CP 78
    JR Z,code42_keep_aux
    CP 113
    JR Z,code42_keep_aux
    CP 114
    JR Z,code42_keep_aux
    CP 34
    JR Z,code42_keep_aux
    CP 100
    JR Z,code42_keep_aux
    CP 97
    JR Z,code42_keep_aux
    CP 98
    JR Z,code42_keep_aux
    CP 99
    JR Z,code42_keep_aux
    ; Global binding OPs use aux as their compiled GV (lexicals use a slot).
    CP 3
    JR Z,code42_binding_aux
    CP 4
    JR Z,code42_binding_aux
    CP 5
    JR Z,code42_binding_aux
    CP 50
    JR Z,code42_binding_aux
    CP 56
    JR Z,code42_binding_aux
    CP 55
    JR Z,code42_binding_aux
    CP 51
    JR Z,code42_binding_aux
    CP 52
    JR Z,code42_binding_aux
    CP 69
    JR Z,code42_binding_aux
    CP 71
    JR Z,code42_binding_aux
    CP 70
    JR Z,code42_binding_aux
    CP 107
    JR Z,code42_binding_aux
    CP 108
    JR Z,code42_binding_aux
    XOR A
    RET
code42_binding_aux:
    CALL code42_operand
    ; Indirect ALAST and collection forms have no named binding. Their
    ; preceding reference OP owns its package operand instead.
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL binding32_read
    RET C
    LD A,(B32_CACHE+12)
    AND 1
    RET Z
code42_keep_aux:
    CALL code42_auxiliary
    JP code42_keep
code42_aux_op:
    CALL code42_auxiliary
    JP code42_push_op

; Full machine destruction, after END/DESTROY and before releasing arenas.
; No code may execute after this point. Break compiled CV/GV recursion by
; clearing auxiliary PAD code owners, without changing runtime refcount GC.
; All IDs on this stack are borrowed; clearing one can free other records.
code42_shutdown:
    PUSH IY
    PUSH IX
    LD IX,V32_NAMESPACE
    CALL id_namespace_scan_begin
    POP IX
    JR NC,code54_shutdown_begin
    POP IY
    RET
code54_shutdown_begin:
    PUSH DE
    PUSH HL
    LD IY,0
    ADD IY,SP
code42_shutdown_next:
    LD L,(IY+0)
    LD H,(IY+1)
    LD E,(IY+2)
    LD D,(IY+3)
    PUSH IX
    LD IX,V32_NAMESPACE
    CALL id_directory_next
    POP IX
    JR NC,code54_shutdown_found
    CP MM_E_ABSENT
    JR Z,code42_shutdown_ok
    JR code42_shutdown_done
code54_shutdown_found:
    LD (IY+0),L
    LD (IY+1),H
    LD (IY+2),E
    LD (IY+3),D
    CALL sv32_raw_view
    JR NC,code42_shutdown_value
    CP MM_E_ABSENT
    JR NZ,code42_shutdown_done
    JR code42_shutdown_advance
code42_shutdown_value:
    LD A,(HL)
    CP V32_PAD
    JR NZ,code42_shutdown_advance
    INC HL
    BIT 2,(HL)
    JR Z,code42_shutdown_advance
    LD DE,11
    ADD HL,DE
    CALL sv32_clear_owner
    JR C,code42_shutdown_done
code42_shutdown_advance:
    PUSH IY
    POP HL
    CALL source32_increment
    JR C,code42_shutdown_ok
    JR code42_shutdown_next
code42_shutdown_ok:
    XOR A
code42_shutdown_done:
    POP BC
    POP BC
    POP IY
    RET

; Only an internally cached CV at 2->1 drops a conditional unit owner.
sv35_release_live:
    LD A,B
    OR D
    OR E
    RET NZ
    LD A,C
    CP 1
    JP NZ,sv32_status_ok
    LD DE,7
    OR A
    SBC HL,DE
    LD A,(HL)
    CP V32_CV
    JP NZ,sv32_status_ok
    INC HL
    BIT 5,(HL)
    JP NZ,code42_stub_release
    BIT 4,(HL)
    RET Z
    LD DE,11
    ADD HL,DE
    CALL named32_read_id
    JP code42_release
