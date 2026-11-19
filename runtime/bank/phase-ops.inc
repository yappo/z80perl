; Queue entries own one CODE reference; their unit and location are borrowed
; through that CV. The module control page is allocated only on demand.
PH32_QUEUE EQU 0xC300
PH32_KIND EQU 0xC304
PH32_UNIT EQU 0xC308
PH32_INDEX EQU 0xC30C
PH32_LENGTH EQU 0xC310
PH32_ROW EQU 0xC320
M32_LIFECYCLE EQU 0xE7F5
X32_PHASE_VALUE EQU 0xC840
X32_PHASE_KIND EQU 0xC844

run32_phase:
    CALL run32_pop_left
    RET C
    LD A,(X32_OP+16)
    CP 1
    JP Z,phase32_begin
    CP 4
    JR NZ,phase32_register
    LD A,(M32_LIFECYCLE)
    AND 2
    RET NZ
    LD A,4
phase32_register:
    PUSH AF
    CALL exec32_mapping
    POP BC
    PUSH HL
    PUSH BC
    CALL module32_ensure
    POP BC
    JP C,phase32_mapping_return
    LD A,B
    LD (PH32_KIND),A
    LD HL,PH32_ROW
    LD DE,PH32_ROW+1
    LD BC,15
    LD (HL),0
    LDIR
    POP HL
    PUSH HL
    CALL exec32_map
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    PUSH DE
    PUSH HL
    LD HL,(X32_UNIT_ID)
    LD DE,(X32_UNIT_ID+2)
    PUSH DE
    PUSH HL
    CALL module32_map
    POP HL
    POP DE
    LD (PH32_ROW+4),HL
    LD (PH32_ROW+6),DE
    POP HL
    POP DE
    LD (PH32_ROW),HL
    LD (PH32_ROW+2),DE
    LD A,(PH32_KIND)
    LD (PH32_ROW+8),A
    LD HL,(PH32_QUEUE)
    LD DE,(PH32_QUEUE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,phase32_queue_ready
    LD BC,16
    CALL vec_new
    JP C,phase32_mapping_return
    LD (PH32_QUEUE),HL
    LD (PH32_QUEUE+2),DE
phase32_queue_ready:
    PUSH DE
    PUSH HL
    LD HL,PH32_ROW
    LD DE,VC_ITEM
    LD BC,16
    LDIR
    POP HL
    POP DE
    CALL vec_append
    JP C,phase32_mapping_return
    POP HL
    CALL exec32_map
    LD HL,0
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),HL
    XOR A
    RET
phase32_begin:
    LD A,1
    LD (X32_PHASE_KIND),A
    LD HL,X32_LEFT
    LD DE,X32_PHASE_VALUE
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),HL
    JP phase32_call

; Current execution owns PHASE_VALUE. Its eventual call frame uses existing
; scalar owners and an ordinary empty argument list, in void context.
phase32_call:
    CALL run32_mark
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_CALL_BEGIN
    LD BC,4
    LDIR
    LD A,1
    LD (X32_OP+2),A
    LD HL,(X32_PHASE_VALUE)
    LD DE,(X32_PHASE_VALUE+2)
    JP run32_call_value

; A=kind; DE:HL=unit filter for UNITCHECK. Return owned RV or zero.
; No CPU pointer into the selected C page escapes this synchronous helper.
phase32_take:
    PUSH AF
    PUSH DE
    PUSH HL
    CALL exec32_mapping
    LD B,H
    LD C,L
    POP HL
    POP DE
    POP AF
    PUSH BC
    PUSH AF
    PUSH DE
    PUSH HL
    LD HL,(M32_MODULE_PAGE)
    LD A,H
    OR L
    JR NZ,phase32_take_page
    POP HL
    POP DE
    POP AF
    POP BC
    LD HL,0
    LD DE,0
    XOR A
    RET
