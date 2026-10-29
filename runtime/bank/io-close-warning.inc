; gv.c gp_free warns with the GV name when its GP/IO have their final
; owners. sv.c closes any remaining IO after DESTROY. The existing release
; snapshot allows warning hooks to execute ordinary Perl in either path.
io49_release_gv:
    IN A,(0x9A)
    LD L,A
    IN A,(0x9B)
    LD H,A
    PUSH HL
    LD BC,(I46_IO)
    PUSH BC
    LD BC,(I46_IO+2)
    PUSH BC
    LD BC,(IO46_BUF)
    PUSH BC
    LD BC,(IO46_BUF+2)
    PUSH BC
    CALL io49_last_gv_io
    JR C,io49_gv_check_ready
    OR A
    JR Z,io49_gv_check_ready
    CALL io49_close_state
    JR C,io49_gv_check_ready
    OR A
    JR Z,io49_gv_check_ready
    ; Only a writable file with a recorded error needs a named callback.
    INC HL
    LD A,(HL)
    OR A
    JR Z,io49_gv_check_ready
    LD DE,-26
    ADD HL,DE
    BIT 1,(HL)
    JR Z,io49_gv_no_callback
    LD A,1
    OR A
    JR io49_gv_check_ready
io49_gv_no_callback:
    XOR A
io49_gv_check_ready:
    POP HL
    LD (IO46_BUF+2),HL
    POP HL
    LD (IO46_BUF),HL
    POP HL
    LD (I46_IO+2),HL
    POP HL
    LD (I46_IO),HL
    POP HL
    PUSH AF
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    POP AF
    RET C
    OR A
    JR Z,io49_gv_checked
    LD HL,(V32_ARGUMENT)
    LD DE,(V32_ARGUMENT+2)
    CALL sv32_raw_view
    LD DE,7
    ADD HL,DE
    CALL destroy49_close_release
    JP C,destroy35_release_error
    OR A
    RET NZ
    JP sv49_queue_ready
io49_gv_checked:
    RET C
    LD HL,(V32_ARGUMENT)
    LD DE,(V32_ARGUMENT+2)
    CALL sv32_raw_view
    RET C
    LD DE,7
    ADD HL,DE
    JP sv49_queue_ready
; V32_ARGUMENT is the released GV; borrow its IO only if GP and IO are
; both singly owned. View helpers do not allocate or invoke Perl.
io49_last_gv_io:
    LD HL,(V32_ARGUMENT)
    LD DE,(V32_ARGUMENT+2)
    CALL sv32_raw_view
    RET C
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JP Z,io49_no_close
    CALL sv32_view
    RET C
    CALL io49_single_owner
    JP NZ,io49_no_close
    LD DE,4
    ADD HL,DE
    ; single_owner leaves HL at +4; the GP is an AV with vector at +8.
    CALL named32_read_id
    PUSH DE
    PUSH HL
    LD HL,4
    LD (VC_INDEX),HL
    LD HL,0
    LD (VC_INDEX+2),HL
    POP HL
    POP DE
    CALL vec_length
    RET C
    LD A,D
    OR E
    OR H
    JR NZ,io49_gp_has_slot
    LD A,L
    CP 5
    JR C,io49_no_close
io49_gp_has_slot:
    ; vec_length leaves VC_ID naming the GP vector.
    LD HL,(VC_ID)
    LD DE,(VC_ID+2)
    CALL vec_read
    RET C
    LD HL,(VC_ITEM)
    LD DE,(VC_ITEM+2)
    LD (I46_IO),HL
    LD (I46_IO+2),DE
    LD A,H
    OR L
    OR D
    OR E
    JP Z,io49_no_close
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_IO
    JR NZ,io49_no_close
    CALL io49_single_owner
    JR NZ,io49_no_close
    LD A,1
    OR A
    RET
io49_single_owner:
    LD DE,4
    ADD HL,DE
    PUSH HL
    LD A,(HL)
    DEC A
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    POP HL
    RET
io49_no_close:
    XOR A
    RET
