; A reference in a stash is a deferred GV. Compiler lookup mode 5 may
; inspect it without expanding it; explicit glob/slot access expands the
; actual stored SV in place so previously borrowed references remain valid.
stash42_expand:
    LD A,(GS32_SLOT)
    CP 3
    JR NZ,stash42_expand_record
    LD A,(GS32_MODE)
    CP 5
    JR Z,stash42_raw_code
    CP 7
    JR Z,stash42_check_direct_code
    OR A
    JR NZ,stash42_expand_record
stash42_check_direct_code:
    LD A,(HL)
    CP V32_RV
    JR NZ,stash42_expand_record
    CALL sv32_payload_id
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_CV
    JR NZ,stash42_expand_record
stash42_raw_code:
    LD HL,(GS32_BORROWED_GV)
    LD DE,(GS32_BORROWED_GV+2)
    XOR A
    RET
stash42_expand_record:
    LD HL,(GS32_BORROWED_GV)
    LD DE,(GS32_BORROWED_GV+2)
    LD (ST42_HV),HL
    LD (ST42_HV+2),DE
    CALL sv32_view
    RET C
    LD BC,0
    LD (ST42_KEY),BC
    LD (ST42_KEY+2),BC
    LD A,(HL)
    CP V32_RV
    JR NZ,stash42_create_glob
    CALL sv32_payload_id
    LD (ST42_VALUE),HL
    LD (ST42_VALUE+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_CV
    JR Z,stash42_existing_code
    CP V32_AV
    JP Z,av32_type_error
    CP V32_HV
    JP Z,av32_type_error
    LD HL,(ST42_VALUE)
    LD DE,(ST42_VALUE+2)
    CALL sv32_retain
    RET C
stash42_new_constant:
    CALL sv32_new
    JR C,stash42_constant_rollback
    LD (ST42_KEY),HL
    LD (ST42_KEY+2),DE
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_CV
    INC HL
    SET 2,(HL)
    LD DE,7
    ADD HL,DE
    EX DE,HL
    LD HL,ST42_VALUE
    LD BC,4
    LDIR
    LD HL,(ST42_KEY)
    LD DE,(ST42_KEY+2)
    CALL sv32_make_rv
    JR C,stash42_expand_failed
    PUSH DE
    PUSH HL
    LD HL,ST42_KEY
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (ST42_KEY),HL
    LD (ST42_KEY+2),DE
    JR stash42_create_glob
stash42_existing_code:
    LD HL,(ST42_HV)
    LD DE,(ST42_HV+2)
    CALL sv32_clone
    RET C
    LD (ST42_KEY),HL
    LD (ST42_KEY+2),DE
stash42_create_glob:
    CALL global42_create_record
    JR C,stash42_expand_failed
    ; Copying the newly allocated GV takes its children, but retains the
    ; original stash scalar's identity. This source is not user assignment.
    LD HL,GS32_GV
    LD DE,V32_SOURCE_ID
    LD BC,4
    LDIR
    LD HL,(ST42_HV)
    LD DE,(ST42_HV+2)
    CALL sv32_assign
    JR C,stash42_expand_failed
    LD HL,(ST42_HV)
    LD DE,(ST42_HV+2)
    CALL sv32_view
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    PUSH DE
    PUSH HL
    LD HL,ST42_KEY
    LD DE,A32_VALUE
    LD BC,4
    LDIR
    LD HL,3
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    POP HL
    POP DE
    CALL av32_set
    JR C,stash42_expand_failed
    LD HL,ST42_KEY
    CALL sv32_clear_owner
    RET C
    LD HL,(ST42_HV)
    LD DE,(ST42_HV+2)
    LD (GS32_BORROWED_GV),HL
    LD (GS32_BORROWED_GV+2),DE
    CALL sv32_view
    RET C
    JP global42_gv_ready
stash42_constant_rollback:
    PUSH AF
    LD HL,(ST42_VALUE)
    LD DE,(ST42_VALUE+2)
    CALL sv32_release
    POP AF
    RET
stash42_expand_failed:
    PUSH AF
    LD HL,ST42_KEY
    CALL sv32_clear_owner
    POP AF
    RET

; CV flag bit 2 owns a constant SV at +8; it needs no unit or captures.
stash42_release_constant:
    LD DE,8
    ADD HL,DE
    JP sv32_clear_owner
stash42_cv_metadata:
    CALL sv32_payload_id
    LD (ST42_VALUE),HL
    LD (ST42_VALUE+2),DE
    JR stash42_fill_metadata
stash42_constant_metadata:
    CP V32_AV
    JP Z,module32_no_visible
    CP V32_HV
    JP Z,module32_no_visible
stash42_fill_metadata:
    LD HL,FN32_CACHE
    LD DE,FN32_CACHE+1
    LD BC,63
    LD (HL),0
    LDIR
    LD A,2
    LD (FN32_CACHE+25),A
    LD HL,(ST42_VALUE)
    LD DE,(ST42_VALUE+2)
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_RV
    JR NZ,stash42_metadata_flags
    INC HL
    BIT 7,(HL)
    JR NZ,stash42_metadata_flags
    LD A,3
    LD (FN32_CACHE+25),A
stash42_metadata_flags:
    LD A,14
    LD (FN32_CACHE+24),A
    LD HL,ST42_VALUE
    LD DE,FN32_CACHE+32
    LD BC,4
    LDIR
    LD HL,(CC32_FN_ID)
    LD DE,(CC32_FN_ID+2)
    XOR A
    RET

; Constant invocation still uses the ordinary argument/mark/context path.
stash42_call_constant:
    CALL mro34_init
    CALL call32_context
    RET C
    LD (UN34_WANT),A
    XOR A
    LD (UN34_GOTO),A
    LD (UN35_RETURN),A
    LD (UN34_NATIVE),A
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
    LD A,(X32_OP)
    CP 129
    JR NZ,stash42_constant_arguments_ready
    CALL universal34_tail
    RET C
stash42_constant_arguments_ready:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    CALL sv32_retain
    RET C
    JP universal34_result

; Assigning an RV to an existing GV updates the corresponding GP slot.
; A fresh stash scalar is still handled by ordinary scalar assignment.
stash42_assign_glob:
    LD HL,V32_DEST_ID
    LD DE,X32_TARGET
    LD BC,4
    LDIR
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL inheritance34_glob_mutating
    CALL sv32_view
    RET C
    JP glob32_install
