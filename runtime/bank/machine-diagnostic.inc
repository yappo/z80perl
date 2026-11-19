; Translate a stopped machine's status on the Z80. Keep the original compiler
; or execution context intact; formatting uses reserved RAM page 12.
M32_LINE EQU 0xE7C0
M32_FILE EQU 0xE7C4
M32_OWNER EQU 0xE7C8
M32_LOCATION EQU 0xE7CC
M32_KIND EQU 0xE7D0
M32_FLAGS EQU 0xE7D1
M32_FUNCTION_QUALIFIED EQU 0xE7D2
M32_FUNCTION_NAME EQU 0xE7D4
machine32_diagnostic:
    LD HL,(M32_MODULE_PAGE)
    LD A,H
    OR L
    JR Z,machine32_diagnostic_current
    CALL exec32_mapping
    PUSH HL
    CALL module32_map
    LD A,(ML32_DIAG_DONE)
    POP HL
    PUSH AF
    CALL exec32_map
    POP AF
    OR A
    RET NZ
machine32_diagnostic_current:
    LD A,(M32_ERROR)
    CP MM_E_EXIT
    RET Z
    CP MM_E_DIE
    RET Z
    LD HL,1
    LD (M32_LINE),HL
    DEC HL
    LD (M32_LINE+2),HL
    LD (M32_LOCATION),HL
    LD (M32_LOCATION+2),HL
    LD (M32_FILE),HL
    LD (M32_FILE+2),HL
    LD (M32_FUNCTION_NAME),HL
    LD (M32_FUNCTION_NAME+2),HL
    LD (M32_KIND),HL
    LD HL,M32_UNIT
    LD DE,M32_OWNER
    LD BC,4
    LDIR
    LD A,(M32_PHASE)
    CP 1
    JR Z,machine32_compile_location
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,machine32_compile_location
    CALL exec32_view
    JR C,machine32_format_error
    LD A,(X32_OP)
    LD (M32_KIND),A
    LD A,(X32_OP+2)
    LD (M32_FLAGS),A
    LD HL,X32_UNIT_ID
    LD DE,M32_OWNER
    LD BC,4
    LDIR
    LD HL,X32_OP+20
    LD DE,M32_LOCATION
    LD BC,4
    LDIR
    LD A,(M32_ERROR)
    CP MM_E_STRICT_REFS
    JR NZ,machine40_other_error
    CALL hints40_capture_ref_error
    JR machine32_read_location
machine40_other_error:
    CP 46
    JR Z,machine34_capture_message
    CP 47
    JR Z,machine34_capture_message
    CP MM_E_UNDEFINED_SUB
    JR NZ,machine32_read_location
    CALL symbolref32_diagnostic_name
    JR machine32_read_location
machine34_capture_message:
    CALL inheritance34_message_buffer
    JR machine32_read_location
