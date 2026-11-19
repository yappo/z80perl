; Public machine roots occupy the remainder of the resident E page. The
; memory selector and input FIFO contain no compiler/allocation semantics.
M32_UNIT EQU 0xE790
M32_COMPILER EQU 0xE794
M32_EXECUTION EQU 0xE798
M32_SOURCE EQU 0xE79C
M32_NAME EQU 0xE7A0
M32_BUFFER EQU 0xE7A4
M32_POSITION EQU 0xE7A8
M32_NAME_LENGTH EQU 0xE7AC
M32_SOURCE_LENGTH EQU 0xE7B0
M32_INPUT_LENGTH EQU 0xE7B4
M32_WINDOW8 EQU 0xE7B8
M32_CHUNK EQU 0xE7BA
M32_ERROR EQU 0xE7BC
M32_GLOBAL EQU 0xE7D8
M32_FRAMES EQU 0xE7DC
M32_FRAME EQU 0xE7E0
M32_FRAME_INDEX EQU 0xE7F0
M32_RESULT EQU 0xE7F4
M32_ROOTS_PTR EQU 0xE7F6
M32_ROOT_OFFSET EQU 0xE7F8
M32_STASH EQU 0xE7FC
M32_PHASE EQU 0xE006
MM_E_INPUT EQU 36

; HL=installed RAM pages. Only initialization clears namespaces. Additional
; sources use the same global HV and save outer roots in a managed vector.
machine32_boot:
    CALL machine32_initialize
    JR C,machine32_boot_diagnostic
machine32_boot_next:
    CALL machine32_enter
    JR C,machine32_boot_diagnostic
    CALL machine32_source
    JR C,machine32_boot_restore
    CALL machine32_commit
    JR C,machine32_boot_diagnostic
    IN A,(0xE1)
    OR A
    JR NZ,machine32_boot_next
    XOR A
    JP destroy35_finish
machine32_boot_restore:
    LD (M32_ERROR),A
    LD (M32_RESULT),A
    CALL machine32_diagnostic
    CALL machine32_restore
    RET C
    LD A,(M32_RESULT)
    JP destroy35_finish
machine32_boot_diagnostic:
    LD (M32_ERROR),A
    CALL machine32_diagnostic
    LD A,(M32_ERROR)
    JP destroy35_finish
machine32_initialize:
    CALL machine53_initialize_inner
    RET NC
    PUSH AF
    CALL intern53_close
    POP AF
    SCF
    RET
machine53_initialize_inner:
    CALL phase59_initialize
    CALL status59_init
    PUSH HL
    LD HL,0xE000
    LD DE,0xE001
    LD BC,2047
    LD (HL),0
    LDIR
    LD HL,GS32_TABLE
    LD DE,GS32_TABLE+1
    LD BC,223
    LD (HL),0
    LDIR
    LD HL,DT35_ROOT
    LD DE,DT35_ROOT+1
    LD BC,DT35_BYTES-1
    LD (HL),0
    LDIR
    LD HL,DG35_ACTIVE
    LD DE,DG35_ACTIVE+1
    LD BC,15
    LD (HL),0
    LDIR
    LD HL,0x5038
    LD (0xE000),HL
    LD HL,43
    LD (0xE002),HL
    POP HL
    CALL errno42_init
    CALL random42_init
    CALL warning41_init
    CALL mm_init
    RET C
    CALL mm_small_init
    RET C
    CALL buf_init
    RET C
    CALL vec_init
    RET C
    CALL sv32_init
    RET C
    CALL unit32_init
    RET C
    CALL exec32_init
    RET C
    CALL compile32_init
    RET C
    CALL intern53_enable
    ; A small machine simply runs without the optional reuse table.
    CALL global32_new
    CALL NC,universal34_install
    RET C
    LD (M32_GLOBAL),HL
    LD (M32_GLOBAL+2),DE
    CALL hv32_new
    JR C,machine32_initialize_failed
    LD (M32_STASH),HL
    LD (M32_STASH+2),DE
    LD BC,16
    CALL vec_new
    JR C,machine32_initialize_failed
    LD (M32_FRAMES),HL
    LD (M32_FRAMES+2),DE
    CALL module32_init_globals
    RET C
    CALL version39_globals
    RET C
    CALL platform59_initialize
    RET C
    JP io47_initialize
