; Error diagnostics run after the attempted operation. A warning hook
; resumes the error return, never repeats an I/O transfer. Its managed
; frame stores the argument-stack boundary and the next diagnostic stage.
I46_UNDEF EQU 0xCF68
I46_DIAG_STAGE EQU 0xCF69
I46_DIAG_KIND EQU 0xCF6A
I46_SAVED_START EQU 0xCF6C
I46_FATAL_TEXT EQU 0xCF70
io46_file_error:
    LD (I46_ERRNO),A
    XOR A
    LD (I46_DIAG_STAGE),A
    LD HL,X32_START
    LD DE,I46_SAVED_START
    LD BC,4
    LDIR
io46_error_next:
    LD A,(I46_DIAG_STAGE)
    OR A
    JR NZ,io46_error_handle
    INC A
    LD (I46_DIAG_STAGE),A
    LD A,(I49_SKIP_UNDEF)
    OR A
    JR NZ,io46_error_handle
    LD A,(I46_UNDEF)
    OR A
    JR Z,io46_error_handle
    LD A,(X32_OP)
    CP 143
    JR Z,io46_error_handle
    CP 150
    JR Z,io46_undefined_print
    XOR A
    LD (I46_DIAG_KIND),A
    LD A,82
    CALL io46_warning
    RET C
    OR A
    RET NZ
io46_error_handle:
    LD A,(I46_DIAG_STAGE)
    CP 2
    JP NC,io46_error_return
    LD A,2
    LD (I46_DIAG_STAGE),A
    LD A,(I46_ERRNO)
    CP 9
    JP NZ,io46_error_return
    LD A,(X32_OP)
    CP 144
    JP Z,io46_error_return
    CP 148
    JP Z,io46_error_return
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    LD A,H
    OR L
    OR D
    OR E
    LD A,1
    JR Z,io46_warning_handle_kind
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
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
    LD A,2
    JR Z,io46_warning_handle_kind
    LD A,(X32_OP)
    CP 151
    JR Z,io47_warning_read_direction
    CP 145
    LD A,3
    JR NZ,io46_warning_handle_kind
io47_warning_read_direction:
    LD A,4
io46_warning_handle_kind:
    LD (I46_DIAG_KIND),A
    CP 1
    LD A,22
    JR Z,io46_warning_handle_category
    LD A,(I46_DIAG_KIND)
    CP 2
    LD A,12
    JR Z,io46_warning_handle_category
    LD A,10
io46_warning_handle_category:
    CALL io46_warning
    RET C
    OR A
    RET NZ
io46_error_return:
    LD A,(I46_ERRNO)
    OR A
    CALL NZ,io46_set_errno
    LD A,(X32_OP)
    CP 147
    JR Z,io46_error_tell
    CP 148
    JP Z,io46_true
    CP 151
    JP Z,io47_readline_error_return
    CP 144
    JR Z,io46_error_false
    CP 146
    JR Z,io46_error_false
    LD HL,0
    LD DE,0
    JP run32_string_return
io46_error_tell:
    LD HL,-1
    JP run32_string_number
io46_error_false:
    LD HL,0
    JP io46_eof_result
io46_undefined_print:
    LD HL,io46_undefined_symbol_text
    JP io46_fatal_message
io46_warning:
    CALL warning41_enabled
    RET C
    OR A
    RET Z
    DEC A
    LD (X32_DIAG_FATAL),A
    CALL io46_message_begin
    RET C
    LD A,(I46_DIAG_KIND)
    OR A
    JR Z,io46_warning_undef_text
    CP 3
    JR NC,io46_warning_direction
    CALL io46_operation_text
    LD A,(I46_DIAG_KIND)
    CP 1
    LD HL,io46_unopened_text
    JR Z,io46_warning_suffix_name
    LD HL,io46_closed_text
io46_warning_suffix_name:
    CALL io46_text
    CALL io46_warning_glob_name
    RET C
    JP io46_message_end
io46_warning_direction:
    LD HL,io46_filehandle_text
    CALL io46_text
    CALL io46_warning_glob_name
    RET C
    LD A,(I46_DIAG_KIND)
    CP 3
    LD HL,io46_input_text
    JR Z,io46_warning_direction_end
    LD HL,io46_output_text
io46_warning_direction_end:
    CALL io46_text
    JP io46_message_end