machine32_compile_location:
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,machine32_filename
    CALL compile32_view
    JR C,machine32_format_error
    LD HL,(CC42_ERRORS)
    LD DE,(CC42_ERRORS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,machine42_compile_detail
    CALL prototype42_list_diagnostics
    RET C
    OR A
    RET Z
    ; A later syntax/resource error must not be hidden by earlier arity errors.
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    CALL compile32_view
    RET C
machine42_compile_detail:
    CALL hints40_capture_error
    LD A,(CC32_DIAGNOSTIC_KIND)
    LD (M32_KIND),A
    LD HL,CC32_LINE
    LD DE,M32_LINE
    LD BC,4
    LDIR
    LD HL,CC32_TOKEN_LOCATION
    LD DE,M32_LOCATION
    LD BC,4
    LDIR
machine32_read_location:
    LD HL,(M32_LOCATION)
    LD DE,(M32_LOCATION+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,machine32_filename
    CALL location32_view
    JR C,machine32_filename
    LD DE,4
    ADD HL,DE
    LD DE,M32_LINE
    LD BC,4
    LDIR
    LD DE,28
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR Z,machine32_filename
    LD (M32_FILE),HL
    LD (M32_FILE+2),DE
    JP machine32_format_error
machine32_filename:
    LD HL,(M32_OWNER)
    LD DE,(M32_OWNER+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,machine32_format_error
    CALL unit32_view
    JR C,machine32_format_error
    LD DE,28
    ADD HL,DE
    LD DE,M32_FILE
    LD BC,4
    LDIR
machine32_format_error:
    LD HL,12
    CALL exec32_map
    LD A,0xF1
    LD (S32_PORT),A
    LD A,(EX32_CAPTURE)
    OR A
    JR Z,machine32_sink_ready
    XOR A
    LD (S32_PORT),A
machine32_sink_ready:
    LD A,(M32_ERROR)
    CP MM_E_UNDEFINED_SUB
    JR Z,machine32_undefined
    CP MM_E_LOOP_OUTSIDE
    JR Z,machine32_loop_outside
    CP V32_E_TYPE
    JR Z,machine32_type_error
    CP MM_E_UNSUPPORTED
    JR NZ,machine32_status_message
    LD A,(M32_KIND)
    CP 1
    LD HL,machine32_target_text
    JR Z,machine32_message
    LD A,MM_E_UNSUPPORTED
machine32_status_message:
    CP 57
    JP Z,prototype42_diagnostic
    CP 58
    JP Z,prototype42_diagnostic
    CP 56
    JR NC,machine40_status_regular
    CP 53
    JP NC,hints40_version_diagnostic
machine40_status_regular:
    CP MM_E_UNDEF_ACTIVE
    LD HL,machine59_undef_active_text
    JP Z,machine32_message
    CP MM_E_STRICT_REFS
    JP Z,hints40_refs_diagnostic
    CP MM_E_STRICT_VARS
    JP Z,hints40_diagnostic
    CP MM_E_STRICT_SUBS
    JP Z,hints40_diagnostic
    CP MM_E_REGEX
    LD HL,machine36_regex_text
    JP Z,machine32_message
    CP 46
    JP Z,inheritance34_diagnostic
    CP 47
    JP Z,universal34_diagnostic
    LD HL,machine32_internal_text
    CP 46
    JR NC,machine32_message
    ADD A,A
    LD E,A
    LD D,0
    LD HL,machine32_messages
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    JR machine32_message
machine32_type_error:
    LD HL,machine32_numeric_text
    LD A,(M32_KIND)
    CP 77
    LD HL,machine59_array_reference_text
    JR Z,machine32_message
    CP 78
    LD HL,machine59_hash_reference_text
    JR Z,machine32_message
    LD HL,machine32_numeric_text
    CP 73
    JR C,machine32_message
    CP 88
    JR NC,machine32_message
    LD HL,machine32_reference_text
    JR machine32_message
machine32_undefined:
    LD A,(M32_KIND)
    CP 129
    LD HL,machine32_goto_undefined_text
    JR Z,machine32_undefined_prefix
    LD HL,machine32_undefined_text
machine32_undefined_prefix:
    CALL machine32_text
    LD A,(M32_FUNCTION_QUALIFIED)
    OR A
    JR NZ,machine32_undefined_name
    LD HL,machine32_main_prefix
    CALL machine32_text
machine32_undefined_name:
    LD HL,(M32_FUNCTION_NAME)
    LD DE,(M32_FUNCTION_NAME+2)
    CALL scalar32_print_buffer
    LD A,(M32_KIND)
    CP 129
    LD HL,machine32_empty_text
    JR Z,machine32_message
    LD HL,machine32_called_text
    JR machine32_message
machine32_loop_outside:
    LD HL,machine32_last_text
    LD A,(M32_FLAGS)
    OR A
    JR Z,machine32_message
    LD HL,machine32_next_text
    CP 1
    JR Z,machine32_message
    LD HL,machine32_redo_text
machine32_message:
    CALL machine32_text
    LD HL,machine32_at_text
    CALL machine32_text
    LD HL,(M32_FILE)
    LD DE,(M32_FILE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,machine32_no_filename
    CALL scalar32_print_buffer
    JR machine32_line_number
machine32_no_filename:
    LD HL,machine32_case_text
    CALL machine32_text
machine32_line_number:
    LD HL,machine32_line_text
    CALL machine32_text
    LD HL,M32_LINE
    LD DE,X32_DIAG_LINE
    LD BC,4
    LDIR
    CALL diagnostic32_decimal
    LD HL,machine32_end_text
    CALL machine32_text
    JP hints40_error_footer
machine32_text:
    LD A,(HL)
    OR A
    RET Z
    CALL exception32_emit_byte
    INC HL
    JR machine32_text
machine32_messages:
    DW machine32_internal_text,machine32_capacity_text,machine32_free_text,machine32_range_text
    DW machine32_internal_text,machine32_internal_text,machine32_internal_text,machine32_ids_text
    DW machine32_overflow_text,machine32_numeric_text,machine32_readonly_text,machine32_internal_text
    DW machine32_busy_text,machine32_op_text,machine32_divzero_text,machine32_stack_text
    DW machine32_arguments_text,machine32_scope_text,machine32_mark_text,machine32_substr_text
    DW machine32_return_text,machine32_undefcode_text,machine32_symbolic_text,machine32_unspecified_text
    DW machine32_internal_text,machine32_internal_text,machine32_loop_text,machine32_sort_text
    DW machine32_parser_text,machine32_syntax_text,machine32_internal_text,machine32_lexical_text
    DW machine32_unsupported_text,machine32_internal_text,machine32_internal_text,machine32_internal_text
    DW machine32_input_text,machine32_method_text,machine32_object_text
    DW machine32_missing_module_text,machine32_false_module_text,machine32_reload_text
    DW machine32_goto_outside_text,machine32_goto_eval_text,machine32_local_reference_text,machine32_not_code_reference_text
machine32_not_code_reference_text:
    DB "Not a CODE reference",0
machine59_undef_active_text:
    DB "Can't undef active subroutine",0
machine32_local_reference_text:
    DB "Can't localize through a reference",0
machine32_goto_outside_text:
    DB "Can't goto subroutine outside a subroutine",0
machine32_goto_eval_text:
    DB "Can't goto subroutine from an eval-block",0
machine32_missing_module_text:
    DB "Can't locate requested module in @INC",0
machine32_false_module_text:
    DB "Module did not return a true value",0
machine32_reload_text:
    DB "Attempt to reload failed module aborted",0
machine32_method_text:
    DB "Z80 undefined method",0
machine32_object_text:
    DB "Z80 invalid object or class",0
machine32_internal_text:
    DB "Z80 runtime error",0
machine32_capacity_text:
    DB "Z80 memory capacity error",0
machine32_free_text:
    DB "Z80 invalid memory release",0
machine32_range_text:
    DB "Z80 array index out of range",0
machine32_ids_text:
    DB "Z80 identity space exhausted",0
machine32_overflow_text:
    DB "Z80 metadata overflow",0
machine32_numeric_text:
    DB "Z80 numeric type error",0
machine59_array_reference_text:
    DB "Not an ARRAY reference",0
machine59_hash_reference_text:
    DB "Not a HASH reference",0
machine32_reference_text:
    DB "Z80 reference type error",0
machine32_readonly_text:
    DB "Modification of a read-only value attempted",0
machine32_busy_text:
    DB "Z80 context is busy",0
machine32_op_text:
    DB "Z80 invalid OP",0
machine32_divzero_text:
    DB "Illegal division by zero",0
machine32_stack_text:
    DB "Z80 value stack error",0
machine32_arguments_text:
    DB "Z80 argument error",0
machine32_scope_text:
    DB "Z80 scope stack error",0
machine32_mark_text:
    DB "Z80 mark stack error",0
machine32_substr_text:
    DB "substr outside of string",0
machine32_return_text:
    DB "Can't return outside a subroutine",0
machine32_undefcode_text:
    DB "Can't use an undefined value as a subroutine reference",0
machine32_symbolic_text:
    DB "Z80 unsupported symbolic subroutine reference",0
machine32_unspecified_text:
    DB "Z80 unspecified loop return value; use explicit return",0
machine32_undefined_text:
    DB "Undefined subroutine &",0
machine32_goto_undefined_text:
    DB "Goto undefined subroutine &",0
machine32_empty_text:
    DB 0
machine32_main_prefix:
    DB "main::",0
machine32_called_text:
    DB " called",0
machine32_last_text:
    DB "Can't ",34,"last",34," outside a loop block",0
machine32_next_text:
    DB "Can't ",34,"next",34," outside a loop block",0
machine32_redo_text:
    DB "Can't ",34,"redo",34," outside a loop block",0
machine32_loop_text:
    DB "Z80 loop stack error",0
machine32_sort_text:
    DB "Z80 sort requires list or void context",0
machine32_parser_text:
    DB "Z80 parser stack error",0
machine32_syntax_text:
    DB "Z80 syntax error",0
machine32_lexical_text:
    DB "Z80 lexical error",0
machine32_unsupported_text:
    DB "Z80 unsupported syntax",0
machine32_target_text:
    DB "Z80 unsupported assignment target",0
machine32_input_text:
    DB "Z80 truncated source input",0
machine32_at_text:
    DB " at ",0
machine32_case_text:
    DB "case.pl",0
machine32_line_text:
    DB " line ",0
machine32_end_text:
    DB 46,10,0

inheritance34_diagnostic:
    LD HL,inheritance34_error_prefix
    CALL machine32_text
    LD HL,(M32_FUNCTION_NAME)
    LD DE,(M32_FUNCTION_NAME+2)
    CALL scalar32_print_buffer
    LD HL,inheritance34_error_suffix
    JP machine32_message
universal34_diagnostic:
    LD HL,(M32_FUNCTION_NAME)
    LD DE,(M32_FUNCTION_NAME+2)
    CALL scalar32_print_buffer
    LD HL,machine32_empty_text
    JP machine32_message
inheritance34_error_prefix:
    DB "Recursive inheritance detected in package '",0
inheritance34_error_suffix:
    DB "'",0

inheritance34_message_buffer:
    LD HL,(X32_CODE_ERROR_NAME)
    LD DE,(X32_CODE_ERROR_NAME+2)
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    LD (M32_FUNCTION_NAME),HL
    LD (M32_FUNCTION_NAME+2),DE
    RET

machine36_regex_text:
    DB "Z80 invalid or unsupported regular expression",0
