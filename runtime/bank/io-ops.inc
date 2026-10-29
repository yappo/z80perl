run46_file:
    IN A,(0x8C)
    LD L,A
    IN A,(0x8D)
    LD H,A
    PUSH HL
    IN A,(0x9A)
    LD L,A
    IN A,(0x9B)
    LD H,A
    PUSH HL
    CALL run46_dispatch
    PUSH AF
    POP BC
    POP HL
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    POP HL
    LD A,L
    OUT (0x8C),A
    LD A,H
    OUT (0x8D),A
    PUSH BC
    POP AF
    RET
run46_dispatch:
    LD A,(X32_OP)
    SUB 143
    LD L,A
    LD H,0
    ADD HL,HL
    LD DE,io46_handlers
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    JP (HL)
io46_handlers:
    DW run46_open,run46_close,run46_read,run46_seek,run46_tell,run46_eof,run46_binmode,run46_print
; Fixed-arity Perl file operations. File errors return undef/false with
; errno; failures of the managed runtime remain checked kernel errors.
run46_open:
    CALL io46_begin
    RET C
    LD A,(X32_OP+16)
    CP 3
    JP NZ,io46_arguments
    XOR A
    CALL run32_string_arg
    RET C
    LD A,1
    CALL io46_handle
    RET C
    LD A,1
    CALL run32_string_arg
    RET C
    CALL scalar32_string
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    CALL io46_range
    RET C
    CALL io46_contiguous
    RET C
    LD HL,(IO46_POINTER)
    LD BC,(IO46_COUNT)
    CALL io46_parse_mode
    LD (IO46_MODE),A
    PUSH AF
    CALL io46_release_buffer
    POP AF
    JP C,io46_unknown_mode
    LD A,2
    CALL run32_string_arg
    RET C
    CALL scalar32_string
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    CALL io46_range
    RET C
    CALL io46_contiguous
    RET C
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    XOR A
    CALL io46_operation
    PUSH AF
    CALL io46_release_buffer
    POP AF
    JP io46_boolean_result
run46_close:
    CALL io46_one_handle
    RET C
    JP Z,io46_bad_handle
    LD A,1
    CALL io46_operation
    JP io46_boolean_result
run46_tell:
    CALL io46_one_handle
    RET C
    JP Z,io46_tell_closed
    CALL sv32_view
    CALL sv32_payload_id
    LD (IO46_BUF),HL
    LD (IO46_BUF+2),DE
    CALL io46_state_pointer
    RET C
    LD DE,8
    ADD HL,DE
    LD A,(HL)
    OR A
    JR Z,io46_tell_closed
    CALL io47_touch
    RET C
    CALL io47_logical_position
    JP C,io46_file_error
    JP io46_return_count
io46_tell_closed:
    LD A,9
    JP io46_file_error
run46_eof:
    LD A,(X32_OP+2)
    AND 16
    JP NZ,io48_eof_argv
    CALL io46_one_handle
    RET C
    JP Z,io46_eof_closed
    CALL io47_stream_eof
    RET C
    OR A
    JP NZ,io46_eof_result
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    LD A,5
    CALL io46_operation
    JP C,io46_eof_closed
    LD (I46_LENGTH),HL
    LD (I46_LENGTH+2),DE
    CALL io46_get_position
    RET C
    LD BC,(I46_LENGTH)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(I46_LENGTH+2)
    SBC HL,BC
    LD HL,0
    JR C,io46_eof_result
    INC HL
    JR io46_eof_result
io46_eof_closed:
    XOR A
    JP io46_file_error
io46_eof_result:
    LD A,L
    LD BC,0
    OR A
    LD A,129
    JR Z,io46_bool_new
    INC C
    DEC A
io46_bool_new:
    PUSH AF
    CALL sv32_make_iv
    POP BC
    RET C
    PUSH DE
    PUSH HL
    PUSH BC
    CALL sv32_view
    POP BC
    INC HL
    LD (HL),B
    POP HL
    POP DE
    JP run32_string_return
io46_get_position:
    JP io47_logical_position
io46_begin:
    LD HL,(X32_OP+18)
    LD A,H
    OR L
    JP NZ,io46_arguments
    JP run32_fixed_range
io46_one_handle:
    CALL io46_begin
    RET C
    LD A,(X32_OP+16)
    OR A
    JP Z,io47_default_handle
    CP 1
    JP NZ,io46_arguments
    XOR A
    CALL run32_string_arg
    RET C
    XOR A
    CALL io46_handle
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET
io46_boolean_result:
    JR NC,io46_true
    LD B,A
    LD A,(IO46_SYSTEM)
    OR A
    LD A,B
    SCF
    RET NZ
    JP io46_file_error
io46_set_errno:
    LD L,A
    LD H,0
    LD (ER42_NUMBER),HL
    LD HL,0
    LD (ER42_NUMBER+2),HL
    XOR A
    RET
io46_true:
    LD HL,1
    JP run32_string_number
io46_return_count:
    CALL n39_from_u32
    CALL n39_make
    RET C
    JP run32_string_return
io46_arguments:
    LD A,MM_E_ARGUMENTS
    SCF
    RET
; The six ordinary modes accept surrounding ASCII whitespace and :raw.
; Encoding layers stay explicit additions in M52.
io46_parse_mode:
    CALL io46_mode_space
    LD A,B
    OR C
    JR Z,io46_bad_mode
    LD D,0
    LD A,(HL)
    CP 43
    JR NZ,io46_mode_base
    INC D
    INC HL
    DEC BC
io46_mode_base:
    LD A,B
    OR C
    JR Z,io46_bad_mode
    LD A,(HL)
    INC HL
    DEC BC
    LD E,1
    CP 60
    JR Z,io46_mode_read
    CP 62
    JR NZ,io46_bad_mode
    LD E,14
    LD A,B
    OR C
    JR Z,io46_mode_write
    LD A,(HL)
    CP 62
    JR NZ,io46_mode_write
    LD E,22
    INC HL
    DEC BC
io46_mode_write:
    LD A,E
    OR D
    LD E,A
    JR io46_mode_layer
io46_mode_read:
    LD A,D
    ADD A,A
    OR E
    LD E,A
io46_mode_layer:
    CALL io46_mode_space
    LD A,B
    OR C
    JR Z,io46_mode_ready
    LD A,B
    OR A
    JR NZ,io46_mode_raw_length
    LD A,C
    CP 4
    JR C,io46_bad_mode
io46_mode_raw_length:
    PUSH DE
    LD DE,io46_raw_text
    PUSH BC
    LD B,4
io46_mode_raw:
    LD A,(DE)
    CP (HL)
    JR NZ,io46_mode_raw_bad
    INC HL
    INC DE
    DJNZ io46_mode_raw
    POP BC
    POP DE
    DEC BC
    DEC BC
    DEC BC
    DEC BC
    LD A,B
    CP 255
    JR Z,io46_bad_mode
    CALL io46_mode_space
    LD A,B
    OR C
    JR NZ,io46_bad_mode
io46_mode_ready:
    LD A,E
    OR A
    RET
io46_mode_raw_bad:
    POP BC
    POP DE
io46_bad_mode:
    LD A,22
    SCF
    RET
io46_mode_space:
    LD A,B
    OR C
    RET Z
    LD A,(HL)
    CP 32
    JR Z,io46_mode_space_next
    CP 9
    RET C
    CP 14
    RET NC
io46_mode_space_next:
    INC HL
    DEC BC
    JR io46_mode_space