machine32_initialize_failed:
    PUSH AF
    LD HL,M32_STASH
    CALL sv32_clear_owner
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    CALL sv32_release
    LD HL,0
    LD (M32_GLOBAL),HL
    LD (M32_GLOBAL+2),HL
    POP AF
    RET

; Consume one framed source, compile it, then run it. Call enter first; each
; failure leaves current owners available for diagnostic and restore.
machine32_source:
    CALL input32_unit
    RET C
    LD A,(M32_INPUT_KIND)
    OR A
    JP NZ,module32_register
    CALL platform59_program
    RET C
    CALL machine32_compile
    RET C
    CP 5
    JP Z,module32_drive
    CALL machine32_execute
    RET C
    CP 5
    JP Z,module32_drive
    XOR A
    RET
machine32_compile:
    CALL machine32_compile_new
    RET C
    CALL compiler32_parse
    RET C
    CP 5
    RET Z
    JP machine32_compile_finish
machine32_compile_new:
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,machine32_busy
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,machine32_busy
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    CALL compile32_new
    RET C
    LD (M32_COMPILER),HL
    LD (M32_COMPILER+2),DE
    CALL compile32_view
    RET C
    LD A,1
    CALL machine32_phase
    XOR A
    RET
machine32_compile_finish:
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    CALL compile32_view
    RET C
    LD A,(CC32_BUSY)
    OR A
    JR NZ,machine32_busy
    LD A,(CC32_STATUS)
    CP 3
    JR NZ,machine32_busy
    CALL hints40_compile_finish
    LD A,2
    CALL machine32_phase
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    CALL compile32_delete
    RET C
    LD HL,0
    LD (M32_COMPILER),HL
    LD (M32_COMPILER+2),HL
    LD HL,12
    CALL exec32_map
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    JP eval38_drop_source
machine32_execute:
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,machine32_busy
    CALL machine32_execution_new
    RET C
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    RET C
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    CALL unit32_view
    RET C
    LD DE,32
    ADD HL,DE
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    CALL module32_execution_mode
    RET C
    CALL phase32_main_started
    JP machine32_resume
machine32_execution_new:
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,module32_extend_root_pad
    LD HL,(X32_GLOBAL_INPUT)
    PUSH HL
    LD HL,(X32_GLOBAL_INPUT+2)
    PUSH HL
    LD HL,M32_GLOBAL
    LD DE,X32_GLOBAL_INPUT
    LD BC,4
    LDIR
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    CALL exec32_new
    POP BC
    LD (X32_GLOBAL_INPUT+2),BC
    POP BC
    LD (X32_GLOBAL_INPUT),BC
    RET C
    LD (M32_EXECUTION),HL
    LD (M32_EXECUTION+2),DE
    XOR A
    RET
machine32_resume:
    ; Perl may change DESTROY, AUTOLOAD, package aliases or inheritance.
    CALL destroy53_forget
    RET C
    LD A,3
    CALL machine32_phase
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_run
    RET C
    CP 5
    RET Z
    LD A,4
    CALL machine32_phase
    XOR A
    RET
machine32_busy:
    LD A,MM_E_BUSY
    SCF
    RET

; Save the current state before selecting another compiler/execution. The
; vector owns saved unit roots; no retained history is hidden in CPU SP.
machine32_enter:
    CALL exec32_mapping
    PUSH HL
    LD (M32_FRAME+12),HL
    CALL machine32_idle
    JR C,machine32_mapping_return
    LD HL,M32_UNIT
    LD DE,M32_FRAME
    LD BC,12
    LDIR
    LD A,(M32_PHASE)
    LD (M32_FRAME+14),A
    XOR A
    LD (M32_FRAME+15),A
    LD HL,M32_FRAME
    LD DE,VC_ITEM
    LD BC,16
    LDIR
    LD HL,(M32_FRAMES)
    LD DE,(M32_FRAMES+2)
    CALL vec_append
    JR C,machine32_mapping_return
    LD HL,M32_UNIT
    LD DE,M32_UNIT+1
    LD BC,11
    LD (HL),0
    LDIR
    XOR A
    CALL machine32_phase
