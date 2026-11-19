; Perl call state is held in a context-owned vector of 64-byte frames.
; No Z80 CALL remains pending for the duration of a language invocation.
; A frame owns the suspended pad, CV, argument AV and last result. Current
; owners live in the context page. Unit/function/OP references are borrowed.
; Frame: return OP0, unit4, pad8, CV12, args16, floor20, scopes24, marks28,
; want32:u8, unspecified33:u8, single-result34:u8, last36, function40,
; callee function44 (borrowed through the live callee CV),
; first-activation pad48 (owned), callsite52, local save count56, frame kind60 (0 sub, 1 block eval), callee want61, hasargs62, reserved63.
X32_CALLS EQU 0xC190
X32_CODE EQU 0xC194
X32_ARGS EQU 0xC198
X32_FUNCTION EQU 0xC19C
X32_LAST EQU 0xC1A0
X32_UNSPECIFIED EQU 0xC1A4
X32_LAST_SINGLE EQU 0xC1A5
X32_CALL_SINGLE EQU 0xC224
X32_CALL_CACHE EQU 0xC1B0
X32_CALL_BEGIN EQU 0xC1F0
X32_CALL_ENTRY EQU 0xC1F4
X32_CALL_UNIT EQU 0xC1F8
X32_CALL_FUNCTION EQU 0xC1FC
X32_CALL_WANT EQU 0xC200
X32_CALL_INDEX EQU 0xC204
X32_CALL_CAPTURES EQU 0xC208
X32_CALL_CAPTURE_INDEX EQU 0xC20C
X32_CALL_CAPTURE_COUNT EQU 0xC210
X32_CALL_MARK_COUNT EQU 0xC214
X32_CALL_SCOPE_COUNT EQU 0xC218
X32_CALL_DEPTH EQU 0xC21C
MM_E_RETURN EQU 20
MM_E_CODE_UNDEF EQU 21
MM_E_CODE_SYMBOLIC EQU 22
MM_E_UNSPECIFIED EQU 23

run32_callref:
    CALL run32_mark_top
    RET C
    LD HL,(X32_LIST_BEGIN)
    LD BC,(X32_FLOOR)
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    LD HL,(X32_LIST_BEGIN+2)
    LD DE,(X32_FLOOR+2)
    SBC HL,DE
    JP C,stack32_underflow
    LD A,H
    OR L
    OR B
    OR C
    JP Z,stack32_underflow
    LD HL,(X32_LIST_BEGIN)
    LD DE,(X32_LIST_BEGIN+2)
    LD A,H
    OR L
    DEC HL
    JR NZ,run32_call_position
    DEC DE
run32_call_position:
    LD (X32_CALL_BEGIN),HL
    LD (X32_CALL_BEGIN+2),DE
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
run32_call_value:
    XOR A
    CALL alias32_resolve
    RET C
    LD (X32_TARGET),HL
    LD (X32_TARGET+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    OR A
    JR Z,run32_call_undef
    CP V32_GV
    JP Z,run32_call_glob
    CP V32_RV
    JR NZ,run32_call_symbolic
    CALL sv32_payload_id
    CALL cv32_follow
    JP C,run32_call_bad_reference
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    ; Publish an owner in LEFT only after retain succeeds.
    CALL sv32_retain
    JR NC,run32_call_retained
    PUSH AF
    LD HL,0
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),HL
    POP AF
    RET
run32_call_undef:
    LD A,MM_E_CODE_UNDEF
    SCF
    RET
run32_call_symbolic:
    XOR A
    CALL hints40_check_refs
    RET C
    LD HL,X32_OP+24
    LD DE,NS32_PREFIX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    LD BC,0
    LD HL,X32_CALL_BEGIN
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    LD B,0
    XOR A
    CALL symbolref32_lookup
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,autoload35_function
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD A,(HL)
    POP HL
    POP DE
    CP V32_RV
    JP NZ,av32_type_error
    JP run32_call_value
