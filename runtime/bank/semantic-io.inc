; M46 fixed scalar argument chains; all evaluation still runs on Z80.
semantic32_58_fileno:
    LD HL,1
    LD A,153
    JP semantic46_io
semantic32_58_fileno_call:
    LD HL,2
    LD A,153
    JP semantic46_io
semantic32_io_open:
    LD HL,1
    LD A,143
    JR semantic46_io
semantic32_io_open_call:
    LD HL,2
    LD A,143
    JR semantic46_io
semantic32_io_close:
    LD HL,1
    LD A,144
    JR semantic46_io
semantic32_io_close_call:
    LD HL,2
    LD A,144
    JR semantic46_io
semantic32_io_read:
    LD HL,1
    LD A,145
    JR semantic46_io
semantic32_io_read_call:
    LD HL,2
    LD A,145
    JR semantic46_io
semantic32_io_seek:
    LD HL,1
    LD A,146
    JR semantic46_io
semantic32_io_seek_call:
    LD HL,2
    LD A,146
    JR semantic46_io
semantic32_io_tell:
    LD HL,1
    LD A,147
    JR semantic46_io
semantic32_io_tell_call:
    LD HL,2
    LD A,147
    JR semantic46_io
semantic32_io_eof:
    LD HL,1
    LD A,148
    JR semantic46_io
semantic32_io_eof_call:
    LD HL,2
    LD A,148
    JR semantic46_io
semantic32_io_binmode:
    LD HL,1
    LD A,149
    JR semantic46_io
semantic32_io_binmode_call:
    LD HL,2
    LD A,149
    JR semantic46_io
semantic46_io:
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
    OR A
    JP Z,semantic32_syntax
    CP 5
    JP NC,semantic32_syntax
    LD A,(CC32_COLLECTION_KIND)
    CP 143
    JR Z,semantic46_open_lvalue
    CP 145
    JR NZ,semantic46_build
    ; The first root's sibling is READ's destination expression.
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    JR semantic46_lvalue
semantic46_open_lvalue:
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
semantic46_lvalue:
    PUSH DE
    PUSH HL
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    EX (SP),HL
    LD (CC32_SEM+8),HL
    POP HL
    EX DE,HL
    EX (SP),HL
    LD (CC32_SEM+10),HL
    PUSH DE
    CALL semantic32_vivify
    POP HL
    LD (CC32_SEM+8),HL
    POP HL
    LD (CC32_SEM+10),HL
    RET C
semantic46_build:
    LD A,(CC32_COLLECTION_KIND)
    CALL semantic32_setup
    LD HL,CC32_SEM+12
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    LD HL,NS32_PREFIX
    LD DE,CC32_NODE+24
    LD BC,4
    LDIR
    JP semantic32_append

semantic32_io_named_arg:
    CALL semantic32_const
    RET C
    LD HL,1
    LD (CC32_SEM+12),HL
    DEC HL
    LD (CC32_SEM+14),HL
    XOR A
    JP context32_sem
semantic32_io_print_handle:
    LD HL,1
    CALL semantic32_rhs
    RET C
    LD HL,2
    JR semantic46_print_arguments
semantic32_io_print_handle_call:
    LD HL,2
    CALL semantic32_rhs
    RET C
    LD HL,3
semantic46_print_arguments:
    PUSH HL
    XOR A
    CALL context32_sem
    POP HL
    RET C
    CALL semantic32_right
    RET C
    LD HL,(CC32_RIGHT+8)
    LD DE,(CC32_RIGHT+10)
    LD A,3
    CALL context32_set
    RET C
    CALL semantic32_combine
    RET C
    CALL semantic32_prepend_mark
    RET C
    LD A,150
    CALL semantic32_setup
    LD HL,NS32_PREFIX
    LD DE,CC32_NODE+24
    LD BC,4
    LDIR
    JP semantic32_append
