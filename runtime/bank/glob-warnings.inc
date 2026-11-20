; STORE warnings inspect its existing value-stack operands. A user warning
; hook suspends before installation; the operands remain owned by that stack.
; A nonfatal redefinition hook owns the two original CVs until its
; subsequent prototype check, even if the hook replaces a CODE slot.
GW32_OP EQU 0xCFA0
GW32_STAGE EQU 0xCFA4
GW32_OLD_FLAGS EQU 0xCFA5
GW32_NEW_FLAGS EQU 0xCFA6
GW32_TARGET EQU 0xCFA8
GW32_SOURCE EQU 0xCFAC
GW32_OLD_CV EQU 0xCFB0
GW32_NEW_CV EQU 0xCFB4
GW32_OLD_CONSTANT EQU 0xCFB8
GW32_NEW_CONSTANT EQU 0xCFBC
GW32_INDEX EQU 0xCFC0
GW32_LOCAL EQU 0xCFC4

globwarn32_before_store:
    LD A,(X32_OP+2)
    AND 2
    JP Z,alast42_before_store
    LD HL,(GW32_OP)
    LD BC,(X32_CURRENT)
    OR A
    SBC HL,BC
    JR NZ,globwarn32_reset
    LD HL,(GW32_OP+2)
    LD BC,(X32_CURRENT+2)
    SBC HL,BC
    JR Z,globwarn32_operands
globwarn32_reset:
    XOR A
    LD (GW32_STAGE),A
    LD (GW32_LOCAL),A
    LD HL,X32_CURRENT
    LD DE,GW32_OP
    LD BC,4
    LDIR
globwarn32_operands:
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_length
    RET C
    CALL globwarn32_previous
    CALL globwarn32_get
    RET C
    LD (GW32_TARGET),HL
    LD (GW32_TARGET+2),DE
    LD HL,(GW32_INDEX)
    LD DE,(GW32_INDEX+2)
    CALL globwarn32_previous
    CALL globwarn32_get
    RET C
    LD (GW32_SOURCE),HL
    LD (GW32_SOURCE+2),DE
    LD A,(X32_OP+2)
    AND 1
    JR Z,globwarn32_target
    LD HL,(GW32_SOURCE)
    LD DE,(GW32_TARGET)
    LD (GW32_SOURCE),DE
    LD (GW32_TARGET),HL
    LD HL,(GW32_SOURCE+2)
    LD DE,(GW32_TARGET+2)
    LD (GW32_SOURCE+2),DE
    LD (GW32_TARGET+2),HL
globwarn32_target:
    LD HL,(GW32_TARGET)
    LD DE,(GW32_TARGET+2)
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_GV
    JP NZ,globwarn32_done
    LD A,(GW32_STAGE)
    OR A
    JP NZ,globwarn32_resumed_store
    LD HL,(GW32_SOURCE)
    LD DE,(GW32_SOURCE+2)
    CALL globwarn32_cv
    RET C
    OR A
    JP Z,globwarn32_done
    LD (GW32_NEW_CV),HL
    LD (GW32_NEW_CV+2),DE
    CALL globwarn32_function
    RET C
    LD A,(FN32_CACHE+24)
    LD (GW32_NEW_FLAGS),A
    LD HL,FN32_CACHE+32
    LD DE,GW32_NEW_CONSTANT
    LD BC,4
    LDIR
    LD HL,(GW32_TARGET)
    LD DE,(GW32_TARGET+2)
    CALL globwarn32_code_slot
    RET C
    LD A,H
    OR L
    OR D
    OR E
    CALL Z,globwarn32_local_previous
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,globwarn32_done
    CALL globwarn32_cv
    RET C
    OR A
    JP Z,globwarn32_done
    LD (GW32_OLD_CV),HL
    LD (GW32_OLD_CV+2),DE
    LD BC,(GW32_NEW_CV)
    OR A
    SBC HL,BC
    JR NZ,globwarn32_different_cv
    EX DE,HL
    LD BC,(GW32_NEW_CV+2)
    SBC HL,BC
    JP Z,globwarn32_done
globwarn32_different_cv:
    LD HL,(GW32_OLD_CV)
    LD DE,(GW32_OLD_CV+2)
    CALL globwarn32_function
    RET C
    LD A,(FN32_CACHE+24)
    LD (GW32_OLD_FLAGS),A
    LD HL,FN32_CACHE+32
    LD DE,GW32_OLD_CONSTANT
    LD BC,4
    LDIR
    LD A,(GW32_OLD_FLAGS)
    AND 4
    JR Z,globwarn41_regular
    LD A,(GW32_NEW_FLAGS)
    AND 4
    JR Z,globwarn32_constant
    LD A,38
    CALL warning41_enabled
    RET C
    OR A
    JP NZ,globwarn32_constant
    LD HL,(GW32_OLD_CONSTANT)
    LD DE,(GW32_OLD_CONSTANT+2)
    CALL scalar32_string
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD HL,(GW32_NEW_CONSTANT)
    LD DE,(GW32_NEW_CONSTANT+2)
    CALL scalar32_string
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    CALL run32_string_order
    RET C
    OR A
    JR Z,globwarn32_prototype
    JR globwarn32_constant