run32_call_retained:
    CALL sv32_view
    RET C
    INC HL
    BIT 2,(HL)
    DEC HL
    JP NZ,stash42_call_constant
    INC HL
    BIT 6,(HL)
    DEC HL
    JP NZ,universal34_call
    LD A,(HL)
    CP V32_CV
    JP NZ,av32_type_error
    LD DE,8
    ADD HL,DE
    LD DE,X32_CALL_CAPTURES
    LD BC,4
    LDIR
    LD DE,X32_CALL_UNIT
    LD BC,4
    LDIR
    LD DE,X32_CALL_ENTRY
    LD BC,4
    LDIR
    LD DE,X32_CALL_FUNCTION
    LD BC,4
    LDIR
    LD HL,X32_CALL_UNIT
    LD DE,U32_OWNER
    LD BC,4
    LDIR
    LD HL,(X32_CALL_ENTRY)
    LD DE,(X32_CALL_ENTRY+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,run32_call_stub_undefined
    CALL unit32_check_op
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_PACK_BEGIN
    LD BC,8
    LDIR
    LD HL,X32_MARK_INDEX
    LD DE,X32_CALL_MARK_COUNT
    LD BC,4
    LDIR
    CALL call32_pack_arguments
    RET C
    CALL pad32_new
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    CALL call32_prepare_pad
    RET C
    CALL call32_install_captures
    RET C
    CALL named32_enter_seeds
    RET C
    LD A,(X32_OP)
    CP 129
    JP Z,forward32_replace
    CALL call32_context
    RET C
    LD (X32_CALL_WANT),A
    LD HL,(X32_SCOPES)
    LD DE,(X32_SCOPES+2)
    CALL vec_length
    RET C
    LD (X32_CALL_SCOPE_COUNT),HL
    LD (X32_CALL_SCOPE_COUNT+2),DE
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,run32_call_vector
    LD BC,64
    CALL vec_new
    RET C
    LD (X32_CALLS),HL
    LD (X32_CALLS+2),DE
run32_call_vector:
    ; Arguments, CV and pad already have temporary owners. Consume the input
    ; range before publishing a frame so failure cannot duplicate ownership.
    LD HL,X32_CALL_BEGIN
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
    LD HL,X32_CALL_MARK_COUNT
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(X32_MARKS)
    LD DE,(X32_MARKS+2)
    CALL vec_resize
    RET C
    CALL call32_save
    RET C
call32_activate:
    ; Frame publication transfers the old roots. The checked CV is live;
    ; taking its seed-pad owner and switching roots need no allocation.
    CALL named32_take_seeds
    RET C
    LD HL,X32_CALL_UNIT
    LD DE,X32_UNIT_ID
    LD BC,4
    LDIR
    LD HL,X32_CALL_ENTRY
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    LD HL,X32_CALL_FUNCTION
    LD DE,X32_FUNCTION
    LD BC,4
    LDIR
    LD HL,X32_CALL_BEGIN
    LD DE,X32_FLOOR
    LD BC,4
    LDIR
    LD HL,X32_LEFT
    LD DE,X32_CODE
    LD BC,4
    LDIR
    LD HL,X32_RIGHT
    LD DE,X32_ARGS
    LD BC,4
    LDIR
    LD HL,X32_EXTRA
    LD DE,X32_PAD_ID
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),HL
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),HL
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),HL
    LD (X32_LAST),HL
    LD (X32_LAST+2),HL
    LD A,(X32_CALL_WANT)
    LD (X32_WANT),A
    XOR A
    LD (X32_UNSPECIFIED),A
    LD (X32_LAST_SINGLE),A
    RET
; An empty argument range has no element owners to retain. Materialize @_ on
; its first write or reference, using the same path as an absent top-level @_.
; Full u32 endpoints matter: equal low words do not imply an empty range.
call32_pack_arguments:
    LD A,(X32_OP)
    CP 129
    JP Z,forward32_share_arguments
    LD A,(X32_OP)
    CP 128
    JR NZ,call32_pack_explicit
    LD A,(X32_OP+16)
    OR A
    JP Z,forward32_share_arguments
call32_pack_explicit:
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    RET C
    LD HL,(X32_PACK_BEGIN)
    LD BC,(X32_PACK_END)
    OR A
    SBC HL,BC
    JR NZ,call32_pack_nonempty
    LD HL,(X32_PACK_BEGIN+2)
    LD BC,(X32_PACK_END+2)
    OR A
    SBC HL,BC
    RET Z
call32_pack_nonempty:
    LD A,2
    LD (X32_PACK_CLONE),A
    CALL run32_pack
    RET C
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    JP args42_mark
; Call OP flags: scalar0, void1, inherit2, list3, list-or-void4.
call32_context:
    LD A,(X32_OP)
    CP 137
    JR Z,call32_context_scalar
    LD A,(X32_OP+2)
    OR A
    JR Z,call32_context_scalar
    CP 1
    JR Z,call32_context_void
    CP 2
    JR Z,call32_context_inherit
    CP 3
    JR Z,call32_context_list
    CP 4
    JP NZ,run32_binding_bad
    CALL list32_expression_context
    RET C
    CP 2
    RET Z
