io47_bad_separator:
    CP 255
    LD HL,io47_negative_separator_text
    JP Z,io46_fatal_message
    CP 254
    LD HL,io47_zero_separator_text
    JP Z,io46_fatal_message
    CP V32_AV
    LD HL,io47_array_separator_text
    JP Z,io46_fatal_message
    CP V32_HV
    LD HL,io47_hash_separator_text
    JP Z,io46_fatal_message
    CP V32_CV
    LD HL,io47_code_separator_text
    JP Z,io46_fatal_message
    CP V32_GV
    LD HL,io47_glob_separator_text
    JP Z,io46_fatal_message
    LD HL,io47_ref_separator_text
    JP io46_fatal_message
io47_negative_separator_text:
    DB "Setting $/ to a reference to a negative integer is forbidden",0
io47_zero_separator_text:
    DB "Setting $/ to a reference to zero is forbidden",0
io47_array_separator_text:
    DB "Setting $/ to an ARRAY reference is forbidden",0
io47_hash_separator_text:
    DB "Setting $/ to a HASH reference is forbidden",0
io47_code_separator_text:
    DB "Setting $/ to a CODE reference is forbidden",0
io47_glob_separator_text:
    DB "Setting $/ to a GLOB reference is forbidden",0
io47_ref_separator_text:
    DB "Setting $/ to a REF reference is forbidden",0
