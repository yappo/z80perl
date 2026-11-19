; Module requests yield after an OP, with no CPU call held per module depth.
X32_REQUEST EQU 0xC810
X32_MODULE EQU 0xC814
ML32_FRAMES EQU 0xC004
ML32_INDEX EQU 0xC008
ML32_RESULT EQU 0xC00C
ML32_ERROR EQU 0xC010
ML32_CAUSE EQU 0xC011
ML32_DIAG_DONE EQU 0xC012
ML32_FRAME EQU 0xC100
; Frame64 owns key PV0, path PV4, caller unit8, caller package PV16.
; caller OP12 is borrowed from unit8; +33 records machine32_enter success.
MM_E_MODULE_FALSE EQU 40
run32_require:
    CALL run32_pop_left
    RET C
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_PV
    JP NZ,run39_require_version
    LD A,(S32_CACHE+3)
    AND 4
    JP NZ,run39_require_version
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    ; Module keys and file readers consume complete buffers. chomp/substr
    ; may leave a valid PV range inside a larger buffer; retain only that
    ; range, as for an ordinary hash key, before publishing the request.
    CALL scalar32_key
    RET C
    LD (X32_REQUEST),HL
    LD (X32_REQUEST+2),DE
    XOR A
    RET
module32_map:
    LD HL,(M32_MODULE_PAGE)
    JP exec32_map
module32_execution_mode:
    CALL exec32_mapping
    PUSH HL
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    JR C,module32_mode_return
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    CALL unit32_view
    JR C,module32_mode_return
    LD DE,40
    ADD HL,DE
    LD A,(HL)
    CALL eval38_execution_mode
module32_mode_return:
    JP module32_runtime_return
module32_return_boundary:
    LD A,(X32_MODULE)
    OR A
    RET Z
    CALL call32_top
    JR NC,module32_return_sub
    CP MM_E_RETURN
    RET NZ
    CALL run32_mark_pop
    RET C
    CALL call32_collect
    RET C
    CALL module32_return_unwind
    RET C
    CALL module51_return
    RET C
    LD HL,0
    LD (X32_NEXT),HL
    LD (X32_NEXT+2),HL
    LD A,1
    OR A
    RET
module32_return_sub:
    XOR A
    RET

; Entered only when an ordinary source execution yields a request. All
; nested compile/run/restore transitions below are iterations, not recursion.
module32_drive:
    CALL exec32_mapping
    PUSH HL
    CALL module32_ensure
    JP C,module32_runtime_return
    XOR A
    LD (ML32_DIAG_DONE),A
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,module32_drive_use
module32_drive_request:
    CALL module32_capture
    JP C,module32_drive_fail
    CALL eval38_kind
    JP C,module32_drive_fail
    JP NZ,module38_eval_request
    CALL module32_inc_check
    JP C,module32_drive_fail
    OR A
    JP NZ,module32_drive_cached
    CALL module32_find_path
    JP C,module32_drive_fail
    CALL module32_inc_publish
    JP C,module32_drive_fail
module38_enter_child:
    CALL machine32_enter
    JP C,module32_drive_fail
    CALL module32_map
    LD A,1
    LD (ML32_FRAME+33),A
    CALL module32_frame_write
    JP C,module32_drive_fail
    CALL eval38_kind
    JP C,module32_drive_fail
    JP NZ,module38_eval_open
    LD HL,(ML32_FRAME+4)
    LD DE,(ML32_FRAME+6)
    CALL sv32_view
    JP C,module32_drive_fail
    CALL sv32_payload_id
    CALL module32_open
    JP C,module32_drive_fail
    CALL module32_map
    CALL module59_loaded_name
    JP C,module32_drive_fail
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    CALL unit32_view
    JP C,module32_drive_fail
    LD DE,40
    ADD HL,DE
    SET 0,(HL)
module38_compile_child:
    CALL machine32_compile_new
    JP C,module32_drive_fail
    LD A,1
    LD (CC32_MODULE),A
    CALL exec32_mapping
    PUSH HL
    CALL module32_map
    LD HL,(ML32_FRAME+16)
    LD DE,(ML32_FRAME+18)
    POP BC
    PUSH DE
    PUSH HL
    LD H,B
    LD L,C
    CALL exec32_map
    POP HL
    POP DE
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,namespace32_set
    JP C,module32_drive_fail
    CALL exec32_mapping
    PUSH HL
    CALL eval38_kind
    POP HL
    PUSH AF
    CALL exec32_map
    POP AF
    CALL NZ,eval38_seed
    JP C,module32_drive_fail