call32_context_void:
    XOR A
    RET
call32_context_scalar:
    LD A,1
    OR A
    RET
call32_context_list:
    LD A,2
    OR A
    RET
call32_context_inherit:
    JP list32_expression_context
call32_install_captures:
    LD HL,(X32_CALL_CAPTURES)
    LD DE,(X32_CALL_CAPTURES+2)
    CALL vec_length
    RET C
    LD (X32_CALL_CAPTURE_COUNT),HL
    LD (X32_CALL_CAPTURE_COUNT+2),DE
    LD HL,0
    LD (X32_CALL_CAPTURE_INDEX),HL
    LD (X32_CALL_CAPTURE_INDEX+2),HL
call32_capture_loop:
    LD HL,(X32_CALL_CAPTURE_INDEX)
    LD BC,(X32_CALL_CAPTURE_COUNT)
    OR A
    SBC HL,BC
    LD HL,(X32_CALL_CAPTURE_INDEX+2)
    LD BC,(X32_CALL_CAPTURE_COUNT+2)
    SBC HL,BC
    JR NC,call32_capture_done
    LD HL,X32_CALL_CAPTURE_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_CALL_CAPTURES)
    LD DE,(X32_CALL_CAPTURES+2)
    CALL vec_read
    RET C
    LD HL,(VC_ITEM)
    LD DE,(VC_ITEM+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,call32_capture_advance
    LD HL,VC_ITEM
    LD DE,C32_BINDING
    LD BC,8
    LDIR
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    CALL pad32_set
    RET C
call32_capture_advance:
    LD HL,X32_CALL_CAPTURE_INDEX
    CALL call32_increment
    JR call32_capture_loop
call32_capture_done:
    XOR A
    RET
call32_increment:
    INC (HL)
    RET NZ
    INC HL
    INC (HL)
    RET NZ
    INC HL
    INC (HL)
    RET NZ
    INC HL
    INC (HL)
    RET

call32_save:
    CALL local32_length
    RET C
    LD (LC32_CALL_COUNT),HL
    LD (LC32_CALL_COUNT+2),DE
    LD HL,VC_ITEM
    LD DE,VC_ITEM+1
    LD BC,63
    LD (HL),0
    LDIR
    LD HL,X32_NEXT
    LD DE,VC_ITEM+0
    LD BC,4
    LDIR
    LD HL,X32_UNIT_ID
    LD DE,VC_ITEM+4
    LD BC,4
    LDIR
    LD HL,X32_PAD_ID
    LD DE,VC_ITEM+8
    LD BC,4
    LDIR
    LD HL,X32_CODE
    LD DE,VC_ITEM+12
    LD BC,4
    LDIR
    LD HL,X32_ARGS
    LD DE,VC_ITEM+16
    LD BC,4
    LDIR
    LD HL,X32_FLOOR
    LD DE,VC_ITEM+20
    LD BC,4
    LDIR
    LD HL,X32_CALL_SCOPE_COUNT
    LD DE,VC_ITEM+24
    LD BC,4
    LDIR
    LD HL,X32_CALL_MARK_COUNT
    LD DE,VC_ITEM+28
    LD BC,4
    LDIR
    LD HL,X32_LAST
    LD DE,VC_ITEM+36
    LD BC,4
    LDIR
    LD HL,X32_FUNCTION
    LD DE,VC_ITEM+40
    LD BC,4
    LDIR
    LD HL,X32_PENDING_PAD
    LD DE,VC_ITEM+48
    LD BC,4
    LDIR
    LD HL,X32_CURRENT
    LD DE,VC_ITEM+52
    LD BC,4
    LDIR
    LD A,(X32_WANT)
    LD (VC_ITEM+32),A
    LD A,(X32_UNSPECIFIED)
    LD (VC_ITEM+33),A
    LD A,(X32_LAST_SINGLE)
    LD (VC_ITEM+34),A
    LD HL,LC32_CALL_COUNT
    LD DE,VC_ITEM+56
    LD BC,4
    LDIR
    LD HL,X32_CALL_FUNCTION
    LD DE,VC_ITEM+44
    LD BC,4
    LDIR
    LD A,(X32_CALL_WANT)
    LD (VC_ITEM+61),A
    LD A,(X32_OP)
    CP 128
    LD A,1
    JR NZ,call32_hasargs_ready
    LD A,(X32_OP+16)
call32_hasargs_ready:
    LD (VC_ITEM+62),A
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    JP vec_append

; Pop one frame and transfer suspended owners into the active context.
; Current expression temporaries belong to runops and are not touched here.
call32_restore:
    CALL loop32_return_loops
    RET C
    ; A list block raises the value floor. After removing those frames,
    ; discard any earlier expression values in the exiting Perl call too.
    LD HL,X32_FLOOR
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
    CALL call32_top
    RET C
    LD HL,VC_ITEM
    LD DE,X32_CALL_CACHE
    LD BC,64
    LDIR
    CALL substitute37_restore
    RET C
    CALL hook32_restore
    RET C
    CALL exception32_restore
    RET C
    LD HL,(X32_CALL_CACHE+56)
    LD DE,(X32_CALL_CACHE+58)
    CALL local32_restore
    RET C
    LD HL,X32_CALL_INDEX
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    CALL vec_resize
    RET C
    LD HL,X32_PENDING_PAD
    CALL sv32_clear_owner
    RET C
    LD HL,X32_PAD_ID
    CALL sv32_clear_owner
    RET C
    LD HL,X32_ARGS
    CALL sv32_clear_owner
    RET C
    LD HL,X32_LAST
    CALL sv32_clear_owner
    RET C
    LD HL,X32_CODE
    CALL sv32_clear_owner
    RET C
    LD HL,X32_CALL_CACHE+0
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    LD HL,X32_CALL_CACHE+4
    LD DE,X32_UNIT_ID
    LD BC,4
    LDIR
    LD HL,X32_CALL_CACHE+8
    LD DE,X32_PAD_ID
    LD BC,4
    LDIR
    LD HL,X32_CALL_CACHE+12
    LD DE,X32_CODE
    LD BC,4
    LDIR
    LD HL,X32_CALL_CACHE+16
    LD DE,X32_ARGS
    LD BC,4
    LDIR
    LD HL,X32_CALL_CACHE+20
    LD DE,X32_FLOOR
    LD BC,4
    LDIR
    LD HL,X32_CALL_CACHE+36
    LD DE,X32_LAST
    LD BC,4
    LDIR
    LD HL,X32_CALL_CACHE+40
    LD DE,X32_FUNCTION
    LD BC,4
    LDIR
    LD HL,X32_CALL_CACHE+48
    LD DE,X32_PENDING_PAD
    LD BC,4
    LDIR
    LD A,(X32_CALL_CACHE+32)
    LD (X32_WANT),A
    LD A,(X32_CALL_CACHE+33)
    LD (X32_UNSPECIFIED),A
    LD A,(X32_CALL_CACHE+34)
    LD (X32_LAST_SINGLE),A
    LD HL,X32_CALL_CACHE+24
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(X32_SCOPES)
    LD DE,(X32_SCOPES+2)
    CALL vec_resize
    RET C
    LD HL,X32_CALL_CACHE+28
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(X32_MARKS)
    LD DE,(X32_MARKS+2)
    CALL vec_resize
    RET C
    XOR A
    RET
call32_top:
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,call32_outside
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,call32_outside
    LD A,H
    OR L
    DEC HL
    JR NZ,call32_top_index
    DEC DE
call32_top_index:
    LD (X32_CALL_INDEX),HL
    LD (X32_CALL_INDEX+2),DE
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    JP vec_read
call32_outside:
    LD A,MM_E_RETURN
    SCF
    RET

run32_returnop:
    CALL list32_find_sort
    RET C
    OR A
    JP NZ,sort32_return
    CALL module32_return_boundary
    RET C
    OR A
    RET NZ
    CALL call32_top
    RET C
    CALL run32_mark_pop
    RET C
    CALL call32_collect
    RET C
    JP do32_return
; Copy the marked range into the current last result, then discard its stack
; owners. The return snapshot survives pad/argument teardown.
call32_collect:
    XOR A
    LD (X32_LAST_SINGLE),A
    LD HL,X32_LAST
    CALL sv32_clear_owner
    RET C
    LD A,(X32_WANT)
    OR A
    JR Z,call32_collect_truncate
    CP 2
    JR Z,call32_collect_list
    LD HL,(X32_LIST_END)
    LD BC,(X32_LIST_BEGIN)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    JR NZ,call32_collect_scalar
    LD HL,(X32_LIST_END+2)
    LD BC,(X32_LIST_BEGIN+2)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    JR Z,call32_collect_truncate
call32_collect_scalar:
    LD HL,(X32_LIST_END)
    LD DE,(X32_LIST_END+2)
    LD A,H
    OR L
    DEC HL
    JR NZ,call32_collect_position
    DEC DE
call32_collect_position:
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    LD A,(X32_OP)
    CP 104
    JR Z,call32_collect_raw
    XOR A
    CALL alias32_resolve
    RET C
call32_collect_raw:
    CALL call32_copy
    RET C
    LD (X32_LAST),HL
    LD (X32_LAST+2),DE
    JR call32_collect_truncate
call32_collect_list:
    LD HL,(X32_LIST_END)
    LD BC,(X32_LIST_BEGIN)
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    LD HL,(X32_LIST_END+2)
    LD DE,(X32_LIST_BEGIN+2)
    SBC HL,DE
    JR NZ,call32_collect_many
    LD A,B
    OR A
    JR NZ,call32_collect_many
    LD A,C
    CP 1
    JR NZ,call32_collect_many
    LD (X32_LAST_SINGLE),A
    JP call32_collect_scalar
call32_collect_many:
    LD HL,X32_LIST_BEGIN
    LD DE,X32_PACK_BEGIN
    LD BC,8
    LDIR
    LD A,(X32_OP)
    CP 104
    LD A,3
    JR NZ,call32_collect_clone_ready
    LD A,2
call32_collect_clone_ready:
    LD (X32_PACK_CLONE),A
    CALL run32_pack
    RET C
    LD HL,X32_RIGHT
    LD DE,X32_LAST
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),HL
call32_collect_truncate:
    LD HL,X32_LIST_BEGIN
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
    XOR A
    LD (X32_UNSPECIFIED),A
    RET
