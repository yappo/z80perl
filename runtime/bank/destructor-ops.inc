DT35_CALL_UNIT EQU 0xEE30
DT35_CALL_OP EQU 0xEE34
DT49_CLOSE EQU 0xEE25

; The released object's refcount is zero. Pin it while Perl receives the
; readonly temporary RV; the pin prevents recursive zero-ref destruction.
; Return A=1 when a reference escaped, A=0 when ordinary release continues.
; On either path HL is restored to the descriptor's refcount high byte.
destroy35_release:
    PUSH HL
    LD DE,-3
    ADD HL,DE
    LD (HL),1
    POP HL
destroy35_pinned:
    CALL destroy35_save
    JP C,destroy35_no_snapshot
    JR destroy49_setup
destroy49_close_release:
    PUSH HL
    LD DE,-3
    ADD HL,DE
    LD (HL),1
    POP HL
    CALL destroy35_save
    JP C,destroy35_no_snapshot
    LD A,1
    LD (DT49_CLOSE),A
destroy49_setup:
    CALL destroy35_setup
    JP C,destroy35_failed
destroy35_callback_run:
    LD A,(DT49_CLOSE)
    OR A
    JR Z,destroy49_normal_invoke
    CALL io49_close_gv_invoke
    JR destroy49_invoked
destroy49_normal_invoke:
    CALL destroy35_invoke
destroy49_invoked:
    JR NC,destroy35_callback_done
    PUSH AF
    CALL exception32_language_error
    POP BC
    JR NZ,destroy49_callback_fault
    LD A,(DT49_CLOSE)
    OR A
    JR Z,destroy35_callback_done
    CALL io49_capture_exception
destroy49_callback_fault:
    LD A,B
    LD (DT35_ERROR),A

destroy35_callback_done:
    CALL destroy35_reblessed
    JR NC,destroy35_rebless_checked
    LD (DT35_ERROR),A
destroy35_rebless_checked:
destroy49_close_checked:
    LD A,(DT35_FLAGS)
    BIT 0,A
    JP Z,destroy35_class_ready
    BIT 2,A
    JR Z,destroy35_drop_begin
    RES 2,A
    LD (DT35_FLAGS),A
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,destroy35_drop_begin
    CALL exec32_view
    CALL NC,autoload35_clear
    JR NC,destroy35_drop_begin
    LD (DT35_ERROR),A
destroy35_drop_begin:
    LD HL,DT35_REFERENCE
    CALL sv32_clear_owner
    JR NC,destroy49_reference_dropped
    LD (DT35_ERROR),A
destroy49_reference_dropped:
    LD A,(DT49_CLOSE)
    OR A
    JR NZ,destroy49_io_closed
    LD A,(DT35_FLAGS)
    BIT 1,A
    JR NZ,destroy49_io_closed
    LD A,(DT35_ERROR)
    OR A
    JR NZ,destroy49_io_closed
    CALL io49_close_io_invoke
    JR NC,destroy49_io_closed
    LD (DT35_ERROR),A
    CALL io49_capture_exception
destroy49_io_closed:
    CALL destroy35_drop_machine
    JR NC,destroy35_drop_ready
    LD (DT35_ERROR),A
destroy35_drop_ready:
    CALL exception32_cleanup
    JR NC,destroy35_exception_ready
    LD (DT35_ERROR),A
destroy35_exception_ready:
    LD HL,DT35_REFERENCE
    CALL sv32_clear_owner
    JR NC,destroy35_reference_ready
    LD (DT35_ERROR),A
destroy35_reference_ready:
    LD HL,DT35_CLASS
    CALL sv32_clear_owner
    JR NC,destroy35_class_ready
    LD (DT35_ERROR),A
destroy35_class_ready:
    LD A,(DT35_ERROR)
    OR A
    JR NZ,destroy35_restore_error
    LD A,(DT35_FLAGS)
    BIT 1,A
    JR Z,destroy35_restore_ok
    RES 1,A
    LD (DT35_FLAGS),A
    CALL destroy35_module_setup
    JP C,destroy35_failed
    CALL destroy35_new_execution
    JP C,destroy35_failed
    JP destroy35_callback_run
destroy35_restore_ok:
    XOR A
    JR destroy35_restore_parent
destroy35_restore_error:
    LD A,(DT35_ERROR)
    OR A
    JR Z,destroy35_restore_parent
    SCF
destroy35_restore_parent:
    CALL destroy35_restore
    PUSH AF
    LD HL,(V32_ARGUMENT)
    LD DE,(V32_ARGUMENT+2)
    CALL sv32_raw_view
    LD DE,4
    ADD HL,DE
    ; At least the temporary pin remains. No ordinary decrement may enqueue
    ; this object until its callback has completely returned.
    LD B,4