io46_warning_undef_text:
    LD HL,io46_undef_text
    CALL io46_text
    LD HL,0
    LD (WN41_NAME),HL
    LD (WN41_NAME+2),HL
    LD HL,(X32_OP+8)
    LD DE,(X32_OP+10)
    CALL op32_view
    RET C
    CALL warning41_operand_node
    RET C
    LD HL,(WN41_NAME)
    LD DE,(WN41_NAME+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,io46_warning_cast
    PUSH DE
    PUSH HL
    LD A,32
    CALL exception32_emit_byte
    POP HL
    POP DE
    CALL scalar32_print_buffer
    RET C
io46_warning_cast:
    LD HL,io46_cast_text
    CALL io46_text
    JP io46_message_end
io46_warning_glob_name:
    LD HL,(I46_GLOB)
    LD DE,(I46_GLOB+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL sv32_view
    RET C
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    PUSH DE
    PUSH HL
    LD A,32
    CALL exception32_emit_byte
    POP HL
    POP DE
    JP scalar32_print_buffer
io46_operation_text:
    LD A,(X32_OP)
    CP 2
    JR NZ,io47_operation_text_file
    LD HL,io46_print_text
    JP io46_text
io47_operation_text_file:
    SUB 143
    LD L,A
    LD H,0
    ADD HL,HL
    LD DE,io46_operation_names
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    JP io46_text
io46_message_begin:
    CALL diagnostic32_location
    RET C
    CALL hook32_lookup
    RET C
    LD A,(X32_DIAG_FATAL)
    OR A
    JR Z,io46_message_warn
    CALL exception32_begin_message
    JR io46_message_sink
io46_message_warn:
    CALL hook32_capture
io46_message_sink:
    RET C
    LD A,0xF1
    LD (S32_PORT),A
    LD A,(EX32_CAPTURE)
    OR A
    JR Z,io46_message_ready
    XOR A
    LD (S32_PORT),A
io46_message_ready:
    XOR A
    RET
io46_message_end:
    CALL diagnostic32_suffix_only
    RET C
io48_message_after_suffix:
    LD A,(EX32_CAPTURE)
    OR A
    CALL NZ,exception32_end_message
    RET C
    CALL hook32_start
    RET C
    OR A
    JR NZ,io46_hook_started
    LD A,(X32_DIAG_FATAL)
    OR A
    RET Z
    CALL exception32_uncaught_die
    RET C
    LD A,MM_E_DIE
    SCF
    RET
io46_hook_started:
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_length
    RET C
    LD A,H
    OR L
    DEC HL
    JR NZ,io46_hook_last
    DEC DE
io46_hook_last:
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_read
    RET C
    ; Kind 5 already belongs to the array-length warning continuation.
    LD A,HK32_CONT_IO
    LD (VC_ITEM+11),A
    LD HL,I46_SAVED_START
    LD DE,VC_ITEM+12
    LD BC,4
    LDIR
    LD A,(I46_ERRNO)
    LD (VC_ITEM+16),A
    LD A,(I46_DIAG_STAGE)
    LD (VC_ITEM+17),A
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_write
    RET C
    LD A,1
    OR A
    RET
io46_hook_resume:
    LD HL,HK32_ROW+12
    LD DE,X32_START
    LD BC,4
    LDIR
    LD HL,HK32_ROW+12
    LD DE,I46_SAVED_START
    LD BC,4
    LDIR
    LD A,(HK32_ROW+16)
    LD (I46_ERRNO),A
    LD A,(HK32_ROW+17)
    LD (I46_DIAG_STAGE),A
    ; Only the uninitialized-value warning has another diagnostic left.
    ; Its original converted handle was absent, even if the hook assigned it.
    LD HL,0
    LD (I46_GLOB),HL
    LD (I46_GLOB+2),HL
    LD (I46_IO),HL
    LD (I46_IO+2),HL
    LD HL,HK32_VALUE
    CALL sv32_clear_owner
    RET C
    CALL io46_error_next
    RET C
    LD A,1
    OR A
    RET
io46_fatal_message:
    LD (I46_FATAL_TEXT),HL
    LD A,1
    LD (X32_DIAG_FATAL),A
    CALL io46_message_begin
    RET C
    LD HL,(I46_FATAL_TEXT)
    CALL io46_text
    JP io46_message_end
io46_text:
    LD A,(HL)
    OR A
    RET Z
    CALL exception32_emit_byte
    INC HL
    JR io46_text
io46_operation_names:
    DW io46_open_text,io46_close_text,io46_read_text,io46_seek_text,io46_tell_text,io46_eof_text,io46_binmode_text,io46_print_text,io47_readline_text,io47_select_text
io46_open_text:
    DB "open",0
io46_close_text:
    DB "close",0
io46_read_text:
    DB "read",0
io46_seek_text:
    DB "seek",0
io46_tell_text:
    DB "tell",0
io46_eof_text:
    DB "eof",0
io46_binmode_text:
    DB "binmode",0
io46_print_text:
    DB "print",0
io46_unopened_text:
    DB "() on unopened filehandle",0
io46_closed_text:
    DB "() on closed filehandle",0
io46_filehandle_text:
    DB "Filehandle",0
io46_input_text:
    DB " opened only for input",0
io46_output_text:
    DB " opened only for output",0
io46_undef_text:
    DB "Use of uninitialized value",0
io46_cast_text:
    DB " in ref-to-glob cast",0
io46_undefined_symbol_text:
    DB "Can't use an undefined value as a symbol reference",0
io46_negative_length_text:
    DB "Negative length",0
io46_offset_text:
    DB "Offset outside string",0

io46_unknown_mode:
    LD A,1
    LD (X32_DIAG_FATAL),A
    CALL io46_message_begin
    RET C
    LD HL,io46_unknown_mode_text
    CALL io46_text
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL scalar32_print
    RET C
    LD A,39
    CALL exception32_emit_byte
    JP io46_message_end
io46_unknown_mode_text:
    DB "Unknown open() mode '",0

; util.c mess_sv appends the current input GV's counter. Keeping the IDs
; weak prevents diagnostic bookkeeping from keeping a file open.
I49_DIAG_LINES EQU 0xEE60
I49_DIAG_ARGV EQU 0xEE68
io49_input_suffix:
    LD A,1
    CALL io47_root_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL sv32_view
    RET C
    PUSH HL
    INC HL
    LD A,(HL)
    AND 1
    LD (I49_DIAG_ARGV),A
    POP HL
    CALL sv32_payload_id
    LD BC,(IO46_BUF)
    PUSH BC
    LD BC,(IO46_BUF+2)
    PUSH BC
    LD (IO46_BUF),HL
    LD (IO46_BUF+2),DE
    CALL io46_state_pointer
    PUSH AF
    LD DE,44
    ADD HL,DE
    LD DE,I49_DIAG_LINES
    LD BC,8
    LDIR
    POP AF
    POP HL
    LD (IO46_BUF+2),HL
    POP HL
    LD (IO46_BUF),HL
    RET C
    LD HL,I49_DIAG_LINES
    LD B,8
    XOR A
io49_any_line:
    OR (HL)
    INC HL
    DJNZ io49_any_line
    RET Z
    LD HL,io49_input_open
    CALL io46_text
    LD A,(I49_DIAG_ARGV)
    OR A
    JR NZ,io49_input_name_done
    LD HL,(I49_LAST_GV)
    LD DE,(I49_LAST_GV+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,io49_input_name_done
    CALL sv32_view
    RET C
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    CALL scalar32_print_buffer
    RET C
io49_input_name_done:
    LD HL,io49_rs_name
    LD DE,S32_BYTES
    LD BC,2
    LDIR
    LD HL,S32_BYTES
    LD BC,2
    CALL io47_global
    RET C
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_PV
    JR NZ,io49_input_chunk
    LD HL,(S32_CACHE+16)
    DEC HL
    LD A,H
    OR L
    LD HL,(S32_CACHE+18)
    OR H
    OR L
    JR NZ,io49_input_chunk
    CALL scalar32_pv_range
    RET C
    CALL warning41_mask_byte
    RET C
    CP 10
    JR NZ,io49_input_chunk
    LD HL,io49_input_line
    JR io49_input_counter
io49_input_chunk:
    LD HL,io49_input_chunk_text
io49_input_counter:
    CALL io46_text
    LD HL,I49_DIAG_LINES
    LD DE,N39_A
    LD BC,8
    LDIR
    XOR A
    LD (N39_A+8),A
    CALL n39_format
    RET C
    LD HL,S32_BYTES
    LD BC,(S32_LOCAL_LENGTH)
io49_input_digit:
    LD A,B
    OR C
    RET Z
    LD A,(HL)
    CALL exception32_emit_byte
    INC HL
    DEC BC
    JR io49_input_digit
io49_input_open:
    DB ", <",0
io49_input_line:
    DB "> line ",0
io49_input_chunk_text:
    DB "> chunk ",0
io49_rs_name:
    DB "$/"

io47_readline_text:
    DB "readline",0
io47_select_text:
    DB "select",0