run32_leavesub:
    CALL call32_top
    RET C
    LD A,(X32_UNSPECIFIED)
    OR A
    JR Z,call32_return_ready
    LD A,(X32_WANT)
    OR A
    JR Z,call32_return_ready
    LD A,MM_E_UNSPECIFIED
    SCF
    RET
call32_return_ready:
    LD A,(X32_LAST_SINGLE)
    LD (X32_CALL_SINGLE),A
    LD A,(X32_WANT)
    LD (X32_CALL_WANT),A
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
    LD HL,X32_LAST
    LD DE,X32_RESULT
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_LAST),HL
    LD (X32_LAST+2),HL
    ; Perl supplies a writable temporary for an empty scalar return. Build
    ; it before tearing down the callee, like every other return snapshot.
    LD A,(X32_OP)
    CP 106
    JR Z,call32_return_snapshot_ready
    LD A,(X32_CALL_WANT)
    CP 1
    JR NZ,call32_return_snapshot_ready
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,call32_return_snapshot_ready
    CALL sv32_new
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
call32_return_snapshot_ready:
    LD HL,X32_FLOOR
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
    LD A,1
    LD (HK32_RETURNING),A
    CALL call32_restore
    PUSH AF
    XOR A
    LD (HK32_RETURNING),A
    POP AF
    RET C
    CALL hook32_resume
    RET C
    OR A
    RET NZ
    CALL exception32_success
    RET C
    CALL does35_resume
    RET C
    LD A,(X32_CALL_WANT)
    CP 2
    JR NZ,call32_return_single
    LD A,(X32_CALL_SINGLE)
    OR A
    JR Z,call32_return_list
