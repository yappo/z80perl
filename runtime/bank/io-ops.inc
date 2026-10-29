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
    XOR A
    LD (I49_SKIP_UNDEF),A
    LD A,(X32_OP)
    CP 145
    JR Z,io49_numeric_arguments
    CP 146
    JR NZ,io49_dispatch_ready
io49_numeric_arguments:
    CALL io49_cast_argument
    RET C
    OR A
    RET NZ
    CALL io49_read_target
    RET C
    CALL warning41_numeric_pair
    RET C
    OR A
    RET NZ
    CALL io49_check_length
    RET C
    OR A
    RET NZ
    LD HL,0
    LD (I49_CAST_OP),HL
    LD (I49_CAST_OP+2),HL
    LD A,1
    LD (I49_SKIP_UNDEF),A
io49_dispatch_ready:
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

; Freeze the converted handle identity on the operand stack before numeric
; warnings. pp_rv2gv does not retain the GV: if a hook destroys that GV,
; pp_read observes an unopened handle. The internal IV owns no GV or IO.
I49_CAST_OP EQU 0xC778
I49_SKIP_UNDEF EQU 0xC77C
I49_TARGET_READY EQU 0xC77D
io49_cast_argument:
    LD HL,(I49_CAST_OP)
    LD DE,(X32_CURRENT)
    OR A
    SBC HL,DE
    JR NZ,io49_cast_start
    LD HL,(I49_CAST_OP+2)
    LD DE,(X32_CURRENT+2)
    SBC HL,DE
    JR NZ,io49_cast_start
    XOR A
    RET
io49_cast_start:
    XOR A
    LD (I49_TARGET_READY),A
    CALL io46_begin
    RET C
    XOR A
    CALL run32_string_arg
    RET C
    XOR A
    CALL io46_handle
    RET C
    LD HL,(I46_GLOB)
    LD DE,(I46_GLOB+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,io49_cast_value
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
io49_cast_value:
    CALL n39_from_u32
    CALL n39_make
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    CALL io49_keep_temporary_handle
    RET C
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,X32_START
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_set
    RET C
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    RET C
    LD HL,X32_CURRENT
    LD DE,I49_CAST_OP
    LD BC,4
    LDIR
    LD A,(I46_UNDEF)
    OR A
    RET Z
    XOR A
    LD (I46_DIAG_KIND),A
    LD A,82
    CALL io46_warning
    RET C
    OR A
    RET Z
    ; io46_warning has just written the ordinary failed-I/O continuation.
    ; This warning instead resumes argument conversion, before any transfer.
    LD A,8
    LD (VC_ITEM+11),A
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_write
    RET C
    LD A,1
    OR A
    RET
; READ/SEEK's argument zero is the internal IV from the preflight above.
; Namespace identities are never reused; a dead handle cannot alias a new one.
io49_saved_handle:
    XOR A
    LD (I46_UNDEF),A
    LD (I46_CREATE),A
    LD HL,0
    LD (I46_GLOB),HL
    LD (I46_GLOB+2),HL
    XOR A
    CALL run32_string_arg
    RET C
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD A,(HL)
    POP HL
    POP DE
    CP V32_AV
    JR NZ,io49_saved_identity
    PUSH DE
    PUSH HL
    LD HL,0
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),HL
    POP HL
    POP DE
    CALL av32_get
    RET C
io49_saved_identity:
    CALL n39_load
    RET C
    LD HL,(N39_R)
    LD DE,(N39_R+2)
    LD (I46_TARGET),HL
    LD (I46_TARGET+2),DE
    LD A,H
    OR L
    OR D
    OR E
    JP Z,io46_absent
    CALL sv32_view
    JP C,io46_absent
    LD A,(HL)
    CP V32_IO
    JP Z,io46_handle_io
    CP V32_GV
    JP Z,io46_gv_ready
    JP io46_absent
; A returned temporary RV has no pad/container owner. Perl's mortal list
; retains it to the end of the statement; keep that owner in an internal AV
; beside the weak converted identity. Lexical RVs stay weak during warnings.
io49_keep_temporary_handle:
    XOR A
    CALL run32_string_arg
    RET C
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_RV
    JR NZ,io49_no_temporary_handle
    CALL io49_single_owner
    JR NZ,io49_no_temporary_handle
    CALL av32_new
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    LD HL,X32_RESULT
    LD DE,A32_VALUE
    LD BC,4
    LDIR
    LD HL,0
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),HL
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL av32_set
    RET C
    XOR A
    CALL run32_string_arg
    RET C
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,1
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL av32_set
    RET C
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    XOR A
    RET
io49_no_temporary_handle:
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    XOR A
    RET
io49_cast_resume:
    LD HL,HK32_VALUE
    CALL sv32_clear_owner
    RET C
    XOR A
    LD (I49_TARGET_READY),A
    LD HL,HK32_RESUME_OP
    LD DE,I49_CAST_OP
    LD BC,4
    LDIR
    LD HL,HK32_RESUME_OP
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    LD A,1
    OR A
    RET
; Perl clears an undefined read destination before converting its length.
io49_read_target:
    LD A,(I49_TARGET_READY)
    OR A
    RET NZ
    INC A
    LD (I49_TARGET_READY),A
    LD A,(X32_OP)
    CP 145
    RET NZ
    CALL io46_begin
    RET C
    LD A,1
    CALL run32_string_arg
    RET C
    LD A,1
    CALL alias32_resolve
    RET C
    LD (I46_TARGET),HL
    LD (I46_TARGET+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    OR A
    RET NZ
    LD HL,0
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD (V32_SOURCE_ID),HL
    LD (V32_SOURCE_ID+2),DE
    LD HL,(I46_TARGET)
    LD DE,(I46_TARGET+2)
    CALL sv32_assign
    RET C
    LD HL,X32_RESULT
    JP sv32_clear_owner
io49_check_length:
    LD A,(X32_OP)
    CP 145
    JR NZ,io49_no_negative
    CALL io46_begin
    RET C
    LD A,2
    CALL run32_string_arg
    RET C
    CALL io46_integer
    JR C,io49_no_negative
    OR A
    JP NZ,io46_negative_length
io49_no_negative:
    XOR A
    RET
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
