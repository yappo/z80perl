; User hooks are ordinary Z80 sub calls. A managed vector retains each
; suspended diagnostic; no host callback or recursive CPU execution loop.
HK32_FRAMES EQU 0xCC40
HK32_VALUE EQU 0xCC44
HK32_CODE EQU 0xCC48
HK32_KEY EQU 0xCC4C
HK32_HASH EQU 0xCC50
HK32_KIND EQU 0xCC54
HK32_RETURNING EQU 0xCC55
HK32_RESUME_KIND EQU 0xCC56
HK32_SAVED_FLAGS EQU 0xCC57
HK32_RUNTIME_PENDING EQU 0xCC58
HK32_PROPAGATE EQU 0xCC59
HK32_ROW EQU 0xCD80
HK32_INDEX EQU 0xCC70
HK32_RESUME_OP EQU 0xCC74
EX32_HOOK_ACTIVE EQU 0xF5EE
; Continuations at frame +11: 1 glob, 2 numeric, 3 print,
; 4 rand/srand, 5 array length, 6 failed file operation.
HK32_CONT_IO EQU 6

hook32_clear:
    LD HL,HK32_KEY
    CALL sv32_clear_owner
    RET C
    LD HL,HK32_CODE
    CALL sv32_clear_owner
    RET C
    LD HL,HK32_VALUE
    JP sv32_clear_owner
; Return retained callable in CODE, or zero. Ignore an absent or undef slot.
hook32_lookup:
    CALL hook32_clear
    RET C
    LD A,(X32_DIAG_FATAL)
    INC A
    LD (HK32_KIND),A
    LD B,A
    LD A,(EX32_HOOK_ACTIVE)
    AND B
    RET NZ
    LD HL,hook32_sig_text
    LD BC,4
    CALL hook32_literal
    RET C
    LD (HK32_KEY),HL
    LD (HK32_KEY+2),DE
    CALL hook32_key
    RET C
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    CALL hv32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,hook32_lookup_done
    LD (HK32_HASH),HL
    LD (HK32_HASH+2),DE
    LD HL,HK32_KEY
    CALL sv32_clear_owner
    RET C
    LD A,(HK32_KIND)
    CP 1
    LD HL,hook32_warn_text
    LD BC,8
    JR Z,hook32_lookup_name
    LD HL,hook32_die_text
    LD BC,7
hook32_lookup_name:
    CALL hook32_literal
    RET C
    LD (HK32_KEY),HL
    LD (HK32_KEY+2),DE
    CALL hook32_key
    RET C
    LD HL,(HK32_HASH)
    LD DE,(HK32_HASH+2)
    CALL hv32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,hook32_lookup_done
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    OR A
    JR Z,hook32_lookup_done
    CP V32_PV
    JR Z,hook32_named
    CP V32_RV
    JP NZ,av32_type_error
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL sv32_retain
    RET C
    LD (HK32_CODE),HL
    LD (HK32_CODE+2),DE
hook32_lookup_done:
    LD HL,HK32_KEY
    JP sv32_clear_owner
hook32_key:
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    XOR A
    RET
hook32_named:
    ; Names use the same canonical lookup as ordinary symbolic subs.
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    LD A,128
    CALL namespace32_name
    RET C
    PUSH DE
    PUSH HL
    LD HL,HK32_KEY
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (HK32_KEY),HL
    LD (HK32_KEY+2),DE
    CALL hook32_key
    RET C
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    CALL hv32_get
    RET C
    CALL sv32_retain
    RET C
    LD (HK32_CODE),HL
    LD (HK32_CODE+2),DE
    JR hook32_lookup_done