call32_return_single:
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    JP run32_push_owned
call32_return_list:
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD (X32_CONTAINER),HL
    LD (X32_CONTAINER+2),DE
    CALL av32_length
    RET C
    LD (X32_ARRAY_LENGTH),HL
    LD (X32_ARRAY_LENGTH+2),DE
    LD HL,X32_VALUES
    LD DE,X32_ENUM_STACK
    LD BC,4
    LDIR
    ; Returned AV elements are ordinary snapshots, so hole aliases are not
    ; requested by flags from the LEAVESUB or RETURN OP.
    LD HL,X32_OP+2
    RES 1,(HL)
    JP run32_array_enumerate
run32_wantarray:
    CALL list32_want_context
    RET C
    OR A
    JR Z,call32_want_void
    CP 2
    LD A,0
    JP NZ,run32_boolean
    INC A
    JP run32_boolean
call32_want_void:
    CALL sv32_new
    RET C
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    INC HL
    SET 7,(HL)
    POP HL
    POP DE
    JP run32_push_owned

; Context deletion unwinds suspended owners even after a terminal error.
; It leaves the original top-level roots for exec32_delete to destroy.
call32_destroy:
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,call32_destroy_done
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,call32_destroy_done
    CALL call32_restore
    RET C
    JP call32_destroy
