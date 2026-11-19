; Shared exception state survives suspended compiler and execution contexts.
; The device remains a page selector; all ownership and unwinding run on Z80.
EX32_VALUE EQU 0xF5E0
EX32_BYTES EQU 0xF5E4
EX32_DEPTH EQU 0xF5E8
EX32_CAPTURE EQU 0xF5EC
EX32_FAULT EQU 0xF5ED
EX32_KEY EQU 0xF5F0
EX32_GLOBAL EQU 0xF5FC
X32_EVAL_COUNT EQU 0xC830
X32_EVAL_INDEX EQU 0xC834
X32_EVAL_WANT EQU 0xC838
exception32_init:
    LD HL,EX32_VALUE
    LD DE,EX32_VALUE+1
    LD BC,31
    LD (HL),0
    LDIR
    RET
exception32_enter:
    CALL call32_context
    RET C
    LD (X32_CALL_WANT),A
    LD A,(X32_OP)
    CALL substitute37_frame_kind
    CALL NZ,exception32_clear_error
    RET C
    LD HL,(X32_SCOPES)
    LD DE,(X32_SCOPES+2)
    CALL vec_length
    RET C
    LD (X32_CALL_SCOPE_COUNT),HL
    LD (X32_CALL_SCOPE_COUNT+2),DE
    LD HL,(X32_MARKS)
    LD DE,(X32_MARKS+2)
    CALL vec_length
    RET C
    LD (X32_CALL_MARK_COUNT),HL
    LD (X32_CALL_MARK_COUNT+2),DE
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_length
    RET C
    LD (X32_CALL_BEGIN),HL
    LD (X32_CALL_BEGIN+2),DE
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,exception32_have_calls
    LD BC,64
    CALL vec_new
    RET C
    LD (X32_CALLS),HL
    LD (X32_CALLS+2),DE
exception32_have_calls:
    ; Materialize @_ so writes in eval remain visible to its enclosing call.
    LD A,1
    LD (X32_BIND_MODE),A
    CALL call32_arguments
    RET C
    ; Each live root has both an active and a suspended owner during eval.
    LD HL,(X32_PAD_ID)
    LD DE,(X32_PAD_ID+2)
    CALL sv32_retain
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    LD HL,(X32_ARGS)
    LD DE,(X32_ARGS+2)
    CALL sv32_retain
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    LD HL,(X32_CODE)
    LD DE,(X32_CODE+2)
    CALL sv32_retain
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD HL,(X32_PENDING_PAD)
    LD DE,(X32_PENDING_PAD+2)
    CALL sv32_retain
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    CALL call32_save
    RET C
    CALL call32_top
    RET C
    LD A,(X32_OP)
    CP 137
    JR NZ,exception37_old_kind
    LD HL,0
    LD (VC_ITEM+44),HL
    LD (VC_ITEM+46),HL
    LD A,7
    JR exception32_kind_ready
exception37_old_kind:
    CP 105
    LD A,1
    JR NZ,exception32_kind_ready
    LD A,6
exception32_kind_ready:
    LD (VC_ITEM+60),A
    LD A,(X32_OP)
    CP 140
    CALL Z,eval38_caller_frame
    XOR A
    LD (VC_ITEM+62),A
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    CALL vec_write
    RET C
    ; The retained temporary owners now belong to the active roots.
    LD HL,0
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),HL
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),HL
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),HL
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),HL
    LD (X32_LAST),HL
    LD (X32_LAST+2),HL
    LD HL,X32_CALL_BEGIN
    LD DE,X32_FLOOR
    LD BC,4
    LDIR
    LD HL,X32_OP+8
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    XOR A
    LD (X32_UNSPECIFIED),A
    LD (X32_LAST_SINGLE),A
    LD A,(X32_OP)
    CALL substitute37_frame_kind
    RET Z
    LD A,(X32_CALL_WANT)
    LD (X32_WANT),A
    XOR A
    LD (X32_UNSPECIFIED),A
    LD (X32_LAST_SINGLE),A
    LD HL,EX32_DEPTH
    CALL call32_increment
    LD HL,X32_EVAL_COUNT
    JP call32_increment
exception32_leave:
    JP run32_leavesub
exception32_success:
    LD A,(X32_CALL_CACHE+60)
    CP 1
    JP Z,exception32_clear_error
    XOR A
    RET
; Invoked with a copy of the frame in X32_CALL_CACHE, before owners change.
exception32_restore:
    LD A,(X32_CALL_CACHE+60)
    OR A
    RET Z
