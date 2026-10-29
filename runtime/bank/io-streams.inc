; IO BUF: 0..31 open description, 32 stream (0=file,1=stdin,2/3=out/err),
; 33 layer,34 error,35 EOF,36 returned-record,40 cursor u16,42 end u16,
; 44 line counter u64,64..575 read buffer. No independent buffer owner.
io47_reset_record:
    PUSH HL
    PUSH DE
    PUSH BC
    LD BC,28
    JR io47_clear_record
io47_reopen_record:
    PUSH HL
    PUSH DE
    PUSH BC
    ; Perl preserves the IO line count across implicit close during open.
    LD BC,8
io47_clear_record:
    PUSH IX
    POP HL
    LD DE,35
    ADD HL,DE
    LD D,H
    LD E,L
    INC DE
    LD (HL),0
    LDIR
    POP BC
    POP DE
    POP HL
    XOR A
    RET
io47_prepare_operation:
    LD A,(IO46_FUNCTION)
    CP 2
    JR Z,io47_reconcile
    CP 3
    JR Z,io47_reconcile
    CP 4
    JR Z,io47_reconcile
    XOR A
    RET
io47_reconcile:
    ; Files can seek back across unread bytes. stdin is consumed through
    ; the same buffer, so ordinary read must drain it before the port.
    LD A,(IX+32)
    OR A
    JR Z,io48_reconcile_position
    CP 4
    JR Z,io48_reconcile_position
    XOR A
    RET
io48_reconcile_position:
    LD L,(IX+42)
    LD H,(IX+43)
    LD C,(IX+40)
    LD B,(IX+41)
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    LD L,(IX+4)
    LD H,(IX+5)
    OR A
    SBC HL,BC
    LD (IX+4),L
    LD (IX+5),H
    LD L,(IX+6)
    LD H,(IX+7)
    LD BC,0
    SBC HL,BC
    LD (IX+6),L
    LD (IX+7),H
    LD (IX+40),0
    LD (IX+41),0
    LD (IX+42),0
    LD (IX+43),0
    LD (IX+35),0
    XOR A
    RET
io47_file_fill:
    LD HL,IO46_STATE+64
    LD BC,512
    CALL fs45_read
    RET C
io47_fill_done:
    LD (IX+40),0
    LD (IX+41),0
    LD (IX+42),C
    LD (IX+43),B
    LD A,B
    OR C
    RET NZ
    LD (IX+35),1
    XOR A
    RET
; Called with HL pointing at the owned state. Existing operation result
; is already on the CPU stack. Copy only when a refill was requested.
io47_store_buffer:
    LD A,(IO46_FUNCTION)
    CP 6
    JR Z,io47_store_buffer_copy
    XOR A
    RET
io47_store_buffer_copy:
    LD DE,64
    ADD HL,DE
    EX DE,HL
    LD HL,IO46_STATE+64
    LD BC,512
    LDIR
    XOR A
    RET
; Borrowed I46_IO. Return A=byte,C=0, or C=1/B=0 EOF (B=errno otherwise).
; Fast path maps the state once and never allocates or touches storage.
io47_getbyte:
    CALL io47_pointer
    RET C
    PUSH HL
    LD DE,32
    ADD HL,DE
    LD A,(HL)
    CP 5
    POP HL
    JP Z,io48_forward_byte
    PUSH HL
    LD DE,40
    ADD HL,DE
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    OR A
    SBC HL,BC
    POP HL
    JR Z,io47_refill
io47_buffer_byte:
    PUSH HL
    LD DE,64
    ADD HL,DE
    ADD HL,BC
    LD A,(HL)
    POP HL
    INC BC
    LD DE,40
    ADD HL,DE
    LD (HL),C
    INC HL
    LD (HL),B
    OR A
    RET
io47_refill:
    LD DE,35
    ADD HL,DE
    LD A,(HL)
    OR A
    JR NZ,io47_end
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    LD A,6
    CALL io46_operation
    LD B,A
    RET C
    LD A,B
    ; Operation's BC is completed byte count, not the A status.
    CALL io47_pointer
    RET C
    LD DE,42
    ADD HL,DE
    LD C,(HL)
    INC HL
    LD B,(HL)
    LD A,B
    OR C
    JR Z,io47_end
    LD DE,-43
    ADD HL,DE
    LD BC,0
    JR io47_buffer_byte
io47_end:
    LD B,0
    SCF
    RET
io47_pointer:
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    LD (IO46_BUF),HL
    LD (IO46_BUF+2),DE
    JP io46_state_pointer