machine32_mapping_return:
    PUSH AF
    POP BC
    POP HL
    CALL exec32_map
    PUSH BC
    POP AF
    RET
machine32_idle:
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,machine32_idle_execution
    CALL compile32_view
    RET C
    LD A,(CC32_BUSY)
    OR A
    JR NZ,machine32_busy
machine32_idle_execution:
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL exec32_view
    RET C
    LD A,(X32_BUSY)
    OR A
    JR NZ,machine32_busy
    RET

; Obtain the last saved frame without removing its owners. Callers may still
; reject the operation before dropping anything.
machine32_frame:
    LD HL,(M32_FRAMES)
    LD DE,(M32_FRAMES+2)
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,machine32_busy
    LD A,H
    OR L
    JR NZ,machine32_frame_low
    DEC DE
machine32_frame_low:
    DEC HL
    LD (M32_FRAME_INDEX),HL
    LD (M32_FRAME_INDEX+2),DE
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(M32_FRAMES)
    LD DE,(M32_FRAMES+2)
    CALL vec_get
    RET C
    LD DE,M32_FRAME
    LD BC,16
    LDIR
    XOR A
    RET
machine32_pop:
    LD HL,M32_FRAME_INDEX
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(M32_FRAMES)
    LD DE,(M32_FRAMES+2)
    JP vec_resize

; Discard inner state and restore outer state, including its selected C page.
machine32_restore:
    CALL exec32_mapping
    PUSH HL
    CALL machine32_idle
    JR C,machine32_mapping_return
    CALL machine32_frame
    JR C,machine32_mapping_return
    LD HL,M32_UNIT
    CALL machine32_drop_roots
    JR C,machine32_mapping_return
    CALL machine32_pop
    JR C,machine32_mapping_return
    LD HL,M32_FRAME
    LD DE,M32_UNIT
    LD BC,12
    LDIR
    LD A,(M32_FRAME+14)
    CALL machine32_phase
    POP HL
    LD HL,(M32_FRAME+12)
    CALL exec32_map
    XOR A
    RET

; Replace the previous completed execution with current state. An unfinished
; outer compiler must instead be restored, never silently thrown away.
machine32_commit:
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,machine32_busy
    CALL exec32_mapping
    PUSH HL
    CALL machine32_frame
    JR C,machine32_mapping_return
    LD HL,(M32_FRAME+4)
    LD DE,(M32_FRAME+6)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,machine32_commit_ready
    CALL machine32_busy
    JR machine32_mapping_return
machine32_commit_ready:
    LD HL,M32_FRAME
    CALL machine32_drop_roots
    JR C,machine32_mapping_return
    CALL machine32_pop
    JR machine32_mapping_return

; HL points at owned unit/compiler/execution IDs, in that order. Zero a root
; only after successful destruction. Metadata and OP tables cannot own a CV.
machine32_drop_roots:
    LD (M32_ROOTS_PTR),HL
    LD A,4
    CALL machine32_root_read
    JR Z,machine32_drop_execution
    CALL compile32_delete
    RET C
    CALL machine32_root_clear
machine32_drop_execution:
    LD A,8
    CALL machine32_root_read
    JR Z,machine32_drop_unit
    CALL exec32_delete
    RET C
    CALL machine32_root_clear
machine32_drop_unit:
    XOR A
    CALL machine32_root_read
    RET Z
    CALL unit32_release
    RET C
    JP machine32_root_clear