call32_destroy_done:
    CALL hook32_destroy
    RET C
    CALL local32_destroy
    RET C
    CALL loop32_destroy
    RET C
    CALL named32_cleanup
    RET C
    LD HL,X32_PENDING_PAD
    CALL sv32_clear_owner
    RET C
    LD HL,X32_LAST
    CALL sv32_clear_owner
    RET C
    LD HL,X32_ARGS
    CALL sv32_clear_owner
    RET C
    LD HL,X32_CODE
    CALL sv32_clear_owner
    RET C
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD BC,0
    LD (X32_CALLS),BC
    LD (X32_CALLS+2),BC
    JP vec_delete

; A statement snapshots its value for an implicit return. Scalar/list/void
; belongs to the current Perl call, independently of helper CALL nesting.
X32_RECORD_TEMP EQU 0xC220
call32_record:
    LD A,(X32_WANT)
    OR A
    RET Z
    LD A,(X32_OP)
    CP 104
    JR Z,call32_record_raw
    XOR A
    CALL alias32_resolve
    RET C
call32_record_raw:
    CALL call32_copy
    RET C
    LD (X32_RECORD_TEMP),HL
    LD (X32_RECORD_TEMP+2),DE
    LD HL,X32_LAST
    CALL sv32_clear_owner
    RET C
    LD HL,X32_RECORD_TEMP
    LD DE,X32_LAST
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_RECORD_TEMP),HL
    LD (X32_RECORD_TEMP+2),HL
    ; The current result is one value in every non-void context. Keep its
    ; owner directly; list return does not need a temporary AV/vector pair.
    LD A,1
    LD (X32_LAST_SINGLE),A
call32_record_done:
    XOR A
    LD (X32_UNSPECIFIED),A
    RET
