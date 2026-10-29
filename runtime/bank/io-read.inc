run46_read:
    CALL io46_begin
    RET C
    LD A,(X32_OP+16)
    CP 3
    JP C,io46_arguments
    CP 5
    JP NC,io46_arguments
    CALL io49_saved_handle
    RET C
    CALL io46_require_read
    JP C,io46_file_error
    LD A,1
    CALL run32_string_arg
    RET C
    LD A,1
    CALL alias32_resolve
    RET C
    LD (I46_TARGET),HL
    LD (I46_TARGET+2),DE
    CALL scalar32_string
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    CALL io52_read_prepare
    RET C
    LD A,2
    CALL run32_string_arg
    RET C
    CALL io46_integer
    JP C,io46_file_error
    OR A
    JP NZ,io46_negative_length
    LD (I46_LENGTH),HL
    LD (I46_LENGTH+2),DE
    LD HL,0
    LD (I46_OFFSET),HL
    LD (I46_OFFSET+2),HL
    LD A,(X32_OP+16)
    CP 4
    JR NZ,io46_read_size
    LD A,3
    CALL run32_string_arg
    RET C
    CALL io46_integer
    JP C,io46_file_error
    OR A
    JR Z,io46_read_offset
    LD BC,(I52_OLD_LENGTH)
    EX DE,HL
    PUSH HL
    LD HL,(I52_OLD_LENGTH)
    OR A
    SBC HL,DE
    EX DE,HL
    POP BC
    LD HL,(I52_OLD_LENGTH+2)
    SBC HL,BC
    EX DE,HL
    JP C,io46_offset_error
io46_read_offset:
    LD (I46_OFFSET),HL
    LD (I46_OFFSET+2),DE
io46_read_size:
    CALL io52_read_needed
    JP NZ,io52_read
    CALL io47_pointer
    RET C
    LD DE,32
    ADD HL,DE
    LD A,(HL)
    OR A
    JP NZ,io46_read_allocate
    ; Read no more than bytes presently available, so a large requested
    ; count does not need a large allocation for a small ordinary file.
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    LD A,5
    CALL io46_operation
    JP C,io46_boolean_result
    LD (I46_TEMP),HL
    LD (I46_TEMP+2),DE
    CALL io46_get_position
    RET C
    LD B,H
    LD C,L
    LD HL,(I46_TEMP)
    OR A
    SBC HL,BC
    LD (I46_TEMP),HL
    LD HL,(I46_TEMP+2)
    SBC HL,DE
    LD (I46_TEMP+2),HL
    JR NC,io46_read_available
    LD HL,0
    LD (I46_TEMP),HL
    LD (I46_TEMP+2),HL
io46_read_available:
    LD HL,(I46_TEMP)
    LD BC,(I46_LENGTH)
    OR A
    SBC HL,BC
    LD HL,(I46_TEMP+2)
    LD BC,(I46_LENGTH+2)
    SBC HL,BC
    JR NC,io46_read_allocate
    LD HL,I46_TEMP
    LD DE,I46_LENGTH
    LD BC,4
    LDIR
io46_read_allocate:
    LD HL,(I46_LENGTH)
    LD BC,(I46_OFFSET)
    ADD HL,BC
    LD (I46_DONE),HL
    LD HL,(I46_LENGTH+2)
    LD BC,(I46_OFFSET+2)
    ADC HL,BC
    JP C,mm_range
    LD D,H
    LD E,L
    LD HL,(I46_DONE)
    CALL buf_new
    RET C
    LD (I46_BUFFER),HL
    LD (I46_BUFFER+2),DE
    CALL sv32_make_pv
    JR C,io46_read_new_failed
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    CALL io46_release_buffer
    RET C
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    CALL sv32_view
    CALL sv32_payload_id
    LD (I46_BUFFER),HL
    LD (I46_BUFFER+2),DE
    ; Preserve at most OFFSET bytes from the original string. BUF's new
    ; bytes are already zero, including a gap beyond the original end.
    LD HL,I46_OFFSET
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    LD HL,(I46_RANGE+8)
    LD BC,(I46_OFFSET)
    OR A
    SBC HL,BC
    LD HL,(I46_RANGE+10)
    LD BC,(I46_OFFSET+2)
    SBC HL,BC
    JR NC,io46_read_copy_prefix
    LD HL,I46_RANGE+8
    LD DE,BF_COUNT
    LD BC,4
    LDIR
