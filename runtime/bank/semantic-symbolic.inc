semantic32_dynamic_coderef:
    CALL semantic32_second
    RET C
    XOR A
    CALL context32_sem
    RET C
    LD A,127
    CALL semantic32_setup
    LD HL,NS32_PREFIX
    LD DE,CC32_NODE+24
    LD BC,4
    LDIR
    JP semantic32_append
semantic32_amp_explicit:
    CALL semantic32_first
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_CALLEE_SEM
    LD BC,28
    LDIR
    LD HL,2
    CALL semantic32_refcall_rhs
    RET C
    LD B,1
    JR semantic32_amp_finish
semantic32_amp_implicit:
    CALL semantic32_first
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_CALLEE_SEM
    LD BC,28
    LDIR
    CALL semantic32_clear
    CALL semantic32_refcall_arguments
    RET C
    LD B,0
semantic32_amp_finish:
    PUSH BC
    LD HL,(CC32_CALLEE_SEM+8)
    LD DE,(CC32_CALLEE_SEM+10)
    CALL hints40_called_coderef
    POP BC
    RET C
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    PUSH BC
    CALL op32_view
    POP BC
    RET C
    LD (HL),128
    LD DE,16
    ADD HL,DE
    LD (HL),B
    XOR A
    RET
semantic32_goto:
    CALL semantic32_second
    RET C
    XOR A
    CALL context32_sem
    RET C
    LD A,129
    CALL semantic32_setup
    LD HL,NS32_PREFIX
    LD DE,CC32_NODE+24
    LD BC,4
    LDIR
    JP semantic32_append

semantic32_glob_named:
    CALL semantic32_second
    RET C
    LD A,1
    CALL semantic32_setup
    LD HL,CC32_SEM
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    CALL semantic32_leaf
    RET C
    CALL semantic32_glob_loaded
    RET C
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    INC HL
    INC HL
    SET 0,(HL)
    JP code42_compile_glob
semantic32_glob_dynamic:
    CALL semantic32_second
    RET C
semantic32_glob_loaded:
    XOR A
    CALL context32_sem
    RET C
    LD A,96
    CALL semantic32_setup
    LD HL,NS32_PREFIX
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    JP semantic32_append
semantic32_glob_slot:
    LD A,130
    JP semantic32_binary

semantic32_local_glob:
    CALL semantic32_first
    RET C
    CALL compiler32_hint_block
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    INC HL
    INC HL
    SET 4,(HL)
    XOR A
    RET

semantic32_implicit_array_base:
    LD A,77
    JR semantic32_implicit_base
semantic32_implicit_hash_base:
    LD A,78
semantic32_implicit_base:
    LD (CC32_COLLECTION_KIND),A
    CALL semantic32_second
    RET C
    CALL semantic32_variable_loaded
    RET C
    JP semantic32_reference_base_loaded

semantic32_anon_prototype:
    LD HL,3
    LD BC,1
    JP semantic32_sub_finish

semantic32_defined_code:
    LD A,(CC32_ACTION)
    CP 39
    JR NZ,semantic32_not_defined_code
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    LD A,(HL)
    CP 128
    JR NZ,semantic32_not_defined_code
    PUSH HL
    LD DE,16
    ADD HL,DE
    LD A,(HL)
    POP HL
    OR A
    JR NZ,semantic32_not_defined_code
    LD (HL),131
    CALL hints59_uncalled_coderef
    RET C
    LD A,1
    OR A
    RET
semantic32_not_defined_code:
    XOR A
    RET

semantic32_local_sv:
    LD A,76
    JR semantic32_local_symbolic
semantic32_local_av:
    LD A,77
    JR semantic32_local_symbolic
semantic32_local_hv:
    LD A,78
semantic32_local_symbolic:
    CALL semantic32_deref
    RET C
    CALL compiler32_hint_block
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    INC HL
    INC HL
    SET 4,(HL)
    SET 0,(HL)
    XOR A
    RET

; Dynamic CODE lookup is allowed for \&{name} and goto. An actual &call
; resolves under strict refs. Named CODE references remain unaffected.
hints40_called_coderef:
    CALL op32_view
    RET C
    LD A,(HL)
    CP 127
    JR Z,hints40_called_dynamic
    XOR A
    RET
hints40_called_dynamic:
    INC HL
    INC HL
    SET 0,(HL)
    XOR A
    RET

; HL = former implicit AMP_CALL OP. defined/undef consume its CODE
; reference rather than calling it; undo the strict-refs call annotation
; on the immediate callee only. Calls inside its expression stay checked.
hints59_uncalled_coderef:
    LD DE,8
    ADD HL,DE
    CALL named32_read_id
    CALL op32_view
    RET C
    LD A,(HL)
    CP 127
    JR NZ,hints59_uncalled_done
    INC HL
    INC HL
    RES 0,(HL)
hints59_uncalled_done:
    XOR A
    RET