; Constant CVs retain their compiled literal. Ordinary return values are
; detached mutable snapshots. The function record itself is unit-owned.
call32_copy:
    LD A,(X32_OP)
    CP 104
    JP Z,sv32_retain
    PUSH DE
    PUSH HL
    LD HL,(X32_FUNCTION)
    LD DE,(X32_FUNCTION+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,call32_copy_regular
    CALL function32_view
    JR C,call32_copy_failed
    LD DE,24
    ADD HL,DE
    BIT 2,(HL)
    JR Z,call32_copy_regular
    POP HL
    POP DE
    JP sv32_retain
call32_copy_regular:
    POP HL
    POP DE
    JP sv32_clone
call32_copy_failed:
    POP HL
    POP DE
    RET
call32_empty:
    XOR A
    LD (X32_LAST_SINGLE),A
    LD (X32_UNSPECIFIED),A
    LD HL,X32_LAST
    JP sv32_clear_owner
run32_call_discard:
    LD A,(X32_OP+2)
    AND 16
    JR Z,call32_discard_one
    CALL run32_mark_pop
    RET C
    JP call32_collect
call32_discard_one:
    CALL run32_pop_left
    RET C
    JP call32_record
run32_cond:
    CALL run32_pop_left
    RET C
    CALL call32_record
    RET C
    LD A,(X32_OP+2)
    AND 16
    JR Z,call32_cond_captured
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL list32_capture_one
    RET C
call32_cond_captured:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL io47_condition_value
    RET C
    LD B,A
    LD A,(X32_OP+2)
    AND 8
    LD A,B
    JR Z,call32_cond_truth
    XOR 1
call32_cond_truth:
    OR A
    JR NZ,call32_cond_end
    LD A,(X32_OP+2)
    AND 4
    JR Z,call32_cond_false
    CALL call32_empty
    RET C
    LD A,1
    LD (X32_UNSPECIFIED),A
call32_cond_false:
    CALL run32_jump_operand
    RET C
call32_cond_end:
    JP run32_statement

; @_ belongs to the current invocation. Top-level writes materialize its AV
; lazily; empty calls use the same representation. Read-only access does not
; allocate; writes and references materialize an ordinary invocation-owned AV.
call32_arguments:
    LD HL,(X32_ARGS)
    LD DE,(X32_ARGS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,call32_arguments_ready
    LD A,(X32_BIND_MODE)
    OR A
    RET Z
    CALL av32_new
    RET C
    LD (X32_ARGS),HL
    LD (X32_ARGS+2),DE
call32_arguments_ready:
    JP args42_mark
call32_calls_done:
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP run32_binding_bad

; ANONCODE reuses a non-capturing CV; capturing closures retain this
; activation's scalar owners in a new CV.
X32_CREATE_VECTOR EQU 0xC228
X32_CREATE_INDEX EQU 0xC22C
X32_CREATE_COUNT EQU 0xC230
run32_anoncode:
    LD HL,(X32_OP+16)
    LD DE,(X32_OP+18)
    CALL function32_read
    RET C
    LD HL,X32_UNIT_ID
    LD DE,FN32_UNIT
    LD BC,4
    LDIR
    CALL function32_check_owner
    RET C
    LD A,(FN32_CACHE+24)
    AND 1
    JP Z,run32_binding_bad
    LD HL,FN32_CACHE+20
    LD DE,X32_CREATE_VECTOR
    LD BC,4
    LDIR
    LD HL,(X32_CREATE_VECTOR)
    LD DE,(X32_CREATE_VECTOR+2)
    CALL vec_length
    RET C
    LD (X32_CREATE_COUNT),HL
    LD (X32_CREATE_COUNT+2),DE
    CALL cv35_prototype
    RET C
    LD HL,(X32_CREATE_COUNT)
    LD DE,(X32_CREATE_COUNT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,call35_create_fresh
    LD HL,(C35_PROTO)
    LD DE,(C35_PROTO+2)
    CALL sv32_retain
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    JP call32_create_done
call35_create_fresh:
    CALL cv35_clone
    RET C
call35_create_captures:
    LD HL,0
    LD (X32_CREATE_INDEX),HL
    LD (X32_CREATE_INDEX+2),HL
call32_create_loop:
    LD HL,(X32_CREATE_INDEX)
    LD BC,(X32_CREATE_COUNT)
    OR A
    SBC HL,BC
    LD HL,(X32_CREATE_INDEX+2)
    LD BC,(X32_CREATE_COUNT+2)
    SBC HL,BC
    JR NC,call32_create_done
    LD HL,X32_CREATE_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_CREATE_VECTOR)
    LD DE,(X32_CREATE_VECTOR+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    LD HL,(X32_PAD_ID)
    LD DE,(X32_PAD_ID+2)
    LD A,(X32_OP+3)
    AND 16
    JR Z,call32_create_ordinary
    CALL phase32_capture
    JR call32_create_captured
call32_create_ordinary:
    CALL pad32_ensure
call32_create_captured:
    RET C
    LD (C32_VALUE),HL
    LD (C32_VALUE+2),DE
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL cv32_capture_add
    RET C
    LD HL,X32_CREATE_INDEX
    CALL call32_increment
    JR call32_create_loop
call32_create_done:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL sv32_make_rv
    RET C
    JP run32_push_owned

call32_prepare_pad:
    LD HL,(X32_CALL_FUNCTION)
    LD DE,(X32_CALL_FUNCTION+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL function32_view
    RET C
    LD DE,44
    ADD HL,DE
    LD DE,PD32_LAYOUT
    LD BC,4
    LDIR
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    JP pad32_prepare

MM_E_NOT_CODE_REFERENCE EQU 45
run32_call_glob:
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    PUSH DE
    PUSH HL
    LD HL,3
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    POP HL
    POP DE
    CALL av32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,run32_call_glob_ready
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    JP autoload35_stub
run32_call_glob_ready:
    JP run32_call_value
run32_call_bad_reference:
    CP V32_E_TYPE
    SCF
    RET NZ
    LD A,MM_E_NOT_CODE_REFERENCE
    SCF
    RET

run32_call_stub_undefined:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL sv32_view
    RET C
    INC HL
    BIT 5,(HL)
    JR NZ,run59_call_gv_stub
    LD HL,(X32_CALL_UNIT)
    LD DE,(X32_CALL_UNIT+2)
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,prototype59_call_stub
run59_call_gv_stub:
    LD HL,(X32_CALL_FUNCTION)
    LD DE,(X32_CALL_FUNCTION+2)
    JP autoload35_stub
