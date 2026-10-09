; Object-related syntax only builds ordinary managed OPs on the Z80.
semantic32_bless:
    LD HL,1
    JR semantic32_bless_args
semantic32_bless_call:
    LD HL,2
semantic32_bless_args:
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
    CP 1
    JP C,semantic32_syntax
    CP 3
    JP NC,semantic32_syntax
    LD A,97
    CALL semantic32_setup
    LD HL,CC32_SEM+12
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    JP semantic32_append
semantic32_caller:
    LD HL,1
    JR semantic32_caller_arg
semantic32_caller_call:
    LD HL,2
semantic32_caller_arg:
    CALL semantic32_rhs
    RET C
    XOR A
    CALL context32_sem
    RET C
    LD A,99
    CALL semantic32_setup
    LD HL,1
    LD (CC32_NODE+16),HL
    JP semantic32_append
semantic32_caller_empty:
    CALL semantic32_first
    RET C
    LD A,99
    CALL semantic32_setup
    JP semantic32_leaf

semantic32_method_named:
    XOR A
    JR semantic32_method_base
semantic32_class_method_named:
    LD A,1
    JR semantic32_method_base
semantic32_method_variable:
    LD A,2
    JR semantic32_method_base
semantic32_class_method_variable:
    LD A,3
semantic32_method_base:
    PUSH AF
    AND 1
    JR NZ,semantic32_method_class_base
    CALL semantic32_first
    JR semantic32_method_base_ready
semantic32_method_class_base:
    CALL semantic32_const
semantic32_method_base_ready:
    POP BC
    RET C
    PUSH BC
    XOR A
    CALL context32_sem
    JR C,semantic32_method_failed
    LD A,63
    CALL semantic32_setup
    CALL semantic32_append
    JR C,semantic32_method_failed
    LD HL,CC32_SEM
    LD DE,CC32_CALLEE_SEM
    LD BC,28
    LDIR
    LD HL,2
    CALL semantic32_rhs
semantic32_method_failed:
    POP BC
    RET C
    BIT 1,B
    JR NZ,semantic32_method_name_variable
    LD A,1
    CALL semantic32_const_setup
    JR semantic32_method_name_ready
semantic32_method_name_variable:
    CALL semantic32_variable_loaded
semantic32_method_name_ready:
    RET C
    LD HL,CC32_CALLEE_SEM
    LD DE,CC32_RIGHT
    LD BC,28
    LDIR
    JP semantic32_combine_list
semantic32_method_call:
    CALL semantic32_first
    RET C
    LD HL,2
    CALL semantic32_right
    RET C
    LD HL,(CC32_RIGHT+8)
    LD DE,(CC32_RIGHT+10)
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,semantic32_combine_list
    RET C
    JR semantic32_method_ready
semantic32_method_empty:
    CALL semantic32_first
    RET C
semantic32_method_ready:
    CALL semantic32_arguments
    RET C
    LD A,98
    CALL semantic32_setup
    JP semantic32_append