destroy35_unpin:
    LD A,(HL)
    DEC (HL)
    OR A
    JR NZ,destroy35_unpinned
    INC HL
    DJNZ destroy35_unpin
destroy35_unpinned:
    LD HL,(V32_ARGUMENT)
    LD DE,(V32_ARGUMENT+2)
    CALL cv35_after_unpin
    JR NC,destroy35_pin_owner_ready
    POP BC
    PUSH AF
destroy35_pin_owner_ready:
    LD HL,(V32_ARGUMENT)
    LD DE,(V32_ARGUMENT+2)
    CALL sv32_raw_view
    LD DE,4
    ADD HL,DE
    LD A,(HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    JR Z,destroy35_dead
    CALL destroy35_forced
    JR Z,destroy35_live
    CALL object32_release_class
    PUSH HL
    LD DE,17
    ADD HL,DE
    LD B,4
    XOR A
destroy35_unbless:
    LD (HL),A
    INC HL
    DJNZ destroy35_unbless
    POP HL
destroy35_live:
    LD A,(DG35_ACTIVE)
    OR A
    JR Z,destroy35_live_return
    CALL destroy35_forced
    JR NZ,destroy35_live_return
    PUSH HL
    CALL destroy35_resurrection_error
    POP HL
    POP BC
    LD A,MM_E_DEAD_OBJECT
    SCF
    RET
destroy35_live_return:
    POP BC
    PUSH BC
    POP AF
    RET C
    LD A,1
    OR A
    RET
destroy35_dead:
    CALL object32_release_class
    POP BC
    PUSH BC
    POP AF
    RET

destroy35_failed:
    LD (DT35_ERROR),A
    JP destroy35_callback_done

destroy35_no_snapshot:
    PUSH AF
    LD HL,(V32_ARGUMENT)
    LD DE,(V32_ARGUMENT+2)
    CALL sv32_raw_view
    LD DE,4
    ADD HL,DE
    JP destroy35_unpin

; The saved machine and release queue continue to own their objects in the
; snapshot. The callback has independent compiler/call/module stacks.
destroy35_setup:
    LD HL,(M32_MODULE_PAGE)
    LD (DT35_PARENT_MODULE),HL
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,destroy35_no_callsite
    CALL exec32_view
    RET C
    LD HL,X32_UNIT_ID
    LD DE,DT35_CALL_UNIT
    LD BC,4
    LDIR
    LD HL,X32_CURRENT
    LD DE,DT35_CALL_OP
    LD BC,4
    LDIR
    JR destroy35_hide_parent

destroy35_no_callsite:
    LD HL,M32_UNIT
    LD DE,DT35_CALL_UNIT
    LD BC,4
    LDIR

destroy35_hide_parent:
    LD A,1
    LD (DT35_FLAGS),A
    LD HL,0
    LD (M32_UNIT),HL
    LD (M32_UNIT+2),HL
    LD (M32_COMPILER),HL
    LD (M32_COMPILER+2),HL
    LD (M32_EXECUTION),HL
    LD (M32_EXECUTION+2),HL
    LD (M32_FRAMES),HL
    LD (M32_FRAMES+2),HL
    LD (M32_MODULE_PAGE),HL
    LD (V32_PENDING),HL
    LD (V32_PENDING+2),HL
    LD (V32_DROPPING),HL
    LD (V32_DROPPING+2),HL
    XOR A
    LD (V32_ACTIVE),A
    LD (V32_DRAIN_ERROR),A
    LD (ST32_ACTIVE),A
    LD (0xE4BA),A
    ; Warning globals remain shared while the destructor runs.
    LD HL,(W41_RUNTIME)
    PUSH HL
    LD HL,(W41_RUNTIME+2)
    PUSH HL
    LD A,(W41_GLOBAL)
    PUSH AF
    LD HL,GS32_TABLE
    LD DE,GS32_TABLE+1
    ; EFD4..EFFF holds machine-wide random/error state.
    LD BC,211
    LD (HL),0
    LDIR
    POP AF
    LD (W41_GLOBAL),A
    POP HL
    LD (W41_RUNTIME+2),HL
    POP HL
    LD (W41_RUNTIME),HL
    CALL exception32_init
    LD HL,1
    LD (EX32_DEPTH),HL
    CALL destroy35_module_setup
    RET C
destroy35_new_execution:
    ; require/BEGIN inside DESTROY uses the ordinary machine save stack.
    ; Its outer counterpart is suspended in the snapshot, not shared here.
    LD BC,16
    CALL vec_new
    RET C
    LD (M32_FRAMES),HL
    LD (M32_FRAMES+2),DE
    LD HL,(DT35_CALL_UNIT)
    LD DE,(DT35_CALL_UNIT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,destroy35_empty_unit
    CALL unit32_retain
    JR destroy35_unit_ready
destroy35_empty_unit:
    CALL unit32_new
destroy35_unit_ready:
    RET C
    LD (M32_UNIT),HL
    LD (M32_UNIT+2),DE
    CALL machine32_execution_new
    RET C
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    RET C
    LD A,1
    LD (X32_NAMED_BOOT),A
    LD (X32_EVALUATING),A
    LD HL,0
    LD (X32_NEXT),HL
    LD (X32_NEXT+2),HL
    LD HL,DT35_CALL_OP
    LD DE,X32_CURRENT
    LD BC,4
    LDIR
    LD HL,(DT35_CALL_OP)
    LD DE,(DT35_CALL_OP+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,destroy35_op_ready
    CALL op32_view
    RET C
    LD DE,X32_OP
    LD BC,32
    LDIR
destroy35_op_ready:
    LD HL,30
    LD (X32_OP),HL
    LD HL,1
    LD (X32_OP+2),HL
    CALL run32_floor
    JP stack32_enter

destroy35_invoke:
    LD A,(DT35_FLAGS)
    SET 2,A
    LD (DT35_FLAGS),A
    LD HL,(DT35_OBJECT)
    LD DE,(DT35_OBJECT+2)
    CALL object32_class
    RET C
    LD (DT35_CLASS_KEY),HL
    LD (DT35_CLASS_KEY+2),DE
    LD A,(DG35_ACTIVE)
    OR A
    JR Z,destroy53_lookup
    LD A,(DT35_TOP)
    OR A
    JR Z,destroy53_lookup
    CALL destroy53_match
    RET C
    OR A
    JR NZ,destroy53_lookup
    LD A,(DT35_FLAGS)
    RES 2,A
    LD (DT35_FLAGS),A
    XOR A
    RET
destroy53_lookup:
    CALL destroy53_forget
    RET C
    LD HL,(DT35_CLASS_KEY)
    LD DE,(DT35_CLASS_KEY+2)
    CALL unicode51_key_pv
    RET C
    LD (DT35_CLASS),HL
    LD (DT35_CLASS+2),DE
    CALL sv32_retain
    RET C
    LD (OB32_NAME),HL
    LD (OB32_NAME+2),DE
    LD HL,destroy35_method
    LD DE,S32_BYTES
    LD BC,7
    LDIR
    LD HL,7
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (OB32_TEXT),HL
    LD (OB32_TEXT+2),DE
    LD HL,(DT35_OBJECT)
    LD DE,(DT35_OBJECT+2)
    CALL sv32_make_rv
    RET C
    LD (DT35_REFERENCE),HL
    LD (DT35_REFERENCE+2),DE
    CALL sv32_view
    INC HL
    SET 7,(HL)
    CALL run32_mark
    RET C
    LD HL,(DT35_REFERENCE)
    LD DE,(DT35_REFERENCE+2)
    CALL run32_push_borrowed
    RET C
    CALL run32_mark_top
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_CALL_BEGIN
    LD BC,4
    LDIR
    LD A,2
    CALL autoload35_method_mode
    RET C
    PUSH AF
    LD A,(DT35_FLAGS)
    RES 2,A
    LD (DT35_FLAGS),A
    POP AF
    OR A
    JR Z,destroy53_missing
    CALL run32_cleanup
    RET C
    CALL machine32_resume
    RET C
    CP 5
    RET NZ
    JP module32_drive

 ; Reuse only a negative result during top-level global cleanup. No Perl
; code may run between this result and its reuse: machine32_resume clears
; it before every callback, and nested destruction never consults it.
destroy53_missing:
    LD A,(DG35_ACTIVE)
    OR A
    RET Z
    LD A,(DT35_TOP)
    OR A
    JR Z,destroy53_missing_done
    LD HL,(DT35_CLASS_KEY)
    LD DE,(DT35_CLASS_KEY+2)
    CALL buf_retain
    RET C
    LD HL,(DT35_CLASS_KEY)
    LD DE,(DT35_CLASS_KEY+2)
    LD (DG53_MISSING_CLASS),HL
    LD (DG53_MISSING_CLASS+2),DE
destroy53_missing_done:
    XOR A
    RET

destroy53_forget:
    LD HL,(DG53_MISSING_CLASS)
    LD DE,(DG53_MISSING_CLASS+2)
    LD BC,0
    LD (DG53_MISSING_CLASS),BC
    LD (DG53_MISSING_CLASS+2),BC
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP buf_release
; Compare bytes and character attributes, not newly allocated BUF identities.
destroy53_match:
    LD HL,(DG53_MISSING_CLASS)
    LD DE,(DG53_MISSING_CLASS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,destroy53_different
    CALL buf_length
    RET C
    LD (BF_COUNT),HL
    LD (BF_COUNT+2),DE
    LD A,(BF_CACHE+20)
    AND V51_UTF8
    PUSH AF
    LD HL,(DT35_CLASS_KEY)
    LD DE,(DT35_CLASS_KEY+2)
    CALL buf_length
    POP BC
    RET C
    LD A,(BF_CACHE+20)
    AND V51_UTF8
    CP B
    JR NZ,destroy53_different
    LD BC,(BF_COUNT)
    OR A
    SBC HL,BC
    JR NZ,destroy53_different
    EX DE,HL
    LD BC,(BF_COUNT+2)
    SBC HL,BC
    JR NZ,destroy53_different
    LD HL,DG53_MISSING_CLASS
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,DT35_CLASS_KEY
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_SRC_POS),HL
    LD (BF_SRC_POS+2),HL
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    JP buf_compare
destroy53_different:
    LD A,1
    OR A
    RET

; A callback's controller shares the source catalogue and transfers the
; phase-queue owner, but has independent require frames and working fields.
destroy35_module_setup:
    LD HL,(DT35_PARENT_MODULE)
    LD A,H
    OR L
    RET Z
    CALL exec32_map
    LD HL,(ML32_CATALOG)
    LD DE,(ML32_CATALOG+2)
    PUSH DE
    PUSH HL
    CALL mm_page_alloc
    JR C,destroy35_module_alloc_failed
    LD (M32_MODULE_PAGE),HL
    CALL exec32_map
    CALL context32_clear_page
    POP HL
    POP DE
    CALL sv32_retain
    RET C
    LD (ML32_CATALOG),HL
    LD (ML32_CATALOG+2),DE
    LD HL,(DT35_PARENT_MODULE)
    CALL exec32_map
    LD HL,(PH32_QUEUE)
    LD DE,(PH32_QUEUE+2)
    LD BC,0
    LD (PH32_QUEUE),BC
    LD (PH32_QUEUE+2),BC
    PUSH DE
    PUSH HL
    CALL module32_map
    POP HL
    POP DE
    LD (PH32_QUEUE),HL
    LD (PH32_QUEUE+2),DE
    XOR A
    RET
destroy35_module_alloc_failed:
    POP HL
    POP DE
    RET

destroy35_drop_machine:
    LD HL,M32_UNIT
    CALL machine32_drop_roots
    RET C
    LD HL,(M32_FRAMES)
    LD DE,(M32_FRAMES+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,destroy35_module_finish
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,destroy35_frames_done
    CALL machine32_restore
    RET C
    JR destroy35_drop_machine
destroy35_frames_done:
    LD HL,(M32_FRAMES)
    LD DE,(M32_FRAMES+2)
    CALL vec_delete
    RET C
    LD HL,0
    LD (M32_FRAMES),HL
    LD (M32_FRAMES+2),HL

destroy35_module_finish:
    LD HL,(M32_MODULE_PAGE)
    LD A,H
    OR L
    RET Z
    CALL exec32_map
    LD HL,(DT35_PARENT_MODULE)
    LD A,H
    OR L
    JR Z,destroy35_module_adopt
    LD HL,(PH32_QUEUE)
    LD DE,(PH32_QUEUE+2)
    LD BC,0
    LD (PH32_QUEUE),BC
    LD (PH32_QUEUE+2),BC
    PUSH DE
    PUSH HL
    LD HL,(DT35_PARENT_MODULE)
    CALL exec32_map
    POP HL
    POP DE
    LD (PH32_QUEUE),HL
    LD (PH32_QUEUE+2),DE
    JP module32_close

destroy35_module_adopt:
    ; A first require/phase registration created the controller in callback.
    ; Publish it into the saved outer roots instead of discarding its queue.
    LD HL,(DT35_ROOT)
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,(M32_MODULE_PAGE)
    LD (0xD7BE),HL
    LD (DT35_PARENT_MODULE),HL
    LD HL,0
    LD (M32_MODULE_PAGE),HL
    XOR A
    RET

destroy35_method:
    DB "DESTROY"

; Keep error reporting separate from reclaiming the released value.
destroy35_release_and_queue:
    CALL destroy35_release
    JR C,destroy35_release_error
    OR A
    RET NZ
    JP sv32_queue
destroy35_release_error:
    PUSH AF
    PUSH HL
    LD DE,-3
    ADD HL,DE
    LD A,(HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    POP HL
    CALL Z,sv32_queue
    POP BC
    RET C
    PUSH BC
    POP AF
    ; The parent container must finish consuming its remaining children.
    ; Propagate the first callback failure when the outer release queue drains.
    LD B,A
    LD A,(V32_ACTIVE)
    OR A
    LD A,B
    JR Z,destroy35_release_return_error
    LD A,(V32_DRAIN_ERROR)
    OR A
    JR NZ,destroy35_release_deferred
    LD A,B
    LD (V32_DRAIN_ERROR),A
destroy35_release_deferred:
    XOR A
    RET
destroy35_release_return_error:
    SCF
    RET

; Reblessing during DESTROY invokes the destructor of the new class too.
; Compare class bytes, not fresh PV IDs (main's display PV may be rebuilt).
destroy35_reblessed:
    LD HL,(DT35_CLASS)
    LD DE,(DT35_CLASS+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD A,(DT35_ERROR)
    OR A
    RET NZ
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL exec32_view
    RET C
    ; Successful method dispatch cleared its owners before entering Perl.
    ; The callback may have reused this synchronous workspace for file I/O.
    LD A,(DT35_FLAGS)
    BIT 2,A
    CALL NZ,mro34_clear
    RET C
    CALL mro34_init
    LD HL,(DT35_OBJECT)
    LD DE,(DT35_OBJECT+2)
    CALL object32_class
    RET C
    CALL unicode51_key_pv
    RET C
    LD (MR34_METHOD),HL
    LD (MR34_METHOD+2),DE
    LD HL,(DT35_CLASS)
    LD DE,(DT35_CLASS+2)
    CALL universal34_equal
    PUSH AF
    LD HL,MR34_METHOD
    CALL sv32_clear_owner
    POP AF
    RET C
    OR A
    RET NZ
    LD A,(DT35_FLAGS)
    OR 2
    LD (DT35_FLAGS),A
    RET

; Global cleanup calls destructors while the package/CODE roots still live.
; It unblesses the processed objects; later ownership-only close reclaims
; their containers without executing DESTROY a second time.
DG35_ACTIVE EQU 0xEE80
DG35_SCAN EQU 0xEE84
DG35_NEEDED EQU 0xEE88
MM_E_DEAD_OBJECT EQU 48
DG35_TARGET EQU 0xEE8C
DG35_PASS EQU 0xEE90
DG53_MISSING_CLASS EQU 0xEE94

destroy35_finish:
    OR A
    CALL Z,status59_init
    CALL phase32_finish
    PUSH AF
    CALL destroy35_global
    POP BC
    JR C,destroy59_result
    PUSH BC
    POP AF
destroy59_result:
    OR A
    JR Z,destroy59_status
    CP MM_E_EXIT
    SCF
    RET NZ
destroy59_status:
    LD A,(ST59_STATUS)
    OR A
    RET Z
    SCF
    RET

destroy35_global:
    LD A,6
    LD (GP59_PHASE),A
    LD A,(DG35_NEEDED)
    OR A
    RET Z
    LD A,(DG35_ACTIVE)
    OR A
    RET NZ
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD A,1
    LD (DG35_ACTIVE),A
    XOR A
    LD (DG35_PASS),A
    LD HL,0
    LD (DG35_TARGET),HL
    LD (DG35_TARGET+2),HL
    LD (DG53_MISSING_CLASS),HL
    LD (DG53_MISSING_CLASS+2),HL
destroy35_global_restart:
    PUSH IX
    LD IX,V32_NAMESPACE
    CALL id_namespace_scan_begin
    POP IX
    JP C,destroy35_global_error
    LD (DG35_SCAN),HL
    LD (DG35_SCAN+2),DE

destroy35_global_next:
    LD HL,(DG35_SCAN)
    LD DE,(DG35_SCAN+2)
    PUSH IX
    LD IX,V32_NAMESPACE
    CALL id_directory_next
    POP IX
    JR NC,destroy54_global_found
    CP MM_E_ABSENT
    JP Z,destroy35_global_pass_done
    JP destroy35_global_error
destroy54_global_found:
    LD (DG35_SCAN),HL
    LD (DG35_SCAN+2),DE
    CALL sv32_raw_view
    JR NC,destroy35_global_value
    CP MM_E_ABSENT
    JR NZ,destroy35_global_error
    JR destroy35_global_advance

destroy35_global_value:
    LD A,(DG35_PASS)
    OR A
    JP Z,destroy35_global_reference
    LD DE,4
    ADD HL,DE
    LD A,(HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    JR Z,destroy35_global_advance
    LD DE,17
    ADD HL,DE
    LD A,(HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    JR Z,destroy35_global_advance
    LD HL,DG35_SCAN
    LD DE,V32_ARGUMENT
    LD BC,4
    LDIR
    LD HL,DG35_SCAN
    LD DE,DG35_TARGET
    LD BC,4
    LDIR
    CALL destroy53_final_without_callback
    JR C,destroy35_global_error
    OR A
    JR NZ,destroy35_global_advance
    LD HL,(DG35_SCAN)
    LD DE,(DG35_SCAN+2)
    CALL sv32_retain
    JR C,destroy35_global_error
    ; The method probe releases temporary values and changes V32_ARGUMENT.
    ; The final curse must still receive the object selected by this scan.
    LD (V32_ARGUMENT),HL
    LD (V32_ARGUMENT+2),DE
    CALL destroy35_pinned
    JR C,destroy35_global_error

destroy35_global_advance:
    LD HL,DG35_SCAN
    CALL source32_increment
    JR C,destroy35_global_pass_done
    JP destroy35_global_next

destroy35_global_pass_done:
    LD A,(DG35_PASS)
    OR A
    JR NZ,destroy35_global_done
    INC A
    LD (DG35_PASS),A
    JP destroy35_global_restart

; Perl's first shutdown pass severs strong RVs to objects. Only objects
; still reachable through other kinds of owners need the final curse pass.
destroy35_global_reference:
    LD A,(HL)
    CP V32_RV
    JP NZ,destroy35_global_advance
    CALL sv32_payload_id
    LD A,H
    OR L
    OR D
    OR E
    JP Z,destroy35_global_advance
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD A,(HL)
    CP V32_GV
    JR Z,destroy49_global_handle
    POP HL
    POP DE
    PUSH DE
    PUSH HL
    CALL object32_class
    LD A,H
    OR L
    OR D
    OR E
    JR destroy49_global_reference_ready
destroy49_global_handle:
    LD A,1
    OR A
destroy49_global_reference_ready:
    POP HL
    POP DE
    JP Z,destroy35_global_advance
    CALL weak57_global_reference
    JP C,destroy35_global_error
    OR A
    JP NZ,destroy35_global_advance
    CALL destroy54_before_reference_release
    JP C,destroy35_global_error
    PUSH DE
    PUSH HL
    LD HL,(DG35_SCAN)
    LD DE,(DG35_SCAN+2)
    CALL sv32_raw_view
    LD (HL),0
    LD DE,8
    ADD HL,DE
    XOR A
    LD B,4
destroy35_global_clear_ref:
    LD (HL),A
    INC HL
    DJNZ destroy35_global_clear_ref
    POP HL
    POP DE
    CALL sv32_release
    JP C,destroy35_global_error
    JP destroy35_global_advance

destroy35_global_done:
    XOR A
    LD (DG35_ACTIVE),A
    LD (DG35_NEEDED),A
    LD HL,0
    LD (DG35_TARGET),HL
    LD (DG35_TARGET+2),HL
    JP destroy53_forget

destroy35_global_error:
    PUSH AF
    CALL destroy53_forget
    POP AF
    LD B,A
    XOR A
    LD (DG35_ACTIVE),A
    LD A,B
    SCF
    RET

destroy35_forced:
    PUSH HL
    LD A,(DG35_ACTIVE)
    OR A
    JR Z,destroy35_forced_done
    LD HL,V32_ARGUMENT
    LD DE,DG35_TARGET
    LD B,4

destroy35_forced_compare:
    LD A,(DE)
    CP (HL)
    JR NZ,destroy35_forced_no
    INC HL
    INC DE
    DJNZ destroy35_forced_compare
    LD A,1
    OR A
    JR destroy35_forced_done

destroy35_forced_no:
    XOR A

destroy35_forced_done:
    POP HL
    RET

; This fatal shutdown condition is not an exception thrown by DESTROY.
; Stream the diagnostic through the ordinary stderr device, outside its eval.
destroy35_resurrection_error:
    LD HL,destroy35_resurrection_prefix
    CALL destroy35_stderr_text
    LD HL,(V32_ARGUMENT)
    LD DE,(V32_ARGUMENT+2)
    CALL object32_class
    LD A,0xF1
    LD (S32_PORT),A
    CALL scalar32_print_buffer
    LD HL,destroy35_resurrection_suffix
    JP destroy35_stderr_text

destroy35_stderr_text:
    LD A,(HL)
    OR A
    RET Z
    OUT (0xF1),A
    INC HL
    JR destroy35_stderr_text

destroy35_resurrection_prefix:
    DB "DESTROY created new reference to dead object '",0
destroy35_resurrection_suffix:
    DB "' during global destruction.",10,0

; Only the final, direct global-object pass may use this path. There is no
; suspended release caller and no active destructor snapshot. A negative
; method/AUTOLOAD result is reusable only until the next Perl execution.
; No CV bookkeeping or close-warning callback may be skipped.
destroy53_final_without_callback:
    LD HL,(DT35_ROOT)
    LD A,H
    OR L
    JR NZ,destroy53_final_fallback
    LD HL,(DG35_SCAN)
    LD DE,(DG35_SCAN+2)
    CALL sv32_raw_view
    RET C
    LD A,(HL)
    CP V32_CV
    JR Z,destroy53_final_fallback
    LD DE,24
    ADD HL,DE
    CALL named32_read_id
    LD (DT35_CLASS_KEY),HL
    LD (DT35_CLASS_KEY+2),DE
    CALL destroy53_match
    RET C
    OR A
    JR Z,destroy54_final_known_missing
    ; Resolve before allocating a suspended-machine snapshot. The final
    ; pass has no active Perl caller; window C's reserved page is available
    ; for synchronous lookup. A real method still uses the full callback.
    CALL destroy54_probe_methods
    RET C
    OR A
    JR Z,destroy53_final_fallback
destroy54_final_known_missing:
    LD HL,(DG35_SCAN)
    LD DE,(DG35_SCAN+2)
    CALL sv32_raw_view
    RET C
    LD A,(HL)
    CP V32_IO
    JR NZ,destroy53_final_class
    LD HL,DG35_SCAN
    LD DE,I46_IO
    LD BC,4
    LDIR
    CALL io49_close_state
    RET C
    OR A
    JR Z,destroy53_final_class
    ; HL points at layer byte 33; a write error can invoke warnings.
    INC HL
    LD A,(HL)
    LD DE,-26
    ADD HL,DE
    OR A
    JR Z,destroy53_final_close
    BIT 1,(HL)
    JR NZ,destroy53_final_fallback
 destroy53_final_close:
    LD (HL),0
 destroy53_final_class:
    LD HL,DG35_SCAN
    LD DE,V32_ARGUMENT
    LD BC,4
    LDIR
    LD HL,(DG35_SCAN)
    LD DE,(DG35_SCAN+2)
    CALL sv32_raw_view
    RET C
    LD DE,7
    ADD HL,DE
    CALL object32_release_class
    RET C
    LD DE,17
    ADD HL,DE
    XOR A
    LD (HL),A
    INC HL
    LD (HL),A
    INC HL
    LD (HL),A
    INC HL
    LD (HL),A
    LD A,1
    OR A
    RET
 destroy53_final_fallback:
    XOR A
    RET

; A=1 only after both DESTROY and AUTOLOAD are known to have no body.
; No user code runs here. The ordinary resolver includes @ISA, UNIVERSAL,
; aliases and Unicode class identity. All its owners are released before
; restoring window C. Lookup errors propagate after releasing temporaries.
destroy54_probe_methods:
    CALL exec32_mapping
    PUSH HL
    LD HL,12
    CALL exec32_map
    LD HL,MR34_ORDER
    LD DE,MR34_ORDER+1
    LD BC,95
    LD (HL),0
    LDIR
    LD HL,M32_GLOBAL
    LD DE,X32_GLOBAL_ID
    LD BC,4
    LDIR
    ; No allocation is needed to prove that a flat registry has no method
    ; candidates at all. This also permits cleanup after ID exhaustion.
    CALL destroy54_global_candidates
    JR C,destroy54_probe_return
    OR A
    JR Z,destroy54_probe_missing
    LD HL,destroy35_method
    LD BC,7
    CALL destroy54_probe_one
    JR C,destroy54_probe_return
    OR A
    JR NZ,destroy54_probe_fallback
    LD HL,destroy54_autoload_text
    LD BC,8
    CALL destroy54_probe_one
    JR C,destroy54_probe_return
    OR A
    JR NZ,destroy54_probe_fallback
destroy54_probe_missing:
    CALL destroy53_forget
    JR C,destroy54_probe_return
    LD HL,(DT35_CLASS_KEY)
    LD DE,(DT35_CLASS_KEY+2)
    CALL buf_retain
    JR C,destroy54_probe_return
    LD HL,(DT35_CLASS_KEY)
    LD DE,(DT35_CLASS_KEY+2)
    LD (DG53_MISSING_CLASS),HL
    LD (DG53_MISSING_CLASS+2),DE
    LD A,1
    OR A
    JR destroy54_probe_return
destroy54_probe_fallback:
    XOR A
destroy54_probe_return:
    PUSH AF
    POP BC
    POP HL
    CALL exec32_map
    PUSH BC
    POP AF
    RET
destroy54_probe_one:
    PUSH BC
    LD DE,S32_BYTES
    LDIR
    POP HL
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    JR C,destroy54_probe_clear
    LD (MR34_METHOD),HL
    LD (MR34_METHOD+2),DE
    LD HL,(DT35_CLASS_KEY)
    LD DE,(DT35_CLASS_KEY+2)
    CALL unicode51_key_pv
    JR C,destroy54_probe_clear
    LD (MR34_CLASS),HL
    LD (MR34_CLASS+2),DE
    CALL mro34_resolve
    JR C,destroy54_probe_clear
    CALL autoload35_body
    JR C,destroy54_probe_clear
    LD A,H
    OR L
    OR D
    OR E
destroy54_probe_clear:
    PUSH AF
    CALL mro34_clear
    POP BC
    RET C
    PUSH BC
    POP AF
    RET
destroy54_autoload_text:
    DB "AUTOLOAD"

; The first global pass can drop an object's last RV before the final
; object pass. Apply the same negative lookup only when this release will
; reach zero. Shared objects retain their class for later Perl callbacks.
; DE:HL is preserved, including on failure; the RV still owns it here.
destroy54_before_reference_release:
    PUSH DE
    PUSH HL
    CALL sv32_raw_view
    JR C,destroy54_reference_return
    LD A,(HL)
    CP V32_GV
    JR Z,destroy54_reference_noop
    CP V32_CV
    JR Z,destroy54_reference_noop
    LD DE,4
    ADD HL,DE
    LD A,(HL)
    DEC A
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    JR NZ,destroy54_reference_noop
    POP HL
    POP DE
    PUSH DE
    PUSH HL
    EXX
    LD HL,(DG35_SCAN)
    PUSH HL
    LD HL,(DG35_SCAN+2)
    PUSH HL
    EXX
    LD (DG35_SCAN),HL
    LD (DG35_SCAN+2),DE
    CALL destroy53_final_without_callback
    POP DE
    POP HL
    LD (DG35_SCAN),HL
    LD (DG35_SCAN+2),DE
    JR destroy54_reference_return
destroy54_reference_noop:
    XOR A
destroy54_reference_return:
    POP HL
    POP DE
    RET

; Conservative, allocation-free negative proof over canonical global keys.
; A rebound package can route through arbitrary HASH slots, so bit 4 always
; requires ordinary resolution. Stash mutations otherwise synchronize this
; flat registry (stash-mutation.inc). Any suffix DESTROY/AUTOLOAD/ISA is a
; candidate, even with an empty value or without a component separator.
; A=0 proves absence; A=1 requires full lookup. No borrowed pointer survives
; a mapping call: only IDs and indices remain in reserved C-page scratch.
destroy54_global_candidates:
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    CALL hv32_load
    RET C
    LD A,(H40_FLAGS)
    BIT 4,A
    JP NZ,destroy54_candidate_found
    LD HL,H32_VECTOR
    LD DE,MR34_SCAN
    LD BC,4
    LDIR
    LD HL,(MR34_SCAN)
    LD DE,(MR34_SCAN+2)
    CALL vec_length
    RET C
    LD (MR34_LENGTH),HL
    LD (MR34_LENGTH+2),DE
    LD HL,0
    LD (MR34_INDEX),HL
    LD (MR34_INDEX+2),HL
destroy54_candidate_next:
    LD HL,(MR34_INDEX)
    LD BC,(MR34_LENGTH)
    OR A
    SBC HL,BC
    LD HL,(MR34_INDEX+2)
    LD BC,(MR34_LENGTH+2)
    SBC HL,BC
    JR NC,destroy54_candidates_absent
    LD HL,MR34_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(MR34_SCAN)
    LD DE,(MR34_SCAN+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,G32_RANGE
    LD BC,4
    LDIR
    LD HL,(G32_RANGE)
    LD DE,(G32_RANGE+2)
    CALL buf_length
    RET C
    LD (MR34_RANGE),HL
    LD (MR34_RANGE+2),DE
    LD BC,3
    CALL destroy54_candidate_tail
    JR C,destroy54_candidate_advance
    LD HL,destroy54_isa_text
    LD B,3
    CALL destroy54_candidate_compare
    RET C
    OR A
    JR Z,destroy54_candidate_found
    LD BC,7
    CALL destroy54_candidate_tail
    JR C,destroy54_candidate_advance
    LD HL,destroy35_method
    LD B,7
    CALL destroy54_candidate_compare
    RET C
    OR A
    JR Z,destroy54_candidate_found
    LD BC,8
    CALL destroy54_candidate_tail
    JR C,destroy54_candidate_advance
    LD HL,destroy54_autoload_text
    LD B,8
    CALL destroy54_candidate_compare
    RET C
    OR A
    JR Z,destroy54_candidate_found
destroy54_candidate_advance:
    LD HL,MR34_INDEX
    CALL source32_increment
    RET C
    JR destroy54_candidate_next
destroy54_candidates_absent:
    XOR A
    RET
destroy54_candidate_found:
    LD A,1
    OR A
    RET
destroy54_candidate_tail:
    LD HL,(MR34_RANGE)
    OR A
    SBC HL,BC
    LD (G32_RANGE+4),HL
    LD HL,(MR34_RANGE+2)
    LD BC,0
    SBC HL,BC
    LD (G32_RANGE+6),HL
    RET
destroy54_candidate_compare:
    PUSH BC
    PUSH HL
    CALL glob32_read_byte
    POP HL
    POP BC
    RET C
    CP (HL)
    JR NZ,destroy54_candidate_found
    INC HL
    DJNZ destroy54_candidate_compare
    XOR A
    RET
destroy54_isa_text:
    DB "ISA"