module32_drive_parse:
    CALL compiler32_parse
    JP C,module32_drive_fail
    CP 5
    JP Z,module32_drive_use
    CALL machine32_compile_finish
    JP C,module32_drive_fail
    CALL machine32_execute
module32_drive_after_run:
    JP C,module32_drive_fail
    PUSH AF
    CALL hook32_module_completed
    POP AF
    CP 5
    JP Z,module32_drive_request
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,module32_drive_use_done
    CALL module32_depth
    JP C,module32_drive_fail
    OR A
    JP Z,module32_drive_done
    CALL eval38_kind
    JP C,module32_drive_fail
    JP NZ,module38_eval_complete
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    JP C,module32_drive_fail
    CALL module51_result
    JP C,module32_drive_fail
    PUSH DE
    PUSH HL
    CALL module32_map
    POP HL
    POP DE
    LD (ML32_RESULT),HL
    LD (ML32_RESULT+2),DE
    CALL scalar32_truth
    JP C,module32_drive_fail
    OR A
    JP Z,module32_drive_false
    CALL machine32_restore
    JP C,module32_drive_fail
module32_drive_cached:
    CALL module32_frame_pop
    JP C,module32_drive_fail
    LD HL,(ML32_RESULT)
    LD DE,(ML32_RESULT+2)
    PUSH DE
    PUSH HL
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    POP HL
    POP DE
    JP C,module32_drive_fail
    CALL run32_push_borrowed
    JP C,module32_drive_fail
    CALL module32_map
    LD HL,ML32_RESULT
    CALL sv32_clear_owner
    JP C,module32_drive_fail
    CALL machine32_resume
    JP module32_drive_after_run
module32_drive_false:
    LD A,MM_E_MODULE_FALSE
module32_drive_fail:
    CP MM_E_EXIT
    JP Z,module59_exit
    PUSH AF
    CALL module32_map
    POP AF
    LD (ML32_ERROR),A
    LD (ML32_CAUSE),A
    LD (M32_ERROR),A
    LD HL,ML32_RESULT
    CALL sv32_clear_owner
    JP C,module32_drive_catch_failed
    CALL hook32_module_completed
    JP C,module32_drive_catch_failed
    OR A
    JP NZ,module32_drive_unwind
    CALL exception32_module_message
    CALL C,module32_message_failed
    ; A failed lookup has not entered a child machine. An eval in the
    ; current BEGIN/use fragment must catch it before fragment unwinding.
    CALL module32_map
    CALL module32_depth
    OR A
    JR Z,module42_fragment_failure
    CALL module32_frame_read
    LD A,(ML32_FRAME+33)
    OR A
    JR NZ,module42_fragment_failure
    CALL exception32_module_catch
    JP C,module32_drive_catch_failed
    OR A
    JR Z,module42_fragment_failure
    CALL module32_map
    CALL module32_path_clear
    CALL module32_frame_pop
    JP C,module32_drive_catch_failed
    JP module32_drive_caught
module42_fragment_failure:
    CALL exception32_use_rethrow
    CALL C,module32_message_failed
    LD A,(M32_PHASE)
    CP 3
    JR NZ,module32_initial_message_ready
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,module32_initial_message_ready
    CALL hook32_unwind_fragment
    JP C,module32_drive_catch_failed
    CALL hook32_module_start
    JP C,module32_drive_catch_failed
    OR A
    JP NZ,module32_drive_hook
module32_initial_message_ready:
    CALL module32_map
    LD A,1
    LD (ML32_DIAG_DONE),A
    CALL module32_path_clear
module32_drive_unwind:
    CALL module32_map
    CALL module32_depth
    OR A
    JR Z,module32_drive_error_done
    CALL module32_frame_read
    CALL module32_inc_failed
    LD A,(ML32_FRAME+33)
    OR A
    JR Z,module32_no_child_restore
    CALL phase32_forget_unitchecks
    CALL C,module32_message_failed
    CALL module32_map
    LD A,(ML32_ERROR)
    CP MM_E_MODULE_FALSE
    JR Z,module32_restore_false
    LD A,(ML32_FRAME+32)
    PUSH AF
    CALL machine32_restore
    POP BC
    JR C,module32_restored_error
    LD A,B
    OR A
    CALL Z,exception32_require_rethrow
    CALL C,module32_message_failed
    CALL exception32_use_rethrow
    JR module32_restored_error