machine32_root_read:
    LD (M32_ROOT_OFFSET),A
    LD E,A
    LD D,0
    LD HL,(M32_ROOTS_PTR)
    ADD HL,DE
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD H,B
    LD L,C
    LD A,H
    OR L
    OR D
    OR E
    RET
machine32_root_clear:
    LD A,(M32_ROOT_OFFSET)
    LD E,A
    LD D,0
    LD HL,(M32_ROOTS_PTR)
    ADD HL,DE
    LD B,4
    XOR A
machine32_root_clear_byte:
    LD (HL),A
    INC HL
    DJNZ machine32_root_clear_byte
    RET

; Final shutdown releases the current and all saved contexts before dropping
; the global map. Call only with inactive compiler/execution helpers.
machine32_close:
    CALL machine32_idle
    RET C
    CALL intern53_close
    RET C
    CALL destroy35_global
    RET C
    CALL code42_shutdown
    RET C
    LD HL,12
    CALL exec32_map
    LD HL,M32_UNIT
    CALL machine32_drop_roots
    RET C
    LD HL,(M32_FRAMES)
    LD DE,(M32_FRAMES+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,machine32_close_global
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,machine32_close_vector
    CALL machine32_restore
    RET C
    JR machine32_close
machine32_close_vector:
    LD HL,(M32_FRAMES)
    LD DE,(M32_FRAMES+2)
    CALL vec_delete
    RET C
    LD HL,0
    LD (M32_FRAMES),HL
    LD (M32_FRAMES+2),HL
machine32_close_global:
    LD HL,I47_ROOT
    CALL sv32_clear_owner
    RET C
    LD HL,W41_RUNTIME
    CALL sv32_clear_owner
    RET C
    CALL regex36_state_cleanup
    RET C
    CALL exception32_cleanup
    RET C
    CALL module32_close
    RET C
    LD HL,M32_STASH
    CALL sv32_clear_owner
    RET C
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL sv32_release
    RET C
    LD HL,0
    LD (M32_GLOBAL),HL
    LD (M32_GLOBAL+2),HL
    XOR A
    RET
machine32_phase:
    LD (M32_PHASE),A
    OUT (0xF5),A
    RET

; Read one software record: kind u8, name length u32, source length u32, name bytes,
; source bytes. The unit takes the buffer owners only after all reads succeed.
input32_unit:
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,machine32_busy
    LD HL,0
    LD (M32_NAME),HL
    LD (M32_NAME+2),HL
    LD (M32_SOURCE),HL
    LD (M32_SOURCE+2),HL
    CALL input32_byte
    RET C
    CP 2
    JP NC,input32_eof
    LD (M32_INPUT_KIND),A
    LD HL,M32_NAME_LENGTH
    LD B,8
input32_header:
    CALL input32_byte
    RET C
    LD (HL),A
    INC HL
    DJNZ input32_header
    LD HL,(M32_NAME_LENGTH)
    LD DE,(M32_NAME_LENGTH+2)
    CALL input32_buffer
    RET C
    LD (M32_NAME),HL
    LD (M32_NAME+2),DE
    LD HL,(M32_SOURCE_LENGTH)
    LD DE,(M32_SOURCE_LENGTH+2)
    CALL input32_buffer
    JR C,input32_unit_failed
    LD (M32_SOURCE),HL
    LD (M32_SOURCE+2),DE
    CALL unit32_new
    JR C,input32_unit_failed
    LD (M32_UNIT),HL
    LD (M32_UNIT+2),DE
    CALL unit32_view
    RET C
    LD DE,24
    ADD HL,DE
    EX DE,HL
    LD HL,M32_SOURCE
    LD BC,8
    LDIR
    LD HL,0
    LD (M32_SOURCE),HL
    LD (M32_SOURCE+2),HL
    LD (M32_NAME),HL
    LD (M32_NAME+2),HL
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    XOR A
    RET
input32_unit_failed:
    LD (M32_ERROR),A
    LD HL,(M32_NAME)
    LD DE,(M32_NAME+2)
    CALL unit32_release_buffer
    LD HL,(M32_SOURCE)
    LD DE,(M32_SOURCE+2)
    CALL unit32_release_buffer
    LD HL,0
    LD (M32_NAME),HL
    LD (M32_NAME+2),HL
    LD (M32_SOURCE),HL
    LD (M32_SOURCE+2),HL
    LD A,(M32_ERROR)
    SCF
    RET
input32_byte:
    IN A,(0xE1)
    OR A
    JR Z,input32_eof
    IN A,(0xE0)
    OR A
    RET
input32_eof:
    LD A,MM_E_INPUT
    SCF
    RET

; DE:HL byte length -> owned buffer. Transfer a bounded physical chunk, then
; resolve the next page. The logical position is u32; HL is only a short view.
input32_buffer:
    LD (M32_INPUT_LENGTH),HL
    LD (M32_INPUT_LENGTH+2),DE
    CALL buf_new
    RET C
    LD (M32_BUFFER),HL
    LD (M32_BUFFER+2),DE
    LD HL,0
    LD (M32_POSITION),HL
    LD (M32_POSITION+2),HL
input32_buffer_next:
    LD HL,(M32_INPUT_LENGTH)
    LD DE,(M32_POSITION)
    OR A
    SBC HL,DE
    LD (M32_CHUNK),HL
    LD HL,(M32_INPUT_LENGTH+2)
    LD DE,(M32_POSITION+2)
    SBC HL,DE
    LD BC,(M32_CHUNK)
    LD A,H
    OR L
    OR B
    OR C
    JR Z,input32_buffer_done
    LD HL,M32_POSITION
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(M32_BUFFER)
    LD DE,(M32_BUFFER+2)
    CALL buf_page
    JR C,input32_buffer_failed
    ; Save the selected data page while reading the current window selector.
    PUSH HL
    IN A,(0x90)
    LD L,A
    IN A,(0x91)
    LD H,A
    LD (M32_WINDOW8),HL
    POP HL
    LD A,L
    OUT (0x90),A
    LD A,H
    OUT (0x91),A
    LD HL,4096
    OR A
    SBC HL,DE
    PUSH DE
    LD BC,(M32_INPUT_LENGTH+2)
    LD DE,(M32_POSITION+2)
    LD A,B
    CP D
    JR NZ,input32_chunk_ready
    LD A,C
    CP E
    JR NZ,input32_chunk_ready
    LD BC,(M32_CHUNK)
    OR A
    SBC HL,BC
    ADD HL,BC
    JR C,input32_chunk_ready
    LD H,B
    LD L,C
input32_chunk_ready:
    LD (M32_CHUNK),HL
    LD B,H
    LD C,L
    POP DE
    LD HL,0x8000
    ADD HL,DE
input32_buffer_byte:
    IN A,(0xE1)
    OR A
    JP Z,stream32_input_failed
    IN A,(0xE0)
    LD (HL),A
    INC HL
    DEC BC
    LD A,B
    OR C
    JR NZ,input32_buffer_byte
    CALL input32_restore8
    LD HL,(M32_POSITION)
    LD DE,(M32_CHUNK)
    ADD HL,DE
    LD (M32_POSITION),HL
    JR NC,input32_buffer_next
    LD HL,(M32_POSITION+2)
    INC HL
    LD (M32_POSITION+2),HL
    JR input32_buffer_next
stream32_input_failed:
    LD A,MM_E_INPUT
    SCF
input32_chunk_failed:
    PUSH AF
    CALL input32_restore8
    POP AF
input32_buffer_failed:
    PUSH AF
    LD HL,(M32_BUFFER)
    LD DE,(M32_BUFFER+2)
    CALL buf_release
    POP AF
    RET
input32_restore8:
    LD HL,(M32_WINDOW8)
    LD A,L
    OUT (0x90),A
    LD A,H
    OUT (0x91),A
    RET
input32_buffer_done:
    LD HL,(M32_BUFFER)
    LD DE,(M32_BUFFER+2)
    XOR A
    RET