io46_read_copy_prefix:
    LD HL,I46_RANGE
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,I46_RANGE+4
    LD DE,BF_SRC_POS
    LD BC,4
    LDIR
    LD HL,I46_BUFFER
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    LD (I46_DONE),HL
    LD (I46_DONE+2),HL
    CALL buf_copy
    RET C
io46_read_loop:
    LD HL,(I46_LENGTH)
    LD DE,(I46_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,io46_read_assign
    CALL io46_transfer_chunk
    RET C
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    LD A,2
    CALL io46_operation
    JP C,io46_boolean_result
    LD A,B
    OR C
    JR Z,io46_read_assign
    CALL io46_progress
    JR io46_read_loop
io46_read_assign:
    ; Shrink to OFFSET + bytes actually read, including early EOF.
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    CALL sv32_view
    LD DE,16
    ADD HL,DE
    EX DE,HL
    LD HL,I46_OFFSET
    LD BC,4
    LDIR
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    LD (V32_SOURCE_ID),HL
    LD (V32_SOURCE_ID+2),DE
    LD HL,(I46_TARGET)
    LD DE,(I46_TARGET+2)
    CALL sv32_assign
    RET C
    LD HL,(I46_DONE)
    LD DE,(I46_DONE+2)
    JP io46_return_count
io46_read_new_failed:
    PUSH AF
    CALL io46_release_buffer
    POP AF
    RET
io46_require_read:
    LD A,H
    OR L
    OR D
    OR E
    JR Z,io46_read_badf
    CALL sv32_view
    CALL sv32_payload_id
    LD (IO46_BUF),HL
    LD (IO46_BUF+2),DE
    CALL io46_state_pointer
    RET C
    LD DE,8
    ADD HL,DE
    BIT 0,(HL)
    RET NZ
    LD A,(HL)
    OR A
    JR Z,io46_read_badf
    LD DE,26
    ADD HL,DE
    LD (HL),9
io46_read_badf:
    LD A,9
    SCF
    RET
; I46_BUFFER, OFFSET, remaining LENGTH -> mapped window6 chunk.
io46_transfer_chunk:
    LD HL,I46_OFFSET
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(I46_BUFFER)
    LD DE,(I46_BUFFER+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x8C),A
    LD A,H
    OUT (0x8D),A
    LD HL,0x6000
    ADD HL,DE
    LD (IO46_POINTER),HL
    LD HL,4096
    OR A
    SBC HL,DE
    LD (IO46_COUNT),HL
    LD HL,(I46_LENGTH+2)
    LD A,H
    OR L
    RET NZ
    LD HL,(I46_LENGTH)
    LD BC,(IO46_COUNT)
    OR A
    SBC HL,BC
    RET NC
    LD HL,(I46_LENGTH)
    LD (IO46_COUNT),HL
    XOR A
    RET
io46_progress:
    LD HL,(I46_DONE)
    ADD HL,BC
    LD (I46_DONE),HL
    LD HL,(I46_DONE+2)
    LD DE,0
    ADC HL,DE
    LD (I46_DONE+2),HL
    LD HL,(I46_OFFSET)
    ADD HL,BC
    LD (I46_OFFSET),HL
    LD HL,(I46_OFFSET+2)
    ADC HL,DE
    LD (I46_OFFSET+2),HL
    LD HL,(I46_LENGTH)
    OR A
    SBC HL,BC
    LD (I46_LENGTH),HL
    LD HL,(I46_LENGTH+2)
    SBC HL,DE
    LD (I46_LENGTH+2),HL
    XOR A
    RET
; Truncate Perl's number toward zero, then check every high magnitude
; byte. Unlike an index adapter this must not saturate into a valid offset.
io46_integer:
    CALL n39_load
    RET C
    CALL n39_truncate
    RET C
    PUSH IX
    LD IX,N39_R
    CALL n39_magnitude
    POP IX
    LD HL,N39_R+4
    LD B,4
    XOR A
io46_integer_high:
    OR (HL)
    INC HL
    DJNZ io46_integer_high
    JR NZ,io46_integer_range
    LD HL,(N39_R)
    LD DE,(N39_R+2)
    LD A,(N39_R+9)
    RLCA
    AND 1
    RET
io46_integer_range:
    LD A,22
    SCF
    RET
io46_negative_length:
    LD HL,io46_negative_length_text
    JP io46_fatal_message
io46_offset_error:
    LD HL,io46_offset_text
    JP io46_fatal_message