phase32_take_page:
    CALL exec32_map
    POP HL
    POP DE
    POP AF
    LD (PH32_UNIT),HL
    LD (PH32_UNIT+2),DE
    LD (PH32_KIND),A
    LD HL,(PH32_QUEUE)
    LD DE,(PH32_QUEUE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,phase32_take_none
    CALL vec_length
    JP C,phase32_mapping_return
    LD (PH32_LENGTH),HL
    LD (PH32_LENGTH+2),DE
    LD (PH32_INDEX),HL
    LD (PH32_INDEX+2),DE
    LD A,(PH32_KIND)
    CP 4
    JR NZ,phase32_take_next
    LD HL,0
    LD (PH32_INDEX),HL
    LD (PH32_INDEX+2),HL
phase32_take_next:
    LD A,(PH32_KIND)
    CP 4
    JR Z,phase32_take_forward
    LD HL,(PH32_INDEX)
    LD DE,(PH32_INDEX+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,phase32_take_none
    LD A,H
    OR L
    DEC HL
    JR NZ,phase32_take_decremented
    DEC DE
phase32_take_decremented:
    LD (PH32_INDEX),HL
    LD (PH32_INDEX+2),DE
    JR phase32_take_read
phase32_take_forward:
    LD HL,(PH32_INDEX)
    LD DE,(PH32_INDEX+2)
    LD BC,(PH32_LENGTH)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(PH32_LENGTH+2)
    SBC HL,BC
    JR NC,phase32_take_none
phase32_take_read:
    LD HL,PH32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(PH32_QUEUE)
    LD DE,(PH32_QUEUE+2)
    CALL vec_read
    JP C,phase32_mapping_return
    LD HL,VC_ITEM
    LD DE,PH32_ROW
    LD BC,16
    LDIR
    LD A,(PH32_KIND)
    LD B,A
    LD A,(PH32_ROW+8)
    CP B
    JR NZ,phase32_take_skip
    CP 2
    JR NZ,phase32_take_found
    LD HL,(PH32_UNIT)
    LD DE,(PH32_UNIT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,phase32_take_found
    LD HL,PH32_UNIT
    LD DE,PH32_ROW+4
    LD B,4
phase32_take_compare:
    LD A,(DE)
    CP (HL)
    JR NZ,phase32_take_skip
    INC DE
    INC HL
    DJNZ phase32_take_compare
phase32_take_found:
    LD HL,VC_ITEM
    LD DE,VC_ITEM+1
    LD BC,15
    LD (HL),0
    LDIR
    LD HL,(PH32_QUEUE)
    LD DE,(PH32_QUEUE+2)
    CALL vec_write
    JP C,phase32_mapping_return
    LD HL,(PH32_INDEX)
    LD DE,(PH32_INDEX+2)
    INC HL
    LD A,H
    OR L
    JR NZ,phase32_take_length_ready
    INC DE
phase32_take_length_ready:
    LD BC,(PH32_LENGTH)
    OR A
    SBC HL,BC
    JR NZ,phase32_take_return_value
    EX DE,HL
    LD BC,(PH32_LENGTH+2)
    SBC HL,BC
    JR NZ,phase32_take_return_value
    LD HL,PH32_INDEX
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(PH32_QUEUE)
    LD DE,(PH32_QUEUE+2)
    CALL vec_resize
    JP C,phase32_mapping_return
phase32_take_return_value:
    LD HL,(PH32_ROW)
    LD DE,(PH32_ROW+2)
    JR phase32_take_result
phase32_take_skip:
    LD A,(PH32_KIND)
    CP 4
    JR NZ,phase32_take_next
    LD HL,PH32_INDEX
    CALL call32_increment
    JR phase32_take_next
phase32_take_none:
    LD HL,0
    LD DE,0
phase32_take_result:
    POP BC
    PUSH DE
    PUSH HL
    LD H,B
    LD L,C
    CALL exec32_map
    POP HL
    POP DE
    XOR A
    RET

; Called on parser acceptance. UNITCHECK is per unit; CHECK and INIT are
; initial-main-only. Re-entering the accepted parser drains one CV at a time.
phase32_compile_done:
    LD A,(CC32_PHASE_STAGE)
    OR A
    JR NZ,phase32_compile_stage
    LD A,(CC32_MODULE)
    OR A
    JR NZ,phase32_compile_unit
    LD A,(M32_LIFECYCLE)
    OR 2
    LD (M32_LIFECYCLE),A
phase32_compile_unit:
    LD A,2
    LD (CC32_PHASE_STAGE),A
phase32_compile_stage:
    CALL phase59_compile_queue
    CP 5
    JR NC,phase32_compile_finished
    LD (CC32_PHASE_KIND),A
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL phase32_take
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,phase32_compile_advance
    LD (CC32_PHASE_VALUE),HL
    LD (CC32_PHASE_VALUE+2),DE
    LD A,2
    LD (CC32_PHASE_EVENT),A
    LD HL,1
    LD (CC32_REQUEST),HL
    LD HL,0
    LD (CC32_REQUEST+2),HL
    LD A,5
    OR A
    RET
phase32_compile_advance:
    LD A,(CC32_MODULE)
    OR A
    JR NZ,phase32_compile_finished
    LD A,(M32_LIFECYCLE)
    AND 1
    JR NZ,phase32_compile_finished
    LD HL,CC32_PHASE_STAGE
    INC (HL)
    LD A,(HL)
    JR phase32_compile_stage
phase32_compile_finished:
    LD A,5
    LD (CC32_PHASE_STAGE),A
    LD A,3
    OR A
    RET

; Compiler remains owned while its queued CV runs through the same driver
; as use/BEGIN. Only the reference changes owners across the C window.
phase32_drive:
    LD A,(CC32_PHASE_KIND)
    PUSH AF
    LD HL,(CC32_PHASE_VALUE)
    LD DE,(CC32_PHASE_VALUE+2)
    PUSH DE
    PUSH HL
    CALL machine32_execution_new
    JR C,phase32_drive_failed
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
phase32_drive_failed:
    POP HL
    POP DE
    POP BC
    RET C
    LD (X32_PHASE_VALUE),HL
    LD (X32_PHASE_VALUE+2),DE
    LD A,B
    LD (X32_PHASE_KIND),A
    LD HL,0
    LD (X32_NEXT),HL
    LD (X32_NEXT+2),HL
    LD (X32_CURRENT),HL
    LD (X32_CURRENT+2),HL
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    CALL compile32_view
    RET C
    LD HL,0
    LD (CC32_PHASE_VALUE),HL
    LD (CC32_PHASE_VALUE+2),HL
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    RET C
    CALL phase32_call
    RET C
    CALL run32_cleanup
    RET C
    JP machine32_resume

phase32_execution_done:
    LD HL,X32_PHASE_VALUE
    CALL sv32_clear_owner
    RET C
    XOR A
    LD (X32_PHASE_KIND),A
    RET

; Called with module page mapped. Drop every queued CV before deleting the
; catalogue and page. Executed entries are already zero.
phase32_close:
    LD HL,PH32_PENDING
    CALL sv32_clear_owner
    RET C
    LD HL,(PH32_QUEUE)
    LD DE,(PH32_QUEUE+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL vec_length
    RET C
    LD (PH32_INDEX),HL
    LD (PH32_INDEX+2),DE
phase32_close_next:
    LD HL,(PH32_INDEX)
    LD DE,(PH32_INDEX+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,phase32_close_vector
    LD A,H
    OR L
    DEC HL
    JR NZ,phase32_close_low
    DEC DE
phase32_close_low:
    LD (PH32_INDEX),HL
    LD (PH32_INDEX+2),DE
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(PH32_QUEUE)
    LD DE,(PH32_QUEUE+2)
    CALL vec_read
    RET C
    LD HL,(VC_ITEM)
    LD DE,(VC_ITEM+2)
    CALL sv32_release
    RET C
    JR phase32_close_next
phase32_close_vector:
    LD HL,(PH32_QUEUE)
    LD DE,(PH32_QUEUE+2)
    CALL vec_delete
    RET C
    LD HL,0
    LD (PH32_QUEUE),HL
    LD (PH32_QUEUE+2),HL
    RET

phase32_main_started:
    CALL exec32_mapping
    PUSH HL
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    JP C,phase32_mapping_return
    LD A,(X32_MODULE)
    OR A
    JR NZ,phase32_started_done
    LD A,(M32_LIFECYCLE)
    OR 1
    LD (M32_LIFECYCLE),A
    LD A,4
    CALL phase59_set
phase32_started_done:
    XOR A
    JP phase32_mapping_return

phase32_mapping_return:
    PUSH AF
    POP BC
    POP HL
    CALL exec32_map
    PUSH BC
    POP AF
    RET

phase32_statement:
    LD A,(X32_PHASE_KIND)
    OR A
    JP Z,run32_statement
    LD HL,X32_FLOOR
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    JP stack32_truncate

PH32_STOP EQU 0xC31A
PH32_FINISH_KIND EQU 0xC319
PH32_EXIT EQU 0xC318
PH32_PENDING EQU 0xC31C
; A=program result. This is an explicit language shutdown, never called by
; host stop/pause/budget exhaustion or by the ownership-only machine_close.
phase32_finish:
    CP MM_E_EXIT
    JR Z,phase32_finish_allowed
    OR A
    JR Z,phase32_finish_allowed
    PUSH AF
    CALL exception32_language_error
    POP BC
    LD A,B
    JR Z,phase32_finish_allowed
    SCF
    RET
phase32_finish_allowed:
    PUSH AF
    CALL exec32_mapping
    POP BC
    PUSH HL
    LD HL,(M32_MODULE_PAGE)
    LD A,H
    OR L
    JR NZ,phase32_finish_page
    POP HL
    LD A,B
    OR A
    RET Z
    SCF
    RET
phase32_finish_page:
    CALL exec32_map
    LD A,B
    LD (PH32_EXIT),A
    XOR A
    LD (PH32_STOP),A
    LD A,(PH32_EXIT)
    LD B,5
    OR A
    JR Z,phase32_finish_kind
    LD A,(M32_LIFECYCLE)
    AND 1
    JR NZ,phase32_finish_kind
    LD B,2
phase32_finish_kind:
    LD A,B
    LD (PH32_FINISH_KIND),A
phase32_finish_next:
    LD A,(PH32_FINISH_KIND)
    CALL phase59_finish_queue
    LD HL,0
    LD DE,0
    CALL phase32_take
    JP C,phase32_mapping_return
    LD A,H
    OR L
    OR D
    OR E
    JR Z,phase32_finish_advance
    LD (PH32_PENDING),HL
    LD (PH32_PENDING+2),DE
    CALL sv32_view
    JP C,phase32_mapping_return
    CALL sv32_payload_id
    CALL sv32_view
    JP C,phase32_mapping_return
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    PUSH DE
    PUSH HL
    CALL machine32_enter
    POP HL
    POP DE
    JP C,phase32_mapping_return
    CALL unit32_retain
    JR C,phase32_finish_restore
    LD (M32_UNIT),HL
    LD (M32_UNIT+2),DE
    CALL machine32_execution_new
    JR C,phase32_finish_restore
    CALL module32_map
    LD HL,(PH32_PENDING)
    LD DE,(PH32_PENDING+2)
    PUSH DE
    PUSH HL
    LD HL,0
    LD (PH32_PENDING),HL
    LD (PH32_PENDING+2),HL
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    POP HL
    POP DE
    LD (X32_PHASE_VALUE),HL
    LD (X32_PHASE_VALUE+2),DE
    CALL module32_map
    LD A,(PH32_FINISH_KIND)
    PUSH AF
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    POP AF
    LD (X32_PHASE_KIND),A
    ; This execution only invokes an existing phase CV. Republishing the
    ; unit here would replace live named CVs (and their captured variables).
    LD A,1
    LD (X32_NAMED_BOOT),A
    LD HL,0
    LD (X32_NEXT),HL
    LD (X32_NEXT+2),HL
    CALL phase32_call
    JR C,phase32_finish_restore
    CALL run32_cleanup
    JR C,phase32_finish_restore
    CALL machine32_resume
    JR C,phase32_finish_restore
    CP 5
    JR NZ,phase32_finish_success
    CALL module32_drive
phase32_finish_restore:
    JR NC,phase32_finish_success
    LD (M32_ERROR),A
    CALL machine32_diagnostic
    CALL module32_map
    LD A,(M32_ERROR)
    LD (PH32_EXIT),A
    CP MM_E_EXIT
    JR Z,phase32_finish_success
    CALL exception32_language_error
    JR Z,phase32_finish_language_error
    LD A,1
    LD (PH32_STOP),A
    JR phase32_finish_success
phase32_finish_language_error:
    LD A,(PH32_FINISH_KIND)
    LD (EX32_MESSAGE_KIND),A
    CALL exception32_phase_uncaught
phase32_finish_success:
    CALL machine32_restore
    JP C,phase32_mapping_return
    CALL module32_map
    LD A,(PH32_STOP)
    OR A
    JR NZ,phase32_finish_done
    JR phase32_finish_next
phase32_finish_advance:
    LD A,(PH32_FINISH_KIND)
    CP 5
    JR Z,phase32_finish_done
    INC A
    CP 4
    JR NZ,phase32_finish_kind_ready
    INC A
phase32_finish_kind_ready:
    LD (PH32_FINISH_KIND),A
    JR phase32_finish_next
phase32_finish_done:
    LD A,(PH32_EXIT)
    OR A
    JP Z,phase32_mapping_return
    SCF
    JP phase32_mapping_return
phase32_text:
    LD A,(HL)
    OR A
    RET Z
    OUT (0xF1),A
    INC HL
    JR phase32_text
phase32_end_failed_text:
    DB "END failed--call queue aborted.",10,0

; A phase CV captures the pad before ordinary MY executes. Keep that slot
; in the existing first-activation seed map as well as in the closure.
phase32_seed:
    LD HL,(X32_PENDING_PAD)
    LD DE,(X32_PENDING_PAD+2)
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,pad32_set
    CALL pad32_new
    RET C
    LD (X32_PENDING_PAD),HL
    LD (X32_PENDING_PAD+2),DE
    JP pad32_set

X32_PHASE_SEEDS EQU 0xC848
X32_PHASE_BINDING EQU 0xC84C
X32_PHASE_SEED EQU 0xC850
; Phase captures of a not-yet-activated lexical share a seed across separate
; BEGIN/END definitions. The owner function receives it on its first call.
phase32_capture:
    LD HL,(C32_BINDING)
    LD DE,(C32_BINDING+2)
    CALL binding32_read
    RET C
    LD HL,(B32_CACHE+8)
    LD DE,(B32_CACHE+10)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,phase32_capture_shared
    CALL function32_read
    RET C
    LD A,(FN32_CACHE+24)
    AND 1
    JR Z,phase32_capture_shared
    LD HL,(X32_PAD_ID)
    LD DE,(X32_PAD_ID+2)
    JP pad32_ensure
phase32_capture_shared:
    LD HL,C32_BINDING
    LD DE,X32_PHASE_BINDING
    LD BC,4
    LDIR
    LD HL,(X32_PHASE_SEEDS)
    LD DE,(X32_PHASE_SEEDS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,phase32_capture_new_map
    CALL pad32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,phase32_capture_install
    JR phase32_capture_new
phase32_capture_new_map:
    CALL pad32_new
    RET C
    LD (X32_PHASE_SEEDS),HL
    LD (X32_PHASE_SEEDS+2),DE
phase32_capture_new:
    LD HL,X32_PHASE_BINDING
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    LD HL,(X32_PAD_ID)
    LD DE,(X32_PAD_ID+2)
    CALL pad32_ensure
    RET C
phase32_capture_install:
    LD (X32_PHASE_SEED),HL
    LD (X32_PHASE_SEED+2),DE
    LD (C32_VALUE),HL
    LD (C32_VALUE+2),DE
    LD HL,X32_PHASE_BINDING
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    LD HL,(X32_PAD_ID)
    LD DE,(X32_PAD_ID+2)
    CALL pad32_set
    RET C
    LD HL,X32_PHASE_BINDING
    LD DE,C32_BINDING
    LD BC,8
    LDIR
    LD HL,(X32_PHASE_SEEDS)
    LD DE,(X32_PHASE_SEEDS+2)
    CALL pad32_set
    RET C
    LD HL,(X32_PHASE_BINDING)
    LD DE,(X32_PHASE_BINDING+2)
    CALL binding32_read
    RET C
    LD HL,(B32_CACHE+8)
    LD DE,(B32_CACHE+10)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,phase32_capture_done
    LD HL,X32_PHASE_BINDING
    LD DE,C32_BINDING
    LD BC,8
    LDIR
    CALL phase32_seed
    RET C
phase32_capture_done:
    LD HL,(X32_PHASE_SEED)
    LD DE,(X32_PHASE_SEED+2)
    XOR A
    RET
; Failed require discards that unit's unrun UNITCHECK list. Parent queues
; belong to their own compilation boundary and must remain available.
phase32_forget_unitchecks:
    CALL exec32_mapping
    PUSH HL
phase32_forget_next:
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    LD A,2
    CALL phase32_take
    JP C,phase32_mapping_return
    LD A,H
    OR L
    OR D
    OR E
    JP Z,phase32_mapping_return
    CALL sv32_release
    JP C,phase32_mapping_return
    JR phase32_forget_next