exception32_scope_loop:
    LD HL,(X32_SCOPES)
    LD DE,(X32_SCOPES+2)
    CALL vec_length
    RET C
    LD BC,(X32_CALL_CACHE+24)
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    EX DE,HL
    LD DE,(X32_CALL_CACHE+26)
    SBC HL,DE
    JP C,run32_scope_error
    LD A,H
    OR L
    OR B
    OR C
    JR Z,exception32_scope_done
    CALL run32_leave_scope
    RET C
    JR exception32_scope_loop
exception32_scope_done:
    LD A,(X32_CALL_CACHE+60)
    CP 7
    JR Z,exception32_do_restored
    CP 6
    JR Z,exception32_do_restored
    LD HL,EX32_DEPTH
    CALL exception32_decrement
    LD HL,X32_EVAL_COUNT
exception32_decrement:
    LD B,4
exception32_decrement_byte:
    LD A,(HL)
    DEC (HL)
    OR A
    RET NZ
    INC HL
    DJNZ exception32_decrement_byte
    JP run32_binding_bad
exception32_do_restored:
    XOR A
    RET
; Assign through the scalar slot, preserving references and local semantics.
exception32_store_error:
    CALL exception32_error_slot
    RET C
    PUSH DE
    PUSH HL
    LD HL,EX32_VALUE
    LD DE,V32_SOURCE_ID
    LD BC,4
    LDIR
    POP HL
    POP DE
    JP sv32_assign
exception32_error_slot:
    LD HL,X32_GLOBAL_ID
    LD DE,EX32_GLOBAL
    LD BC,4
    LDIR
    LD HL,0x4024
    LD (S32_BYTES),HL
    LD HL,2
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (EX32_KEY),HL
    LD (EX32_KEY+2),DE
    CALL sv32_view
    JR C,exception32_slot_failed
    CALL sv32_payload_id
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD HL,(EX32_GLOBAL)
    LD DE,(EX32_GLOBAL+2)
    CALL hv32_ensure
exception32_slot_failed:
    PUSH AF
    PUSH DE
    PUSH HL
    LD HL,EX32_KEY
    CALL sv32_clear_owner
    POP HL
    POP DE
    POP AF
    RET
exception32_clear_error:
    LD HL,0
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (EX32_VALUE),HL
    LD (EX32_VALUE+2),DE
    CALL exception32_store_error
    PUSH AF
    LD HL,EX32_VALUE
    CALL sv32_clear_owner
    POP AF
    RET

; A diagnostic sink uses the ordinary managed vector, width one. Register
; and window-6 preservation lets the scalar formatter stream paged PVs.
exception32_begin_message:
    LD HL,EX32_VALUE
    CALL sv32_clear_owner
    RET C
    XOR A
    LD (EX32_FAULT),A
    LD BC,1
    CALL vec_new
    RET C
    LD (EX32_BYTES),HL
    LD (EX32_BYTES+2),DE
    LD A,1
    LD (EX32_CAPTURE),A
    XOR A
    RET
exception32_emit_byte:
    PUSH AF
    LD A,(S32_PORT)
    OR A
    JR Z,exception32_emit_capture
    POP AF
    OUT (0xF1),A
    RET
exception32_emit_capture:
    POP AF
    PUSH AF
    PUSH BC
    PUSH DE
    PUSH HL
    LD (VC_ITEM),A
    IN A,(0x8C)
    LD L,A
    IN A,(0x8D)
    LD H,A
    PUSH HL
    LD A,(EX32_FAULT)
    OR A
    JR NZ,exception32_emit_restore
    LD HL,(EX32_BYTES)
    LD DE,(EX32_BYTES+2)
    CALL vec_append
    JR NC,exception32_emit_restore
    LD (EX32_FAULT),A
exception32_emit_restore:
    POP HL
    LD A,L
    OUT (0x8C),A
    LD A,H
    OUT (0x8D),A
    POP HL
    POP DE
    POP BC
    POP AF
    RET
exception32_end_message:
    XOR A
    LD (EX32_CAPTURE),A
    LD A,(EX32_FAULT)
    OR A
    JR NZ,exception32_message_failed
    LD HL,(EX32_BYTES)
    LD DE,(EX32_BYTES+2)
    CALL vec_length
    JR C,exception32_message_failed
    LD (S32_LENGTH),HL
    LD (S32_LENGTH+2),DE
    LD HL,(VC_CACHE+8)
    LD DE,(VC_CACHE+10)
    CALL sv32_make_pv
    JR C,exception32_message_failed
    LD (EX32_VALUE),HL
    LD (EX32_VALUE+2),DE
    CALL sv32_view
    JR C,exception32_message_failed
    LD DE,16
    ADD HL,DE
    EX DE,HL
    LD HL,S32_LENGTH
    LD BC,4
    LDIR
    XOR A