module32_restore_false:
    CALL exception32_false_rethrow
module32_restored_error:
    CALL C,module32_message_failed
    CALL module32_map
module32_no_child_restore:
    LD A,MM_E_UNSUPPORTED
    LD (ML32_ERROR),A
    CALL module32_frame_pop
    CALL module38_unwind_hook
    JP C,module32_drive_catch_failed
    OR A
    JP NZ,module32_drive_hook
    CALL exception32_module_catch
    JR C,module32_drive_catch_failed
    OR A
    JR NZ,module32_drive_caught
    JR module32_drive_unwind
module32_drive_hook:
    CALL machine32_resume
    JP module32_drive_after_run
module32_drive_caught:
    CALL module32_map
    XOR A
    LD (ML32_DIAG_DONE),A
    LD (ML32_ERROR),A
    LD (ML32_CAUSE),A
    CALL machine32_resume
    JP module32_drive_after_run
module32_message_failed:
    LD (M32_ERROR),A
    PUSH AF
    CALL exception32_cleanup
    CALL machine32_diagnostic_current
    CALL module32_map
    POP AF
    LD (ML32_CAUSE),A
    LD (ML32_ERROR),A
    XOR A
    RET
module32_drive_catch_failed:
    PUSH AF
    CALL module32_map
    POP AF
    LD (ML32_CAUSE),A
module32_drive_error_done:
    CALL exception32_emit_uncaught
    CALL module32_map
    LD A,1
    LD (ML32_DIAG_DONE),A
    LD HL,ML32_RESULT
    CALL sv32_clear_owner
    LD A,(ML32_CAUSE)
    SCF
    JP module32_runtime_return
module32_drive_done:
    XOR A
    JP module32_runtime_return

; exit is not an exception: do not invoke DIE hooks, catch eval, or attach
; require/use diagnostics. Restore child machines so locals unwind normally.
module59_exit:
    CALL module32_map
    LD HL,ML32_RESULT
    CALL sv32_clear_owner
    JP C,module32_runtime_return
    CALL module32_path_clear
module59_exit_next:
    CALL module32_map
    CALL module32_depth
    OR A
    JR Z,module59_exit_done
    CALL module32_frame_read
    JP C,module32_runtime_return
    LD A,(ML32_FRAME+33)
    OR A
    JR Z,module59_exit_pop
    CALL machine32_restore
    JP C,module32_runtime_return
module59_exit_pop:
    CALL module32_map
    CALL module32_frame_pop
    JP C,module32_runtime_return
    JR module59_exit_next
module59_exit_done:
    LD A,1
    LD (ML32_DIAG_DONE),A
    LD A,MM_E_EXIT
    SCF
    JP module32_runtime_return

module32_capture:
    CALL module32_map
    LD HL,ML32_FRAME
    LD DE,ML32_FRAME+1
    LD BC,63
    LD (HL),0
    LDIR
    LD HL,(ML32_FRAMES)
    LD DE,(ML32_FRAMES+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,module32_capture_ready
    LD BC,64
    CALL vec_new
    RET C
    LD (ML32_FRAMES),HL
    LD (ML32_FRAMES+2),DE
module32_capture_ready:
    LD HL,M32_EXECUTION
    LD DE,ML32_FRAME+36
    LD BC,4
    LDIR
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    RET C
    LD HL,VC_ITEM+16
    LD DE,VC_ITEM+17
    LD BC,20
    LD (HL),0
    LDIR
    CALL eval38_capture
    LD HL,X32_REQUEST
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,X32_UNIT_ID
    LD BC,4
    LDIR
    LD HL,X32_CURRENT
    LD BC,4
    LDIR
    LD HL,X32_OP+24
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_REQUEST),HL
    LD (X32_REQUEST+2),HL
    CALL module32_map
    LD HL,VC_ITEM
    LD DE,ML32_FRAME
    LD BC,4
    LDIR
    LD DE,ML32_FRAME+8
    LD BC,12
    LDIR
    LD HL,VC_ITEM+16
    LD DE,ML32_FRAME+32
    LD BC,1
    LDIR
    LD HL,VC_ITEM+20
    LD DE,ML32_FRAME+40
    LD BC,13
    LDIR
    LD HL,(ML32_FRAME+8)
    LD DE,(ML32_FRAME+10)
    CALL unit32_retain
    RET C
    LD HL,(ML32_FRAME+16)
    LD DE,(ML32_FRAME+18)
    CALL sv32_retain
    RET C
    LD HL,ML32_FRAME
    LD DE,VC_ITEM
    LD BC,64
    LDIR
    LD HL,(ML32_FRAMES)
    LD DE,(ML32_FRAMES+2)
    CALL vec_append
    JR C,module32_capture_failed
    XOR A
    RET