hook32_capture:
    LD HL,(HK32_CODE)
    LD DE,(HK32_CODE+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP exception32_begin_message
; Called after the original diagnostic arguments have been consumed.
; A=1 means a user hook has been scheduled, zero means ordinary completion.
hook32_start:
    LD HL,(HK32_CODE)
    LD DE,(HK32_CODE+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,hook32_have_frames
    LD BC,32
    CALL vec_new
    RET C
    LD (HK32_FRAMES),HL
    LD (HK32_FRAMES+2),DE
hook32_have_frames:
    CALL run32_mark
    RET C
    LD HL,(EX32_VALUE)
    LD DE,(EX32_VALUE+2)
    LD A,(HK32_KIND)
    CP 4
    JR Z,hook32_propagate_argument
    CALL sv32_clone_readonly
    JR hook32_argument_ready
hook32_propagate_argument:
    CALL sv32_clone
hook32_argument_ready:
    RET C
    CALL run32_push_owned
    RET C
    LD A,(HK32_KIND)
    CP 4
    JR NZ,hook32_arguments_ready
    CALL hook32_propagate_arguments
    RET C
hook32_arguments_ready:
    CALL run32_mark_top
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_CALL_BEGIN
    LD BC,4
    LDIR
    LD A,(X32_OP+2)
    LD (HK32_SAVED_FLAGS),A
    ; Perl uses G_DISCARD without G_VOID: the hook sees scalar context.
    XOR A
    LD (X32_OP+2),A
    LD HL,(HK32_CODE)
    LD DE,(HK32_CODE+2)
    CALL run32_call_value
    RET C
hook32_save_diagnostic:
    XOR A
    LD HL,VC_ITEM
    LD DE,VC_ITEM+1
    LD BC,31
    LD (HL),A
    LDIR
    LD HL,EX32_VALUE
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,X32_CURRENT
    LD DE,VC_ITEM+4
    LD BC,4
    LDIR
    LD A,(HK32_SAVED_FLAGS)
    LD (VC_ITEM+8),A
    LD A,(EX32_HOOK_ACTIVE)
    LD (VC_ITEM+9),A
    XOR A
    LD (VC_ITEM+11),A
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_append
    RET C
    LD HL,0
    LD (EX32_VALUE),HL
    LD (EX32_VALUE+2),HL
    CALL call32_top
    RET C
    LD A,(HK32_KIND)
    LD (VC_ITEM+63),A
    CP 4
    JR NZ,hook32_frame_ready
    LD A,2
    LD (VC_ITEM+60),A
    LD HL,EX32_DEPTH
    CALL call32_increment
    LD HL,X32_EVAL_COUNT
    CALL call32_increment
hook32_frame_ready:
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    CALL vec_write
    RET C
    LD A,(HK32_KIND)
    LD B,A
    LD A,(EX32_HOOK_ACTIVE)
    OR B
    LD (EX32_HOOK_ACTIVE),A
    LD HL,HK32_CODE
    CALL sv32_clear_owner
    RET C
    LD A,1
    OR A
    RET
; Called for both return and exception unwinding. Ownership transfers before
; releasing the old diagnostic; the new exception stays in EX32_VALUE.
hook32_restore:
    LD A,(X32_CALL_CACHE+63)
    OR A
    RET Z
    LD (HK32_RESUME_KIND),A
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_length
    RET C
    LD A,H
    OR L
    DEC HL
    JR NZ,hook32_last
    DEC DE
hook32_last:
    LD (HK32_INDEX),HL
    LD (HK32_INDEX+2),DE
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,HK32_ROW
    LD BC,32
    LDIR
    LD HL,HK32_INDEX
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_resize
    RET C
    CALL io47_print_restore_frame
    RET C
    CALL io52_warning_restore
    RET C
    CALL io48_restore_warning
    RET C
    CALL alast42_restore_warning
    RET C
    CALL warning42_restore
    RET C
    CALL pack56_restore_hook
    RET C
    CALL unicode56_length_restore
    RET C
    LD HL,HK32_ROW
    LD DE,HK32_VALUE
    LD BC,4
    LDIR
    LD HL,HK32_ROW+4
    LD DE,HK32_RESUME_OP
    LD BC,4
    LDIR
    LD A,(HK32_ROW+8)
    LD (HK32_SAVED_FLAGS),A
    LD A,(HK32_ROW+9)
    LD (EX32_HOOK_ACTIVE),A
    LD A,(HK32_RETURNING)
    OR A
    RET NZ
    LD (HK32_RESUME_KIND),A
    LD HL,0
    LD (GW32_OP),HL
    LD (GW32_OP+2),HL
    LD (WN41_OP),HL
    LD (WN41_OP+2),HL
    LD (WP41_OP),HL
    LD (WP41_OP+2),HL
    LD HL,HK32_VALUE
    JP sv32_clear_owner
hook32_resume:
    LD A,(HK32_RESUME_KIND)
    OR A
    RET Z
    LD (HK32_KIND),A
    XOR A
    LD (HK32_RESUME_KIND),A
    LD A,(HK32_KIND)
    CP 4
    JR Z,hook32_restore_op
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
hook32_restore_op:
    LD HL,(HK32_RESUME_OP)
    LD DE,(HK32_RESUME_OP+2)
    LD (X32_CURRENT),HL
    LD (X32_CURRENT+2),DE
    CALL op32_view
    RET C
    LD DE,X32_OP
    LD BC,32
    LDIR
    LD A,(HK32_SAVED_FLAGS)
    LD (X32_OP+2),A
    LD A,(HK32_KIND)
    CP 4
    JP Z,hook32_propagate_return
    CP 1
    JR Z,hook32_warn_return
    LD HL,EX32_VALUE
    CALL sv32_clear_owner
    RET C
    LD HL,HK32_VALUE
    LD DE,EX32_VALUE
    LD BC,4
    LDIR
    LD HL,0
    LD (HK32_VALUE),HL
    LD (HK32_VALUE+2),HL
    CALL exception32_uncaught_die
    RET C
    LD A,MM_E_DIE
    SCF
    RET
hook32_warn_return:
    LD A,(HK32_ROW+11)
    CP 14
    JP Z,sleep59_negative_resume
    CP 13
    JP Z,reference57_notice_resume
    LD A,(HK32_ROW+11)
    CP 12
    JP Z,unicode56_length_resume
    CP 11
    JP Z,pack56_hook_resume
    CP 10
    JP Z,warning41_print_hook_resume
    CP 9
    JP Z,io49_close_resume
    CP 8
    JP Z,io49_cast_resume
    CP 7
    JP Z,io48_hook_resume
    CP HK32_CONT_IO
    JP Z,io46_hook_resume
    CP 4
    JP Z,random42_hook_resume
    CP 3
    JP Z,warning41_print_hook_resume
    CP 2
    JP Z,warning41_hook_resume
    OR A
    JP NZ,globwarn32_hook_resume
    LD HL,HK32_VALUE
    CALL sv32_clear_owner
    RET C
    CALL diagnostic32_continue
    RET C
    LD A,1
    OR A
    RET
hook32_destroy:
    CALL unicode56_length_drop
    RET C
    CALL pack56_drop
    RET C
    CALL io52_warning_drop
    RET C
    CALL io47_print_drop
    RET C
    CALL hook32_clear
    RET C
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL vec_delete
    RET C
    LD HL,0
    LD (HK32_FRAMES),HL
    LD (HK32_FRAMES+2),HL
    RET
hook32_sig_text:
    DB "%SIG"
hook32_warn_text:
    DB "__WARN__"
hook32_die_text:
    DB "__DIE__"

hook32_literal:
    LD (S32_LOCAL_LENGTH),BC
    LD DE,S32_BYTES
    LDIR
    JP scalar32_local_pv

hook32_runtime_start:
    CALL hook32_start
    RET C
    LD (HK32_RUNTIME_PENDING),A
    OR A
    RET Z
    XOR A
    LD (X32_ERRNO),A
    RET

; A bare die with a blessed $@ can replace the exception through PROPAGATE.
; Lookup is performed in the object's class using ordinary namespace keys.
hook32_propagate_lookup:
    LD A,(HK32_PROPAGATE)
    OR A
    RET Z
    XOR A
    LD (HK32_PROPAGATE),A
    LD HL,HK32_CODE
    CALL sv32_clear_owner
    RET C
    LD HL,(EX32_VALUE)
    LD DE,(EX32_VALUE+2)
    CALL scalar32_capture
    RET C
    CALL object32_captured_class
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,hook32_lookup
    CALL unicode51_key_pv
    RET C
    LD (HK32_KEY),HL
    LD (HK32_KEY+2),DE
    LD HL,hook32_propagate_suffix
    LD BC,11
    CALL hook32_literal
    RET C
    LD (HK32_VALUE),HL
    LD (HK32_VALUE+2),DE
    LD (P32_OTHER),HL
    LD (P32_OTHER+2),DE
    LD HL,(HK32_KEY)
    LD DE,(HK32_KEY+2)
    CALL pv32_concat
    RET C
    LD (HK32_CODE),HL
    LD (HK32_CODE+2),DE
    LD A,128
    CALL namespace32_name
    RET C
    PUSH DE
    PUSH HL
    CALL hook32_clear
    POP HL
    POP DE
    RET C
    LD (HK32_KEY),HL
    LD (HK32_KEY+2),DE
    CALL hook32_key
    RET C
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    CALL hv32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,hook32_lookup
    CALL sv32_retain
    RET C
    LD (HK32_CODE),HL
    LD (HK32_CODE+2),DE
    LD HL,HK32_KEY
    CALL sv32_clear_owner
    RET C
    LD A,4
    LD (HK32_KIND),A
    RET
hook32_propagate_arguments:
    CALL diagnostic32_location
    RET C
    LD HL,(X32_DIAG_NAME)
    LD DE,(X32_DIAG_NAME+2)
    CALL sv32_make_pv
    RET C
    CALL run32_push_owned
    RET C
    LD HL,(X32_DIAG_LINE)
    LD DE,(X32_DIAG_LINE+2)
    CALL n39_from_u32
    CALL n39_make
    RET C
    JP run32_push_owned
hook32_propagate_return:
    ; PROPAGATE's result is passed to die_sv directly: empty text receives
    ; a location suffix, without repeating the bare-die fallback.
    LD HL,HK32_VALUE
    CALL sv32_clear_owner
    RET C
    LD HL,EX32_VALUE
    CALL sv32_clear_owner
    RET C
    LD HL,X32_RESULT
    LD DE,HK32_VALUE
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),HL
    LD HL,(HK32_VALUE)
    LD DE,(HK32_VALUE+2)
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_RV
    JR Z,hook32_propagate_reference
    CALL exception32_begin_message
    RET C
    XOR A
    LD (S32_PORT),A
    LD (S32_LAST),A
    LD HL,(HK32_VALUE)
    LD DE,(HK32_VALUE+2)
    CALL scalar32_print
    RET C
    LD A,(S32_LAST)
    CP 10
    JR Z,hook32_propagate_message
    CALL diagnostic32_location
    RET C
    CALL diagnostic32_suffix_only
    RET C
hook32_propagate_message:
    CALL exception32_end_message
    RET C
    LD HL,HK32_VALUE
    CALL sv32_clear_owner
    RET C
    JR hook32_propagate_die
hook32_propagate_reference:
    LD HL,HK32_VALUE
    LD DE,EX32_VALUE
    LD BC,4
    LDIR
    LD HL,0
    LD (HK32_VALUE),HL
    LD (HK32_VALUE+2),HL
hook32_propagate_die:
    LD A,1
    LD (X32_DIAG_FATAL),A
    CALL hook32_lookup
    RET C
    CALL hook32_start
    RET C
    OR A
    RET NZ
    CALL exception32_uncaught_die
    RET C
    LD A,MM_E_DIE
    SCF
    RET
hook32_propagate_suffix:
    DB "::PROPAGATE"

X32_RETHROW EQU 0xCC84
; The loader resumes the same machine loop after scheduling the callback.
; This avoids nesting a Z80 execution loop on the CPU stack per module.
hook32_module_start:
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL exec32_view
    RET C
    LD HL,(EX32_VALUE)
    LD DE,(EX32_VALUE+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD A,1
    LD (X32_DIAG_FATAL),A
    CALL hook32_lookup
    RET C
    CALL hook32_start
    RET C
    OR A
    RET Z
    LD (X32_RETHROW),A
    XOR A
    LD (X32_ERRNO),A
    LD (M32_ERROR),A
    LD A,1
    OR A
    RET
hook32_module_completed:
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL exec32_view
    RET C
    LD A,(X32_RETHROW)
    PUSH AF
    XOR A
    LD (X32_RETHROW),A
    POP AF
    OR A
    RET

; A compile-time error leaves ordinary sub frames for inspection. Unwind
; them before delivering the BEGIN rethrow, restoring local hook entries.
hook32_unwind_fragment:
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    RET C
    CALL run32_cleanup
    RET C
hook32_unwind_next:
    CALL call32_top
    JR C,hook32_unwind_done
    CALL call32_restore
    RET C
    LD HL,X32_CALL_CACHE+52
    LD DE,X32_CURRENT
    LD BC,4
    LDIR
    JR hook32_unwind_next
hook32_unwind_done:
    CP MM_E_RETURN
    RET NZ
    LD HL,(X32_CURRENT)
    LD DE,(X32_CURRENT+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL op32_view
    RET C
    LD DE,X32_OP
    LD BC,32
    LDIR
    XOR A
    RET