io47_logical_position:
    CALL io47_pointer
    RET C
    PUSH HL
    LD DE,32
    ADD HL,DE
    LD A,(HL)
    CP 5
    POP HL
    JP Z,io48_forward_position
    LD DE,32
    ADD HL,DE
    LD DE,8
    ADD HL,DE
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    PUSH HL
    EX DE,HL
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    POP HL
    LD DE,-39
    ADD HL,DE
    PUSH BC
    CALL named32_read_id
    POP BC
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,0
    SBC HL,BC
    EX DE,HL
    RET
io47_pipe_position:
    LD A,29
    SCF
    RET
io47_stream_dispatch:
    LD A,(IX+32)
    CP 4
    JP Z,io48_data_dispatch
    LD A,(IO46_FUNCTION)
    OR A
    JP Z,io46_open
    CP 1
    JP Z,io46_close
    CP 4
    JR Z,io47_pipe_position
    LD A,(IX+8)
    OR A
    JP Z,io47_bad_descriptor
    LD A,(IO46_FUNCTION)
    CP 5
    JR Z,io47_stream_length
    CP 6
    JR Z,io47_stdin_fill
    CP 2
    JP Z,io47_stdin_read
    BIT 1,(IX+8)
    JP Z,io47_bad_descriptor
    LD HL,(IO46_POINTER)
    LD BC,(IO46_COUNT)
    PUSH BC
    LD A,(IX+32)
    CP 3
    LD A,0xF0
    JR NZ,io47_output_port
    INC A
io47_output_port:
    LD E,A
io47_output_loop:
    LD A,B
    OR C
    JR Z,io47_output_done
    LD A,(HL)
    PUSH BC
    LD C,E
    OUT (C),A
    POP BC
    INC HL
    DEC BC
    JR io47_output_loop
io47_output_done:
    POP BC
    JP io47_advance_stream
io47_stream_length:
    ; Only eof uses this for streams: compare 0 against logical position 0.
    LD HL,0
    LD DE,0
    LD A,(IX+32)
    CP 1
    RET NZ
    IN A,(0xE3)
    AND 1
    RET Z
    INC HL
    RET
io47_stdin_fill:
    BIT 0,(IX+8)
    JP Z,io47_bad_descriptor
    LD HL,IO46_STATE+64
    LD DE,512
    LD BC,0
io47_stdin_fill_loop:
    IN A,(0xE3)
    AND 1
    JR Z,io47_stdin_filled
    IN A,(0xE2)
    LD (HL),A
    INC HL
    INC BC
    DEC DE
    LD A,D
    OR E
    JR NZ,io47_stdin_fill_loop
io47_stdin_filled:
    CALL io47_advance_stream
    JP io47_fill_done
io47_stdin_read:
    BIT 0,(IX+8)
    JP Z,io47_bad_descriptor
    ; Drain the owned buffer before touching the port; the working copy
    ; has only the header, so get buffered bytes from the owned BUF.
    LD HL,(IO46_POINTER)
    LD BC,(IO46_COUNT)
    LD DE,0
io47_stdin_read_loop:
    LD A,B
    OR C
    JR Z,io47_stdin_read_done
    PUSH HL
    LD L,(IX+40)
    LD H,(IX+41)
    LD A,L
    CP (IX+42)
    JR NZ,io47_stdin_buffered
    LD A,H
    CP (IX+43)
    JR NZ,io47_stdin_buffered
    POP HL
    IN A,(0xE3)
    AND 1
    JR Z,io47_stdin_read_done
    IN A,(0xE2)
    PUSH AF
    PUSH BC
    LD BC,1
    CALL io47_advance_stream
    POP BC
    POP AF
    JR io47_stdin_read_store
io47_stdin_buffered:
    PUSH BC
    PUSH DE
    PUSH HL
    CALL io46_state_pointer
    LD BC,64
    ADD HL,BC
    POP BC
    ADD HL,BC
    LD A,(HL)
    INC BC
    LD (IX+40),C
    LD (IX+41),B
    POP DE
    POP BC
    POP HL
io47_stdin_read_store:
    LD (HL),A
    INC HL
    INC DE
    DEC BC
    JR io47_stdin_read_loop
io47_stdin_read_done:
    LD B,D
    LD C,E
    XOR A
    RET

; Add completed port bytes to the physical stream position. Buffered
; read bytes were counted at refill and are subtracted by tell until used.
io47_advance_stream:
    PUSH HL
    PUSH DE
    LD L,(IX+4)
    LD H,(IX+5)
    ADD HL,BC
    LD (IX+4),L
    LD (IX+5),H
    LD L,(IX+6)
    LD H,(IX+7)
    LD DE,0
    ADC HL,DE
    LD (IX+6),L
    LD (IX+7),H
    POP DE
    POP HL
    XOR A
    RET