module32_capture_failed:
    PUSH AF
    CALL module32_frame_clear
    POP AF
    RET
module32_depth:
    CALL module32_map
    LD HL,(ML32_FRAMES)
    LD DE,(ML32_FRAMES+2)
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
    RET
module32_frame_read:
    CALL module32_depth
    RET C
    LD A,H
    OR L
    DEC HL
    JR NZ,module32_frame_low
    DEC DE
module32_frame_low:
    LD (ML32_INDEX),HL
    LD (ML32_INDEX+2),DE
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(ML32_FRAMES)
    LD DE,(ML32_FRAMES+2)
    CALL vec_get
    RET C
    LD DE,ML32_FRAME
    LD BC,64
    LDIR
    XOR A
    RET
module32_frame_write:
    CALL module32_depth
    RET C
    LD A,H
    OR L
    DEC HL
    JR NZ,module32_frame_write_low
    DEC DE
module32_frame_write_low:
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,ML32_FRAME
    LD DE,VC_ITEM
    LD BC,64
    LDIR
    LD HL,(ML32_FRAMES)
    LD DE,(ML32_FRAMES+2)
    JP vec_write
module32_frame_pop:
    CALL module32_frame_read
    RET C
    CALL module32_frame_clear
    RET C
    LD HL,ML32_INDEX
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(ML32_FRAMES)
    LD DE,(ML32_FRAMES+2)
    JP vec_resize
module32_frame_clear:
    LD HL,ML32_FRAME
    CALL sv32_clear_owner
    RET C
    LD HL,ML32_FRAME+4
    CALL sv32_clear_owner
    RET C
    LD HL,ML32_FRAME+16
    CALL sv32_clear_owner
    RET C
    LD HL,ML32_FRAME+20
    CALL sv32_clear_owner
    RET C
    LD HL,ML32_FRAME+24
    CALL sv32_clear_owner
    RET C
    LD HL,(ML32_FRAME+8)
    LD DE,(ML32_FRAME+10)
    CALL unit32_release
    RET C
    LD HL,0
    LD (ML32_FRAME+8),HL
    LD (ML32_FRAME+10),HL
    XOR A
    RET
module32_controller_close:
    CALL module32_depth
    RET C
    OR A
    JR Z,module32_controller_empty
    CALL module32_frame_pop
    RET C
    JR module32_controller_close
