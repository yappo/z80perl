; Kept in the diagnostic ROM group: literal pointers do not cross banks.
hints40_diagnostic:
    LD A,(M32_ERROR)
    CP MM_E_STRICT_SUBS
    JR Z,hints40_bareword_diagnostic
    LD A,(HH40_COPY_WATCH)
    OR A
    CALL NZ,hints40_not_imported_warning
    LD HL,hints40_vars_prefix
    CALL machine32_text
    CALL hints40_print_variable
    LD HL,hints40_vars_middle
    CALL machine32_text
    CALL hints40_print_variable
    LD HL,hints40_vars_suffix
    JP machine32_message
hints40_print_variable:
    LD A,(M32_FUNCTION_QUALIFIED)
    CALL exception32_emit_byte
hints40_print_name:
    LD HL,(M32_FUNCTION_NAME)
    LD DE,(M32_FUNCTION_NAME+2)
    JP scalar32_print
hints40_bareword_diagnostic:
    LD HL,hints40_subs_prefix
    CALL machine32_text
    CALL hints40_print_name
    LD HL,hints40_subs_suffix
    JP machine32_message
hints40_vars_prefix:
    DB 'Global symbol "',0
hints40_vars_middle:
    DB '" requires explicit package name (did you forget to declare "my ',0
hints40_vars_suffix:
    DB '"?)',0
hints40_subs_prefix:
    DB 'Bareword "',0
hints40_subs_suffix:
    DB '" not allowed while "strict subs" in use',0
hints40_error_footer:
    LD A,(M32_FLAGS)
    OR A
    RET NZ
    LD A,(M32_ERROR)
    CP 60
    JR Z,hints40_print_footer
    CP 57
    JR Z,hints40_print_footer
    CP 58
    JR Z,hints40_print_footer
    CP MM_E_STRICT_VARS
    JR Z,hints40_print_footer
    CP MM_E_STRICT_SUBS
    RET NZ
hints40_print_footer:
    LD HL,hints40_execution_prefix
    CALL machine32_text
    LD HL,(M32_FILE)
    LD DE,(M32_FILE+2)
    CALL scalar32_print_buffer
    LD HL,hints40_execution_suffix
    JP machine32_text
hints40_execution_prefix:
    DB 'Execution of ',0
hints40_execution_suffix:
    DB ' aborted due to compilation errors.',10,0
hints40_refs_diagnostic:
    LD HL,(M32_FUNCTION_NAME)
    LD DE,(M32_FUNCTION_NAME+2)
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    OR A
    JR Z,hints40_undefined_reference
    LD HL,hints40_refs_prefix
    CALL machine32_text
    CALL hints40_print_ref_name
    LD HL,hints40_refs_middle
    CALL machine32_text
    LD A,(M32_FUNCTION_QUALIFIED)
    LD HL,hints40_scalar_text
    CP 36
    JR Z,hints40_refs_type
    LD HL,hints40_array_text
    CP 64
    JR Z,hints40_refs_type
    LD HL,hints40_hash_text
    CP 37
    JR Z,hints40_refs_type
    LD HL,hints40_symbol_text
    CP 42
    JR Z,hints40_refs_type
    LD HL,hints40_subroutine_text
hints40_refs_type:
    CALL machine32_text
    LD HL,hints40_refs_suffix
    JP machine32_message
hints40_refs_prefix:
    DB 'Can',39,'t use string ("',0
hints40_refs_middle:
    DB ') as ',0
hints40_refs_suffix:
    DB ' ref while "strict refs" in use',0
hints40_scalar_text:
    DB 'a SCALAR',0
hints40_array_text:
    DB 'an ARRAY',0
hints40_hash_text:
    DB 'a HASH',0
hints40_symbol_text:
    DB 'a symbol',0
hints40_subroutine_text:
    DB 'a subroutine',0

hints40_version_diagnostic:
    LD HL,hints40_version_new_text
    CP 53
    JP Z,machine32_message
    LD HL,hints40_version_old_text
    CP 54
    JP Z,machine32_message
    LD HL,hints40_version_down_text
    JP machine32_message
hints40_version_new_text:
    DB 'use VERSION of 5.39 or above is not permitted while another use VERSION is in scope',0
hints40_version_old_text:
    DB 'use VERSION is not permitted while another use VERSION of 5.39 or above is in scope',0
hints40_version_down_text:
    DB 'Downgrading a use VERSION declaration to below v5.11 is not permitted',0

hints40_print_ref_name:
    LD A,(S32_CACHE)
    CP V32_PV
    JR NZ,hints40_print_ref_number
    CALL scalar32_pv_range
    RET C
    LD HL,(S32_LENGTH)
    LD DE,(S32_LENGTH+2)
    LD A,D
    OR E
    OR H
    JR NZ,hints40_print_ref_truncated
    LD A,L
    CP 33
    JR NC,hints40_print_ref_truncated
    CALL scalar32_print_buffer_range
    LD HL,hints40_quote_text
    JP machine32_text
hints40_print_ref_number:
    CALL hints40_print_name
    LD HL,hints40_quote_text
    JP machine32_text
hints40_print_ref_truncated:
    LD HL,32
    LD (S32_LENGTH),HL
    LD HL,0
    LD (S32_LENGTH+2),HL
    CALL scalar32_print_buffer_range
    LD HL,hints40_truncated_text
    JP machine32_text
hints40_quote_text:
    DB '"',0
hints40_truncated_text:
    DB '"...',0
hints40_undefined_reference:
    LD HL,hints40_undefined_prefix
    CALL machine32_text
    LD A,(M32_FUNCTION_QUALIFIED)
    LD HL,hints40_undefined_scalar
    CP 36
    JR Z,hints40_undefined_type
    LD HL,hints40_undefined_array
    CP 64
    JR Z,hints40_undefined_type
    LD HL,hints40_undefined_hash
hints40_undefined_type:
    CALL machine32_text
    LD HL,hints40_undefined_suffix
    JP machine32_message
hints40_undefined_prefix:
    DB 'Can',39,'t use an undefined value as ',0
hints40_undefined_scalar:
    DB 'a SCALAR',0
hints40_undefined_array:
    DB 'an ARRAY',0
hints40_undefined_hash:
    DB 'a HASH',0
hints40_undefined_suffix:
    DB ' reference',0

hints40_not_imported_warning:
    LD HL,hints40_warning_prefix
    CALL machine32_text
    CALL hints40_print_variable
    LD HL,hints40_warning_suffix
    LD A,(M32_ERROR)
    PUSH AF
    XOR A
    LD (M32_ERROR),A
    CALL machine32_message
    POP AF
    LD (M32_ERROR),A
    RET
hints40_warning_prefix:
    DB 'Variable "',0
hints40_warning_suffix:
    DB '" is not imported',0

prototype42_diagnostic:
    LD HL,prototype42_few_text
    CP 57
    JR Z,prototype42_diagnostic_prefix
    LD HL,prototype42_many_text
prototype42_diagnostic_prefix:
    CALL machine32_text
    LD HL,(M32_FUNCTION_NAME)
    LD DE,(M32_FUNCTION_NAME+2)
    CALL caller32_named_name
    RET C
    PUSH DE
    PUSH HL
    CALL scalar32_print
    POP HL
    POP DE
    PUSH AF
    CALL sv32_release
    POP AF
    RET C
    LD HL,prototype42_error_end
    JP machine32_message
prototype42_few_text:
    DB 'Not enough arguments for ',0
prototype42_many_text:
    DB 'Too many arguments for ',0
prototype42_error_end:
    DB 0