exception32_message_failed:
    PUSH AF
    LD HL,(EX32_BYTES)
    LD DE,(EX32_BYTES+2)
    CALL vec_delete
    LD HL,0
    LD (EX32_BYTES),HL
    LD (EX32_BYTES+2),HL
    POP AF
    OR A
    RET Z
    SCF
    RET
; Before streaming die, preserve a single reference as an exception value.
; A=1 means the reference was retained; A=0 means format a string.
exception32_reference:
    LD HL,(X32_END)
    LD BC,(X32_START)
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    LD HL,(X32_END+2)
    LD DE,(X32_START+2)
    SBC HL,DE
    LD A,H
    OR L
    OR B
    JR NZ,exception32_not_reference
    LD A,C
    CP 1
    JR NZ,exception32_not_reference
    LD HL,X32_START
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    XOR A
    CALL alias32_resolve
    RET C
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD A,(HL)
    POP HL
    POP DE
    CP V32_RV
    JR NZ,exception32_not_reference
    CALL sv32_clone
    RET C
    LD (EX32_VALUE),HL
    LD (EX32_VALUE+2),DE
    LD A,1
    OR A
    RET
exception32_not_reference:
    XOR A
    RET
; A runtime error can resume only when this execution owns an eval frame.
; Return A=1/NC when caught, A=0/NC when it belongs to an outer context.
exception32_catch:
    LD HL,(X32_EVAL_COUNT)
    LD DE,(X32_EVAL_COUNT+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,(EX32_VALUE)
    LD DE,(EX32_VALUE+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
exception32_unwind:
    CALL call32_top
    RET C
    LD A,(VC_ITEM+60)
    CP 7
    JR Z,exception32_unwind_do
    CP 6
    JR Z,exception32_unwind_do
    OR A
    JR NZ,exception32_found
exception32_unwind_do:
    CALL call32_restore
    RET C
    JR exception32_unwind
exception32_found:
    CP 2
    JP Z,exception32_propagate_failed
    LD A,(X32_WANT)
    LD (X32_EVAL_WANT),A
    CALL call32_restore
    RET C
    CALL exception32_store_error
    RET C
    LD HL,EX32_VALUE
    CALL sv32_clear_owner
    RET C
    LD A,(X32_EVAL_WANT)
    CP 2
    JR Z,exception32_caught
    ; Void expressions also produce a disposable undef, matching call OPs.
    CALL sv32_new
    RET C
    CALL run32_push_owned
    RET C
exception32_caught:
    XOR A
    LD (X32_ERRNO),A
    LD A,1
    OR A
    RET

; Classify language errors explicitly. Corrupt IDs, allocator exhaustion,
; broken frames and host/CPU stops must not be disguised as caught die.
exception32_language_error:
    CP MM_E_UNDEF_ACTIVE
    RET Z
    CP 3
    RET Z
    CP 9
    RET Z
    CP 10
    RET Z
    CP 14
    RET Z
    CP 19
    RET Z
    CP 20
    RET Z
    CP 21
    RET Z
    CP 22
    RET Z
    CP 24
    RET Z
    CP 25
    RET Z
    CP 29
    RET Z
    CP 31
    RET Z
    CP 32
    RET Z
    CP 35
    RET Z
    CP 37
    RET Z
    CP 38
    RET Z
    CP 39
    RET Z
    CP 40
    RET Z
    CP 41
    RET Z
    CP 42
    RET Z
    CP 43
    RET Z
    CP 44
    RET Z
    CP 45
    RET Z
    CP 46
    RET Z
    CP 47
    RET Z
    CP 53
    RET Z
    CP 54
    RET Z
    CP 55
    RET Z
    CP 57
    RET Z
    CP 58
    RET Z
    CP MM_E_UTF8
    RET Z
    CP MM_E_STRICT_VARS
    RET Z
    CP MM_E_STRICT_SUBS
    RET Z
    CP MM_E_STRICT_REFS
    RET Z
    CP MM_E_REGEX
    RET
; Current execution mapping is preserved around the machine's formatter.
exception32_runtime_error:
    LD A,(X32_ERRNO)
    CALL exception32_language_error
    JR Z,exception32_runtime_language
    PUSH AF
    CALL exception32_cleanup
    POP AF
    SCF
    RET
exception32_runtime_language:
    ; DIE has already delivered its hook and, when uncaught, its output.
    LD A,(X32_ERRNO)
    CP MM_E_DIE
    RET Z
    LD HL,(EX32_VALUE)
    LD DE,(EX32_VALUE+2)
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    LD A,1
    LD (X32_DIAG_FATAL),A
    CALL hook32_lookup
    RET C
    LD HL,(HK32_CODE)
    LD DE,(HK32_CODE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,exception32_runtime_capture
    LD HL,(EX32_DEPTH)
    LD DE,(EX32_DEPTH+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
exception32_runtime_capture:
    CALL exception32_begin_message
    RET C
    CALL diagnostic32_location
    RET C
    LD HL,X32_DIAG_LINE
    LD DE,M32_LINE
    LD BC,4
    LDIR
    LD HL,X32_DIAG_NAME
    LD DE,M32_FILE
    LD BC,4
    LDIR
    LD A,(X32_OP)
    LD (M32_KIND),A
    LD A,(X32_OP+2)
    LD (M32_FLAGS),A
    LD A,(X32_ERRNO)
    LD (M32_ERROR),A
    CP MM_E_STRICT_REFS
    CALL Z,hints40_capture_ref_error
    LD A,(X32_ERRNO)
    CP 46
    JR Z,exception34_message
    CP 47
    JR Z,exception34_message
    CP MM_E_UNDEFINED_SUB
    JR NZ,exception32_format_runtime
    CALL symbolref32_diagnostic_name
    RET C
    JR exception32_format_runtime
exception34_message:
    CALL inheritance34_message_buffer
    RET C
exception32_format_runtime:
    CALL exec32_mapping
    PUSH HL
    CALL machine32_format_error
    CALL exception32_end_message
    PUSH AF
    POP BC
    POP HL
    CALL exec32_map
    PUSH BC
    POP AF
    RET C
    JP hook32_runtime_start
; Called before a module loader formats or destroys the failed child.
exception32_module_message:
    LD A,(M32_ERROR)
    CP MM_E_MODULE_RELOAD
    JP Z,exception48_reload_message
    CALL exception32_language_error
    JR NZ,exception32_module_uncaught
    LD HL,(EX32_VALUE)
    LD DE,(EX32_VALUE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,exception32_module_pending
    LD HL,(EX32_DEPTH)
    LD DE,(EX32_DEPTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,exception32_module_capture
    CALL exception32_implicit_capture
    JR Z,exception32_module_uncaught
exception32_module_capture:
    CALL exception32_begin_message
    RET C
    CALL machine32_diagnostic_current
    CALL exception32_end_message
    RET C
exception32_module_pending:
    XOR A
    RET
exception32_module_uncaught:
    JP machine32_diagnostic_current
; Try the currently suspended execution. A compiler fragment's failure
; still belongs to that fragment, not to an eval in its surrounding source.
exception32_module_catch:
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL exec32_view
    RET C
    CALL exception32_catch
    RET C
    OR A
    RET Z
    XOR A
    LD (M32_ERROR),A
    LD (X32_BUSY),A
    LD A,1
    OR A
    RET

exception32_uncaught_die:
    CALL exception32_implicit_capture
    RET NZ
exception32_emit_uncaught:
    LD HL,(EX32_DEPTH)
    LD DE,(EX32_DEPTH+2)
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    LD A,0xF1
    LD (S32_PORT),A
    LD HL,(EX32_VALUE)
    LD DE,(EX32_VALUE+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL scalar32_print
    RET C
    LD HL,EX32_VALUE
    JP sv32_clear_owner
; Empty die uses the current $@, adding Perl's propagated marker for strings.
; Return 0 for an empty old error, 1 for text, 2 for a retained reference.
exception32_default:
    CALL exception32_error_slot
    RET C
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_RV
    JR Z,exception32_default_ref
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL scalar32_print
    RET C
    LD A,(S32_WRITTEN)
    OR A
    RET
exception32_default_ref:
    LD A,1
    LD (HK32_PROPAGATE),A
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL sv32_clone
    RET C
    LD (EX32_VALUE),HL
    LD (EX32_VALUE+2),DE
    LD HL,(EX32_BYTES)
    LD DE,(EX32_BYTES+2)
    CALL vec_delete
    RET C
    LD HL,0
    LD (EX32_BYTES),HL
    LD (EX32_BYTES+2),HL
    XOR A
    LD (EX32_CAPTURE),A
    LD A,2
    OR A
    RET

EX32_SAVED EQU 0xF5F4
; require propagates a failed child as a string with its caller's location.
; The previous error remains owned while the new diagnostic is assembled.
EX32_MESSAGE_KIND EQU 0xF5F8
exception32_use_rethrow:
    CALL warning41_is_compile_fragment
    OR A
    JR Z,exception41_regular_use
    XOR A
    RET
exception41_regular_use:
    ; Version-policy errors occur after the implicit BEGIN has succeeded.
    LD A,(M32_ERROR)
    CP 53
    JR C,exception40_use_regular
    CP 56
    JR NC,exception40_use_regular
    XOR A
    RET
exception40_use_regular:
    LD A,(M32_PHASE)
    CP 3
    JR Z,exception32_use_rethrow_active
    XOR A
    RET
exception32_use_rethrow_active:
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    RET C
    LD A,(X32_PHASE_KIND)
    OR A
    JR NZ,exception32_module_rethrow
    LD A,1
    JR exception32_module_rethrow
exception32_require_rethrow:
    XOR A
exception32_module_rethrow:
    LD (EX32_MESSAGE_KIND),A
    LD HL,(EX32_VALUE)
    LD DE,(EX32_VALUE+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,exception32_phase_uncaught
    LD (EX32_SAVED),HL
    LD (EX32_SAVED+2),DE
    LD HL,0
    LD (EX32_VALUE),HL
    LD (EX32_VALUE+2),HL
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    RET C
    CALL diagnostic32_location
    RET C
    CALL exception32_use_location
    RET C
    CALL exception32_begin_message
    RET C
    XOR A
    LD (S32_PORT),A
    LD HL,(EX32_SAVED)
    LD DE,(EX32_SAVED+2)
    CALL scalar32_print
    RET C
    LD HL,EX32_SAVED
    CALL sv32_clear_owner
    RET C
    CALL exception32_phase_suffix
    RET C
    JP exception32_end_message
exception32_phase_suffix:
    LD A,(EX32_MESSAGE_KIND)
    OR A
    LD HL,exception32_require_text
    JR Z,exception32_module_text
    CP 1
    LD HL,exception32_use_text
    JR Z,exception32_module_text
    CP 2
    LD HL,exception32_unitcheck_text
    JR Z,exception32_phase_queue_text
    CP 3
    LD HL,exception32_check_text
    JR Z,exception32_phase_queue_text
    CP 4
    LD HL,exception32_init_text
    JR Z,exception32_phase_queue_text
    LD HL,exception32_end_text
exception32_phase_queue_text:
    JP exception32_text
exception32_module_text:
    CALL exception32_text
    JP diagnostic32_suffix_only
exception32_phase_uncaught:
    LD A,(M32_ERROR)
    CALL exception32_language_error
    RET NZ
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    RET C
    CALL diagnostic32_location
    RET C
    CALL exception32_use_location
    RET C
    LD A,0xF1
    LD (S32_PORT),A
    JP exception32_phase_suffix
exception32_unitcheck_text:
    DB "UNITCHECK failed--call queue aborted.",10,0
exception32_check_text:
    DB "CHECK failed--call queue aborted.",10,0
exception32_init_text:
    DB "INIT failed--call queue aborted.",10,0
exception32_end_text:
    DB "END failed--call queue aborted.",10,0
exception32_text:
    LD A,(HL)
    OR A
    RET Z
    CALL exception32_emit_byte
    INC HL
    JR exception32_text
exception32_require_text:
    DB "Compilation failed in require",0

exception32_use_text:
    DB "BEGIN failed--compilation aborted",0

; Perl starts $@ as a defined empty string. Create it only when this special
; global is first accessed; explicitly assigned undef is not changed later.
exception32_ensure_global:
    LD A,(B32_CACHE+12)
    AND 32
    RET Z
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    CALL hv32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    CALL exception32_clear_error
    RET C
    LD HL,B32_CACHE
    LD DE,H32_KEY
    LD BC,4
    LDIR
    XOR A
    RET

exception32_use_location:
    LD A,(EX32_MESSAGE_KIND)
    CP 1
    JR Z,exception32_use_location_active
    XOR A
    RET
exception32_use_location_active:
    CALL exec32_mapping
    PUSH HL
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    CALL compile32_view
    JR C,exception32_use_location_restore
    LD HL,(CC32_USE_LOCATION)
    LD DE,(CC32_USE_LOCATION+2)
    CALL location32_view
    JR C,exception32_use_location_restore
    LD DE,4
    ADD HL,DE
    LD DE,M32_LINE
    LD BC,4
    LDIR
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_view
    JR C,exception32_use_location_restore
    LD DE,28
    ADD HL,DE
    LD DE,M32_FILE
    LD BC,4
    LDIR
exception32_use_location_restore:
    PUSH AF
    POP BC
    POP HL
    CALL exec32_map
    PUSH BC
    POP AF
    RET C
    LD HL,M32_LINE
    LD DE,X32_DIAG_LINE
    LD BC,4
    LDIR
    LD HL,M32_FILE
    LD DE,X32_DIAG_NAME
    LD BC,4
    LDIR
    XOR A
    RET

; Terminal cleanup also covers allocation failure during message construction.
; A child machine restore must NOT call this: an outer eval owns the error.
exception32_cleanup:
    XOR A
    LD (EX32_CAPTURE),A
    LD HL,EX32_VALUE
    CALL sv32_clear_owner
    RET C
    LD HL,EX32_KEY
    CALL sv32_clear_owner
    RET C
    LD HL,EX32_SAVED
    CALL sv32_clear_owner
    RET C
    LD HL,(EX32_BYTES)
    LD DE,(EX32_BYTES+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL vec_delete
    RET C
    LD HL,0
    LD (EX32_BYTES),HL
    LD (EX32_BYTES+2),HL
    XOR A
    RET

exception32_false_rethrow:
    LD HL,(EX32_VALUE)
    LD DE,(EX32_VALUE+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,machine32_restore
    LD HL,(ML32_FRAME)
    LD DE,(ML32_FRAME+2)
    CALL sv32_retain
    RET C
    LD (EX32_SAVED),HL
    LD (EX32_SAVED+2),DE
    CALL machine32_restore
    RET C
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    RET C
    CALL diagnostic32_location
    RET C
    CALL exception32_begin_message
    RET C
    XOR A
    LD (S32_PORT),A
    LD HL,(EX32_SAVED)
    LD DE,(EX32_SAVED+2)
    CALL scalar32_print
    RET C
    LD HL,EX32_SAVED
    CALL sv32_clear_owner
    RET C
    LD HL,exception32_false_text
    CALL exception32_text
    CALL diagnostic32_suffix_only
    RET C
    JP exception32_end_message
exception32_false_text:
    DB " did not return a true value",0

; The failed %INC entry belongs to the current require, before a child
; machine is entered. Preserve its name while mapping the execution page.
exception48_reload_message:
    CALL module32_map
    LD HL,(ML32_FRAME)
    LD DE,(ML32_FRAME+2)
    CALL sv32_retain
    RET C
    LD (EX32_SAVED),HL
    LD (EX32_SAVED+2),DE
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    RET C
    CALL diagnostic32_location
    RET C
    CALL exception32_begin_message
    RET C
    XOR A
    LD (S32_PORT),A
    LD HL,exception48_reload_text
    CALL exception32_text
    LD HL,(EX32_SAVED)
    LD DE,(EX32_SAVED+2)
    CALL scalar32_print
    RET C
    LD HL,EX32_SAVED
    CALL sv32_clear_owner
    RET C
    LD HL,exception48_reload_suffix
    CALL exception32_text
    CALL diagnostic32_suffix_only
    RET C
    JP exception32_end_message
exception48_reload_text:
    DB "Attempt to reload ",0
exception48_reload_suffix:
    DB " aborted.",10,"Compilation failed in require",0

exception32_propagate_failed:
    ; G_EVAL|G_KEEPERR: keep $@ from the outer die, discard the method's
    ; failing return and resume propagation with undef.
    LD A,1
    LD (HK32_RETURNING),A
    CALL call32_restore
    PUSH AF
    XOR A
    LD (HK32_RETURNING),A
    POP AF
    RET C
    LD HL,EX32_VALUE
    CALL sv32_clear_owner
    RET C
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
    CALL sv32_new
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    CALL hook32_resume
    RET NC
    CP MM_E_DIE
    RET NZ
    JP exception32_catch

; require and compile-time fragments are protected by Perl's implicit eval.
; The loader appends its context before the final diagnostic is emitted.
exception32_implicit_capture:
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    LD A,(X32_MODULE)
    OR A
    RET