module32_controller_empty:
    CALL module32_path_clear
    RET C
    LD HL,ML32_RESULT
    CALL sv32_clear_owner
    RET C
    LD HL,(ML32_FRAMES)
    LD DE,(ML32_FRAMES+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL vec_delete
    RET C
    LD HL,0
    LD (ML32_FRAMES),HL
    LD (ML32_FRAMES+2),HL
    XOR A
    RET

module32_runtime_return:
    PUSH AF
    POP BC
    POP HL
    CALL exec32_map
    PUSH BC
    POP AF
    RET
module32_unsupported:
    LD A,MM_E_UNSUPPORTED
    SCF
    RET

X32_PUBLISHED EQU 0xC818
; Called synchronously at a completed named sub definition. It only builds
; and publishes CVs; it never executes Perl code inside the parser step.
module32_publish_sub:
    LD HL,(CC32_SUB_ID)
    LD DE,(CC32_SUB_ID+2)
    CALL function32_read
    RET C
    LD A,(FN32_CACHE+24)
    AND 1
    RET NZ
    ; Standalone parser fixtures have no machine environment.
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD BC,(CC32_UNIT_ID)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(CC32_UNIT_ID+2)
    SBC HL,BC
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    CALL module32_prepare_fragment
    RET C
    CALL exec32_mapping
    PUSH HL
    CALL machine32_execution_new
    JP C,module32_runtime_return
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    JP C,module32_runtime_return
    XOR A
    LD (X32_NAMED_BOOT),A
    CALL named32_prepare
    JP module32_runtime_return
module32_drive_use:
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    CALL compile32_view
    JP C,module32_drive_fail
    LD A,(CC32_PHASE_EVENT)
    CP 2
    JR NZ,module32_drive_fragment
    CALL phase32_drive
    JP module32_drive_after_run
module32_drive_fragment:
    CALL module32_prepare_fragment
    JP C,module32_drive_fail
    LD HL,(CC32_FUNCTION)
    LD DE,(CC32_FUNCTION+2)
    PUSH DE
    PUSH HL
    LD HL,(CC32_REQUEST)
    LD DE,(CC32_REQUEST+2)
    PUSH DE
    PUSH HL
    CALL machine32_execution_new
    JR C,module32_use_new_failed
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
module32_use_new_failed:
    POP HL
    POP DE
    JR C,module32_use_new_error
    LD (X32_NEXT),HL
    LD (X32_NEXT+2),DE
    POP HL
    POP DE
    CALL module32_use_pad
    JP C,module32_drive_fail
    CALL caller32_use_begin
    JP C,module32_drive_fail
    XOR A
    LD (X32_WANT),A
    CALL machine32_resume
    JP module32_drive_after_run
module32_use_new_error:
    POP HL
    POP DE
    JP module32_drive_fail
module32_drive_use_done:
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    JP C,module32_drive_fail
    CALL phase32_execution_done
    JP C,module32_drive_fail
    LD HL,0
    LD (X32_USE_LOCATION),HL
    LD (X32_USE_LOCATION+2),HL
    CALL module32_restore_use_pad
    JP C,module32_drive_fail
    LD HL,0
    LD (X32_CURRENT),HL
    LD (X32_CURRENT+2),HL
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    CALL compile32_view
    JP C,module32_drive_fail
    XOR A
    LD (CC32_PHASE_EVENT),A
    LD HL,0
    LD (CC32_REQUEST),HL
    LD (CC32_REQUEST+2),HL
    LD A,1
    CALL machine32_phase
    JP module32_drive_parse

module32_missing_import:
    CALL object32_clear
    RET C
    CALL run32_mark_pop
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
    CALL sv32_new
    RET C
    JP run32_push_owned

; Walk local sub calls and require boundaries without recursive CPU calls.
; The module frame borrows caller execution+36, owned by machine32's stack.
ML32_CALL_DEPTH EQU 0xC240
ML32_CALL_EXEC EQU 0xC244
ML32_CALL_MODULE EQU 0xC248
ML32_CALL_VECTOR EQU 0xC24C
module32_caller:
    LD HL,(M32_MODULE_PAGE)
    LD A,H
    OR L
    JR NZ,module59_caller_ready
    CALL caller59_ensure
    RET C
    OR A
    RET Z
module59_caller_ready:
    CALL exec32_mapping
    PUSH HL
    LD HL,(OB32_INDEX)
    PUSH HL
    CALL module32_map
    POP HL
    JP C,module32_runtime_return
    LD (ML32_CALL_DEPTH),HL
    LD HL,0
    LD (ML32_CALL_DEPTH+2),HL
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    LD (ML32_CALL_EXEC),HL
    LD (ML32_CALL_EXEC+2),DE
    CALL module32_depth
    JP C,module32_runtime_return
    LD (ML32_CALL_MODULE),HL
    LD (ML32_CALL_MODULE+2),DE
    CALL caller59_init
module32_caller_next:
    LD HL,(ML32_CALL_EXEC)
    LD DE,(ML32_CALL_EXEC+2)
    CALL exec32_view
    JP C,module32_runtime_return
    CALL caller42_arguments_begin
    JP C,module32_runtime_return
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    PUSH DE
    PUSH HL
    CALL module32_map
    POP HL
    POP DE
    LD (ML32_CALL_VECTOR),HL
    LD (ML32_CALL_VECTOR+2),DE
    PUSH DE
    PUSH HL
    LD HL,ML32_CALL_DEPTH
    LD DE,CR32_DEPTH
    LD BC,4
    LDIR
    POP HL
    POP DE
    CALL caller32_real_frame
    JP C,module32_runtime_return
    OR A
    JP NZ,module32_runtime_return
module32_caller_boundary:
    PUSH DE
    PUSH HL
    LD HL,(ML32_CALL_EXEC)
    LD DE,(ML32_CALL_EXEC+2)
    CALL exec32_view
    POP HL
    POP DE
    JP C,module32_runtime_return
    CALL caller32_boundary
    JP C,module32_runtime_return
    OR A
    JP NZ,module32_runtime_return
    PUSH DE
    PUSH HL
    CALL module32_map
    POP HL
    POP DE
    LD (ML32_CALL_DEPTH),HL
    LD (ML32_CALL_DEPTH+2),DE
    LD HL,(ML32_CALL_MODULE)
    LD DE,(ML32_CALL_MODULE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,module59_caller_have_module
    CALL caller59_parent
    JP C,module32_runtime_return
    OR A
    JP Z,module32_runtime_return
    JP module32_caller_next
module59_caller_have_module:
    LD A,H
    OR L
    DEC HL
    JR NZ,module32_caller_module_index
    DEC DE
module32_caller_module_index:
    LD (ML32_CALL_MODULE),HL
    LD (ML32_CALL_MODULE+2),DE
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(ML59_CALL_FRAMES)
    LD DE,(ML59_CALL_FRAMES+2)
    CALL vec_read
    JP C,module32_runtime_return
    LD A,(VC_ITEM+32)
    OR A
    JR Z,module38_caller_require
    LD HL,VC_ITEM+36
    LD DE,ML32_CALL_EXEC
    LD BC,4
    LDIR
    JP module32_caller_next
module38_caller_require:
    LD HL,(ML32_CALL_DEPTH)
    LD DE,(ML32_CALL_DEPTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,module32_caller_found_boundary
    LD A,H
    OR L
    DEC HL
    JR NZ,module32_caller_outer_depth
    DEC DE
module32_caller_outer_depth:
    LD (ML32_CALL_DEPTH),HL
    LD (ML32_CALL_DEPTH+2),DE
    LD HL,VC_ITEM+36
    LD DE,ML32_CALL_EXEC
    LD BC,4
    LDIR
    JP module32_caller_next
module32_caller_found_boundary:
    ; A synthetic caller result, not a live execution call frame. Preserve
    ; the requested require name before reformatting the module record.
    LD HL,VC_ITEM
    LD DE,VC_ITEM+44
    LD BC,4
    LDIR
    LD A,3
    LD (VC_ITEM+60),A
    LD A,1
    LD (VC_ITEM+61),A
    XOR A
    LD (VC_ITEM+62),A
    LD HL,VC_ITEM+8
    LD DE,VC_ITEM+4
    LD BC,4
    LDIR
    LD HL,VC_ITEM+12
    LD DE,VC_ITEM+52
    LD BC,4
    LDIR
    LD A,1
    OR A
    JP module32_runtime_return

module32_return_unwind:
    LD HL,X32_LAST
    LD DE,X32_RESULT
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_LAST),HL
    LD (X32_LAST+2),HL
    CALL loop32_return_loops
    RET C
    LD HL,X32_LAST
    CALL sv32_clear_owner
    RET C
    LD HL,X32_RESULT
    LD DE,X32_LAST
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),HL
module32_return_scopes:
    LD HL,(X32_SCOPES)
    LD DE,(X32_SCOPES+2)
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,module32_return_stack
    CALL run32_leave_scope
    RET C
    JR module32_return_scopes
module32_return_stack:
    LD HL,0
    LD (VC_COUNT),HL
    LD (VC_COUNT+2),HL
    LD HL,(X32_MARKS)
    LD DE,(X32_MARKS+2)
    CALL vec_resize
    RET C
    LD HL,X32_FLOOR
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    JP stack32_truncate

module32_extend_root_pad:
    CALL exec32_mapping
    PUSH HL
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    JP C,module32_runtime_return
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    CALL unit32_view
    JP C,module32_runtime_return
    LD DE,48
    ADD HL,DE
    LD DE,PD32_LAYOUT
    LD BC,4
    LDIR
    LD HL,(X32_PAD_ID)
    LD DE,(X32_PAD_ID+2)
    CALL pad32_extend
    JP module32_runtime_return

; A use written inside a sub is evaluated before that sub is called. Its
; lexical slot numbers belong to that function, not to the unit root pad.
X32_USE_ROOT_PAD EQU 0xC81C
X32_USE_LAYOUT EQU 0xC820
X32_USE_INDEX EQU 0xC824
X32_USE_COUNT EQU 0xC828
X32_USE_BINDING EQU 0xC82C
module32_use_pad:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL function32_read
    RET C
    LD HL,FN32_CACHE+44
    LD DE,X32_USE_LAYOUT
    LD BC,4
    LDIR
    CALL pad32_new
    RET C
    PUSH DE
    PUSH HL
    LD HL,X32_PAD_ID
    LD DE,X32_USE_ROOT_PAD
    LD BC,4
    LDIR
    POP HL
    POP DE
    LD (X32_PAD_ID),HL
    LD (X32_PAD_ID+2),DE
    PUSH DE
    PUSH HL
    LD HL,X32_USE_LAYOUT
    LD DE,PD32_LAYOUT
    LD BC,4
    LDIR
    POP HL
    POP DE
    CALL pad32_prepare
    RET C
    LD HL,(X32_USE_LAYOUT)
    LD DE,(X32_USE_LAYOUT+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL vec_length
    RET C
    LD (X32_USE_COUNT),HL
    LD (X32_USE_COUNT+2),DE
    LD HL,0
    LD (X32_USE_INDEX),HL
    LD (X32_USE_INDEX+2),HL
module32_use_pad_next:
    LD HL,(X32_USE_COUNT)
    LD DE,(X32_USE_COUNT+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD A,H
    OR L
    DEC HL
    JR NZ,module32_use_pad_count
    DEC DE
module32_use_pad_count:
    LD (X32_USE_COUNT),HL
    LD (X32_USE_COUNT+2),DE
    LD HL,X32_USE_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_USE_LAYOUT)
    LD DE,(X32_USE_LAYOUT+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,X32_USE_BINDING
    LD BC,4
    LDIR
    LD HL,VC_ITEM
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    LD HL,(X32_USE_ROOT_PAD)
    LD DE,(X32_USE_ROOT_PAD+2)
    CALL pad32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,module32_use_pad_advance
    LD (C32_VALUE),HL
    LD (C32_VALUE+2),DE
    LD HL,X32_USE_BINDING
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    LD HL,(X32_PAD_ID)
    LD DE,(X32_PAD_ID+2)
    CALL pad32_set
    RET C
module32_use_pad_advance:
    LD HL,X32_USE_INDEX
    CALL call32_increment
    JR module32_use_pad_next
module32_restore_use_pad:
    LD HL,(X32_USE_ROOT_PAD)
    LD DE,(X32_USE_ROOT_PAD+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,X32_PAD_ID
    CALL sv32_clear_owner
    RET C
    LD HL,X32_USE_ROOT_PAD
    LD DE,X32_PAD_ID
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_USE_ROOT_PAD),HL
    LD (X32_USE_ROOT_PAD+2),HL
    XOR A
    RET

module38_eval_request:
    JP module38_enter_child
module38_eval_open:
    CALL eval38_open
    JP C,module32_drive_fail
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    CALL unit32_view
    JP C,module32_drive_fail
    LD DE,40
    ADD HL,DE
    LD (HL),3
    JP module38_compile_child
module38_eval_complete:
    CALL eval38_complete
    JP C,module32_drive_fail
    CALL machine32_resume
    JP module32_drive_after_run

; A runtime die already invoked __DIE__ in the generated execution.
; Crossing an eval boundary does not create require's additional diagnostic.
module38_unwind_hook:
    RET C
    LD A,(ML32_FRAME+32)
    OR A
    JR Z,module38_unwind_hook_start
    LD A,(ML32_CAUSE)
    CP MM_E_DIE
    JR NZ,module38_unwind_hook_start
    XOR A
    RET
module38_unwind_hook_start:
    JP hook32_module_start
