; Fixed string arguments remain individual scalar roots. Dynamic JOIN keeps
; its separator scalar and applies list context only to the following list.
semantic32_scalar_arg:
    CALL semantic32_first
    RET C
    LD HL,1
    LD (CC32_SEM+12),HL
    DEC HL
    LD (CC32_SEM+14),HL
    LD HL,CC32_SEM+8
    LD DE,CC32_SEM+24
    LD BC,4
    LDIR
    XOR A
    JP context32_sem
semantic32_string_args:
    CALL semantic32_first
    RET C
    LD HL,2
    CALL semantic32_right
    RET C
semantic32_string_args_append:
    LD HL,CC32_SEM+12
    CALL source32_increment
    RET C
    JP semantic32_combine
semantic32_join_args:
    CALL semantic32_first
    RET C
    LD HL,2
    CALL semantic32_right
    RET C
    LD HL,(CC32_RIGHT+8)
    LD DE,(CC32_RIGHT+10)
    LD A,3
    CALL context32_set
    RET C
    JP semantic32_string_args_append
semantic32_length:
    CALL semantic32_second
    RET C
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    LD A,(HL)
    CP 54
    JP Z,semantic32_syntax
    XOR A
    CALL context32_sem
    RET C
    JR semantic32_length_build
semantic32_length_default:
    CALL semantic32_default
    RET C
semantic32_length_build:
    LD A,88
    JP semantic32_reference_append
; A=89 index or 90 substr; HL=RHS argument position.
semantic32_string_fixed:
    LD (CC32_COLLECTION_KIND),A
    CALL semantic32_rhs
    RET C
    LD HL,(CC32_SEM+14)
    LD A,H
    OR L
    JP NZ,semantic32_syntax
    LD HL,(CC32_SEM+12)
    LD A,H
    OR A
    JP NZ,semantic32_syntax
    LD A,L
    CP 2
    JP C,semantic32_syntax
    LD A,(CC32_COLLECTION_KIND)
    CP 89
    LD A,L
    JR NZ,semantic32_substr_count
    CP 4
    JP NC,semantic32_syntax
    JR semantic32_string_fixed_build
semantic32_substr_count:
    CP 5
    JP NC,semantic32_syntax
    CP 4
    JR NZ,semantic32_string_fixed_build
    CALL semantic32_vivify
    RET C
semantic32_string_fixed_build:
    LD A,(CC32_COLLECTION_KIND)
    CALL semantic32_setup
    LD HL,CC32_SEM+12
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    JP semantic32_append
semantic32_join:
    CALL semantic32_rhs
    RET C
    CALL semantic32_prepend_mark
    RET C
    LD A,91
    JP semantic32_reference_append
semantic32_syntax:
    LD A,MM_E_SYNTAX
    SCF
    RET
; Only direct assignment rejects a constant first argument while compiling.
; Argument/ref/iterator aliases defer readonly checks until an actual write.
semantic32_check_assignment:
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    LD A,(HL)
    CP 123
    JR Z,semantic32_check_substr_assignment
    CP 90
    JR Z,semantic32_check_substr_assignment
    XOR A
    RET
semantic32_check_substr_assignment:
    LD DE,8
    ADD HL,DE
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD H,B
    LD L,C
    CALL op32_view
    RET C
    LD A,(HL)
    CP O32_DRAFT_IV
    JP Z,semantic32_unsupported_target
    CP 1
    JP Z,semantic32_unsupported_target
    XOR A
    RET