globwarn41_regular:
    LD A,(GW32_LOCAL)
    OR A
    JR NZ,globwarn32_prototype
    LD A,3
    LD (GW32_STAGE),A
    CALL globwarn32_message
    RET C
    OR A
    RET NZ
    JR globwarn32_prototype
globwarn32_constant:
    LD A,1
    LD (GW32_STAGE),A
    CALL globwarn32_message
    RET C
    OR A
    RET NZ
globwarn32_prototype:
    LD A,(GW32_LOCAL)
    OR A
    JR NZ,globwarn32_done
    LD A,(GW32_STAGE)
    CP 2
    JR Z,globwarn32_done
    LD HL,(GW32_OLD_CV)
    LD DE,(GW32_OLD_CV+2)
    CALL globwarn32_function
    RET C
    LD BC,P56_OLD
    CALL prototype56_descriptor
    RET C
    LD HL,(GW32_NEW_CV)
    LD DE,(GW32_NEW_CV+2)
    CALL globwarn32_function
    RET C
    LD BC,P56_NEW
    CALL prototype56_descriptor
    RET C
    CALL prototype56_compare
    RET C
    OR A
    JR Z,globwarn32_done
    LD A,2
    LD (GW32_STAGE),A
    CALL globwarn32_message
    RET C
    OR A
    RET NZ
globwarn32_done:
    LD HL,0
    LD (GW32_OP),HL
    LD (GW32_OP+2),HL
    XOR A
    RET

; On returning from the first warning, the hook frame has transferred its
; pair to HK32_VALUE. Keep both CVs live until the prototype check finishes.
; Scheduling a second callback can reuse every run-loop temporary.
globwarn32_resumed_store:
    LD A,(GW32_LOCAL)
    OR A
    JR NZ,globwarn32_done
    LD A,(GW32_STAGE)
    CP 2
    JR Z,globwarn32_done
    LD HL,0
    CALL globwarn32_saved_cv
    RET C
    LD (GW32_OLD_CV),HL
    LD (GW32_OLD_CV+2),DE
    LD HL,1
    CALL globwarn32_saved_cv
    RET C
    LD (GW32_NEW_CV),HL
    LD (GW32_NEW_CV+2),DE
    LD HL,(HK32_VALUE)
    LD DE,(HK32_VALUE+2)
    PUSH DE
    PUSH HL
    LD HL,0
    LD (HK32_VALUE),HL
    LD (HK32_VALUE+2),HL
    CALL globwarn32_prototype
    POP HL
    POP DE
    PUSH AF
    CALL sv32_release
    JR C,globwarn32_release_failed
    POP AF
    RET
globwarn32_release_failed:
    POP BC
    RET
globwarn32_saved_cv:
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    LD HL,(HK32_VALUE)
    LD DE,(HK32_VALUE+2)
    JP av32_get
; Borrowed RV -> CV, A=1 if callable, zero for other values.
globwarn32_cv:
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_RV
    JR NZ,globwarn32_no_cv
    CALL sv32_payload_id
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD A,(HL)
    POP HL
    POP DE
    CP V32_CV
    JR NZ,globwarn32_no_cv
    LD A,1
    OR A
    RET
globwarn32_no_cv:
    XOR A
    RET
globwarn32_function:
    CALL cv32_follow
    RET C
    CALL sv32_view
    RET C
    INC HL
    BIT 2,(HL)
    DEC HL
    JP NZ,stash42_cv_metadata
    INC HL
    LD A,(HL)
    AND 96
    DEC HL
    JR NZ,globwarn32_stub_flags
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,function32_read
globwarn32_stub_flags:
    XOR A
    LD (FN32_CACHE+62),A
    LD (FN32_CACHE+63),A
    LD A,(HL)
    CP V32_CV
    JR NZ,globwarn36_plain_stub
    PUSH HL
    INC HL
    BIT 6,(HL)
    POP HL
    JR Z,globwarn36_plain_stub
    LD DE,20
    ADD HL,DE
    LD A,(HL)
    CP 5
    LD A,2
    JR Z,globwarn36_stub_flags_ready
    LD A,(HL)
    CP 19
    JR C,globwarn36_plain_stub
    CP 25
    JR NC,globwarn57_native_prototype
    CP 22
    LD A,3
    JR C,globwarn56_core_prototype
    LD A,(HL)
    CP 24
    LD A,4
    JR C,globwarn56_core_prototype
    LD A,5
    JR globwarn56_core_prototype