; Borrowed I46_IO. A=1 and HL at state+33 only for an open file.
io49_close_state:
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    LD (IO46_BUF),HL
    LD (IO46_BUF+2),DE
    CALL io46_state_pointer
    RET C
    LD DE,8
    ADD HL,DE
    LD A,(HL)
    OR A
    RET Z
    LD DE,24
    ADD HL,DE
    LD A,(HL)
    OR A
    JR NZ,io49_no_close
    INC HL
    LD A,1
    OR A
    RET
io49_close_gv_invoke:
    LD HL,DT35_OBJECT
    LD DE,I46_GLOB
    LD BC,4
    LDIR
    LD HL,(DT35_OBJECT)
    LD DE,(DT35_OBJECT+2)
    CALL sv32_view
    RET C
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    CALL io46_slot_index
    CALL av32_get
    RET C
    LD (I46_IO),HL
    LD (I46_IO+2),DE
    JP io49_close_now
io49_close_io_invoke:
    ; When no DESTROY exists, its temporary argument still occupies the
    ; callback operand stack. Drop that owner before deciding resurrection.
    LD HL,0
    LD (ST32_COUNT),HL
    LD (ST32_COUNT+2),HL
    LD (ST32_FLOOR),HL
    LD (ST32_FLOOR+2),HL
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL stack32_truncate
    RET C
    LD HL,(DT35_OBJECT)
    LD DE,(DT35_OBJECT+2)
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_IO
    JR NZ,io49_no_close
    PUSH HL
    CALL io49_single_owner
    POP HL
    JR Z,io49_close_final_io
    LD A,(DG35_ACTIVE)
    OR A
    JR Z,io49_no_close
    LD HL,DT35_OBJECT
    LD DE,DG35_TARGET
    LD B,4
io49_forced_compare:
    LD A,(DE)
    CP (HL)
    JR NZ,io49_no_close
    INC HL
    INC DE
    DJNZ io49_forced_compare
io49_close_final_io:
    LD HL,DT35_OBJECT
    LD DE,I46_IO
    LD BC,4
    LDIR
    LD HL,0
    LD (I46_GLOB),HL
    LD (I46_GLOB+2),HL
io49_close_now:
    CALL io49_close_state
    RET C
    OR A
    RET Z
    INC HL
    LD A,(HL)
    LD (I46_ERRNO),A
    LD DE,-26
    ADD HL,DE
    LD A,(HL)
    LD (HL),0
    AND 2
    RET Z
    LD A,(I46_ERRNO)
    OR A
    RET Z
    CALL io46_set_errno
    LD A,10
    CALL warning41_enabled_d
    RET C
    OR A
    RET Z
    DEC A
    LD (X32_DIAG_FATAL),A
    CALL io46_message_begin
    RET C
    LD HL,io49_close_warning
    CALL io49_close_text
    CALL io46_warning_glob_name
    RET C
    LD HL,io49_close_properly
    CALL io49_close_text
    LD HL,io49_errno
    LD DE,S32_BYTES
    LD BC,2
    LDIR
    LD HL,S32_BYTES
    LD BC,2
    CALL io47_global
    RET C
    CALL scalar32_print
    RET C
    CALL io46_message_end
    RET C
    OR A
    RET Z
    LD A,9
    LD (VC_ITEM+11),A
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_write
    RET C
    CALL run32_cleanup
    RET C
    CALL machine32_resume
    RET C
    CP 5
    RET NZ
    JP module32_drive
io49_close_resume:
    LD HL,HK32_VALUE
    CALL sv32_clear_owner
    RET C
    LD HL,0
    LD (X32_NEXT),HL
    LD (X32_NEXT+2),HL
    LD A,1
    OR A
    RET
; Unlike DESTROY, a warning raised by the close itself propagates through
; the suspended scope. Transfer its value before callback cleanup clears it.
io49_capture_exception:
    PUSH BC
    LD HL,EX32_VALUE
    LD DE,DT35_ERROR_VALUE
    LD BC,4
    LDIR
    LD HL,0
    LD (EX32_VALUE),HL
    LD (EX32_VALUE+2),HL
    POP BC
    RET
io49_close_warning:
    DB "Warning: unable to close filehandle",0
io49_close_properly:
    DB " properly: ",0
io49_errno:
    DB "$!"
io49_close_text:
    LD A,(HL)
    OR A
    RET Z
    CALL exception32_emit_byte
    INC HL
    JR io49_close_text