globwarn57_native_prototype:
    CP 33
    JP Z,first59_prototype
    CP 31
    JR NC,globwarn36_plain_stub
    LD A,2
    LD (FN32_CACHE+63),A
    LD A,4
    LD (FN32_CACHE+62),A
    LD HL,1
    LD (FN32_CACHE+54),HL
    LD (FN32_CACHE+60),HL
    LD A,32
    JR globwarn36_stub_flags_ready
globwarn56_core_prototype:
    LD (FN32_CACHE+63),A
globwarn36_plain_stub:
    XOR A
globwarn36_stub_flags_ready:
    LD (FN32_CACHE+24),A
    LD HL,0
    LD (FN32_CACHE+32),HL
    LD (FN32_CACHE+34),HL
    OR A
    RET
globwarn32_code_slot:
    CALL sv32_view
    RET C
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
    JP av32_get
globwarn32_previous:
    LD A,H
    OR L
    DEC HL
    JR NZ,globwarn32_previous_ready
    DEC DE
globwarn32_previous_ready:
    LD (GW32_INDEX),HL
    LD (GW32_INDEX+2),DE
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    RET
globwarn32_get:
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    XOR A
    JP alias32_resolve

globwarn32_message:
    LD A,(GW32_STAGE)
    CP 4
    LD A,24
    JR NC,globwarn41_regular_mode
    LD A,(GW32_STAGE)
    CP 3
    LD A,38
    JR Z,globwarn41_regular_mode
    LD A,(GW32_STAGE)
    CP 2
    LD A,38
    JR NZ,globwarn41_default_mode
    LD A,70
globwarn41_default_mode:
    CALL warning41_enabled_d
    JR globwarn41_mode
globwarn41_regular_mode:
    CALL warning41_enabled
globwarn41_mode:
    RET C
    OR A
    RET Z
    DEC A
    LD (X32_DIAG_FATAL),A
    CALL diagnostic32_location
    RET C
    CALL hook32_lookup
    RET C
    LD A,(X32_DIAG_FATAL)
    OR A
    JR Z,globwarn41_capture_warn
    CALL exception32_begin_message
    JR globwarn41_capture_done
globwarn41_capture_warn:
    CALL hook32_capture
globwarn41_capture_done:
    RET C
    LD A,0xF1
    LD (S32_PORT),A
    LD A,(EX32_CAPTURE)
    OR A
    JR Z,globwarn32_text_ready
    XOR A
    LD (S32_PORT),A
globwarn32_text_ready:
    LD A,(GW32_STAGE)
    CP 4
    JR NC,globwarn42_freed_array
    CP 3
    LD HL,globwarn41_subroutine_text
    JR Z,globwarn32_prefix
    CP 1
    LD HL,globwarn32_constant_text
    JR Z,globwarn32_prefix
    LD HL,globwarn32_prototype_text
globwarn32_prefix:
    CALL globwarn32_text
    LD HL,(GW32_TARGET)
    LD DE,(GW32_TARGET+2)
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    CALL named32_read_id
    LD (S32_BUFFER),HL
    LD (S32_BUFFER+2),DE
    CALL buf_length
    RET C
    LD A,H
    OR L
    DEC HL
    JR NZ,globwarn32_name_length
    DEC DE
globwarn32_name_length:
    LD (S32_LENGTH),HL
    LD (S32_LENGTH+2),DE
    LD HL,1
    LD (S32_POSITION),HL
    LD HL,0
    LD (S32_POSITION+2),HL
    CALL scalar32_print_buffer_range
    RET C
    LD A,(GW32_STAGE)
    CP 2
    LD HL,globwarn32_redefined_text
    JR NZ,globwarn32_suffix
    CALL prototype56_tail
    RET C
    JR globwarn42_suffix_done
globwarn32_suffix:
    CALL globwarn32_text
globwarn42_suffix_done:
    CALL diagnostic32_suffix_only
    RET C
    LD A,(EX32_CAPTURE)
    OR A
    CALL NZ,exception32_end_message
    RET C
    CALL hook32_start
    RET C
    OR A
    JR NZ,globwarn41_hook_started
    LD A,(X32_DIAG_FATAL)
    OR A
    RET Z
    CALL exception32_uncaught_die
    RET C
    LD A,MM_E_DIE
    SCF
    RET
globwarn42_freed_array:
    LD HL,globwarn42_freed_text
    CALL globwarn32_text
    JP globwarn42_suffix_done
globwarn42_freed_text:
    DB 'Attempt to set length of freed array',0
globwarn41_hook_started:
    ; For warn (not a fatal diagnostic) the handler already has a copy of
    ; its message. Use that frame owner's slot for the remaining operands.
    LD A,(HK32_KIND)
    CP 1
    JR NZ,globwarn32_save_frame
    LD A,(GW32_LOCAL)
    OR A
    JR NZ,globwarn32_save_frame
    LD A,(GW32_STAGE)
    CP 1
    JR Z,globwarn32_save_cvs
    CP 3
    JR NZ,globwarn32_save_frame
globwarn32_save_cvs:
    CALL av32_new
    RET C
    LD (HK32_VALUE),HL
    LD (HK32_VALUE+2),DE
    LD HL,GW32_OLD_CV
    LD BC,0
    CALL globwarn32_save_cv
    RET C
    LD HL,GW32_NEW_CV
    LD BC,1
    CALL globwarn32_save_cv
    RET C
globwarn32_save_frame:
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_length
    RET C
    LD A,H
    OR L
    DEC HL
    JR NZ,globwarn32_hook_last
    DEC DE
globwarn32_hook_last:
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_read
    RET C
    LD A,(GW32_STAGE)
    LD (VC_ITEM+10),A
    LD A,1
    LD (VC_ITEM+11),A
    LD A,(GW32_OLD_FLAGS)
    LD (VC_ITEM+12),A
    LD A,(GW32_NEW_FLAGS)
    LD (VC_ITEM+13),A
    LD A,(GW32_LOCAL)
    LD (VC_ITEM+14),A
    LD HL,(HK32_VALUE)
    LD DE,(HK32_VALUE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,globwarn32_write_frame
    LD A,1
    LD (VC_ITEM+15),A
    LD HL,(VC_ITEM)
    LD DE,(VC_ITEM+2)
    PUSH DE
    PUSH HL
    LD HL,HK32_VALUE
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    CALL globwarn32_write_frame
    POP HL
    POP DE
    RET C
    LD BC,0
    LD (HK32_VALUE),BC
    LD (HK32_VALUE+2),BC
    CALL sv32_release
    RET C
    LD A,1
    OR A
    RET
globwarn32_write_frame:
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_write
    RET C
    LD A,1
    OR A
    RET
globwarn32_save_cv:
    LD (A32_INDEX),BC
    LD BC,0
    LD (A32_INDEX+2),BC
    LD DE,A32_VALUE
    LD BC,4
    LDIR
    LD HL,(HK32_VALUE)
    LD DE,(HK32_VALUE+2)
    JP av32_set
globwarn32_text:
    LD A,(HL)
    OR A
    RET Z
    CALL exception32_emit_byte
    INC HL
    JR globwarn32_text
globwarn32_constant_text:
    DB "Constant subroutine ",0
globwarn32_prototype_text:
    DB "Prototype mismatch: sub ",0
globwarn32_redefined_text:
    DB " redefined",0
globwarn32_none_text:
    DB " () vs none",0
globwarn32_empty_text:
    DB ": none vs ()",0

globwarn32_hook_resume:
    LD HL,HK32_RESUME_OP
    LD DE,GW32_OP
    LD BC,4
    LDIR
    LD HL,HK32_RESUME_OP
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    LD A,(HK32_ROW+10)
    LD (GW32_STAGE),A
    LD A,(HK32_ROW+12)
    LD (GW32_OLD_FLAGS),A
    LD A,(HK32_ROW+13)
    LD (GW32_NEW_FLAGS),A
    LD A,(HK32_ROW+14)
    LD (GW32_LOCAL),A
    LD A,(HK32_ROW+15)
    OR A
    RET NZ
    LD HL,HK32_VALUE
    CALL sv32_clear_owner
    RET C
    LD A,1
    OR A
    RET

; Localized constant globs retain the original constant-redefinition warning,
; although the fresh local slot has no prototype to compare against.
globwarn32_local_previous:
    CALL local32_length
    RET C
    LD (GW32_INDEX),HL
    LD (GW32_INDEX+2),DE
globwarn32_local_loop:
    LD HL,(GW32_INDEX)
    LD DE,(GW32_INDEX+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL globwarn32_previous
    LD HL,GW32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_LOCALS)
    LD DE,(X32_LOCALS+2)
    CALL vec_read
    RET C
    LD A,(VC_ITEM+20)
    CP 64
    JR NZ,globwarn32_local_loop
    LD HL,VC_ITEM+8
    LD DE,GW32_TARGET
    LD B,4
globwarn32_local_match:
    LD A,(DE)
    CP (HL)
    JR NZ,globwarn32_local_loop
    INC HL
    INC DE
    DJNZ globwarn32_local_match
    LD HL,(VC_ITEM+4)
    LD DE,(VC_ITEM+6)
    CALL globwarn32_code_slot
    RET C
    LD A,1
    LD (GW32_LOCAL),A
    OR A
    RET

globwarn41_subroutine_text:
    DB "Subroutine ",0
