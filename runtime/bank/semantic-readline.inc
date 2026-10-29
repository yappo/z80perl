semantic32_readline:
    LD HL,1
    JR semantic47_readline
semantic32_readline_call:
    LD HL,2
semantic47_readline:
    CALL semantic32_rhs
    RET C
    XOR A
    CALL context32_sem
    RET C
    LD A,151
    JR semantic47_unary_io
semantic32_selectio:
    LD HL,1
    JR semantic47_select
semantic32_selectio_call:
    LD HL,2
semantic47_select:
    CALL semantic32_rhs
    RET C
    XOR A
    CALL context32_sem
    RET C
    LD A,152
semantic47_unary_io:
    CALL semantic32_setup
    LD HL,1
    LD (CC32_NODE+16),HL
    LD HL,NS32_PREFIX
    LD DE,CC32_NODE+24
    LD BC,4
    LDIR
    JP semantic32_append
semantic32_selectio_empty:
    CALL semantic32_none
    LD A,152
    CALL semantic32_setup
    JP semantic32_leaf

semantic32_readline_empty:
    CALL semantic32_none
    LD A,151
    CALL semantic32_setup
    JP semantic32_leaf
semantic32_readline_safe:
    CALL semantic32_none
    LD A,151
    JR semantic48_flagged_empty
semantic32_eof_argv:
    CALL semantic32_none
    LD A,148
semantic48_flagged_empty:
    CALL semantic32_setup
    LD A,16
    LD (CC32_NODE+2),A
    JP semantic32_leaf

; Called for a loop condition before constructing its branch. A single
; READLINE assigns $_; direct scalar assignment tests defined, not truth.
semantic47_loop_condition:
    LD A,(CC32_CONTROL_FLAGS)
    AND 4
    RET Z
    LD HL,(CC32_CONDITION+8)
    LD DE,(CC32_CONDITION+10)
    CALL op32_view
    RET C
    LD A,(HL)
    CP 151
    JR Z,semantic47_implicit_readline
    CP 5
    JR Z,semantic47_read_assignment
    CP 57
    JR NZ,semantic47_not_read
semantic47_read_assignment:
    LD DE,8
    ADD HL,DE
    CALL named32_read_id
    CALL op32_view
    RET C
    LD A,(HL)
    CP 151
    JR NZ,semantic47_not_read
semantic47_defined_loop:
    LD A,(CC32_CONTROL_FLAGS)
    OR 1
    LD (CC32_CONTROL_FLAGS),A
    XOR A
    RET
semantic47_implicit_readline:
    ; READLINE flag bit 3 means write the result to the ordinary $_ slot.
    INC HL
    INC HL
    SET 3,(HL)
    JR semantic47_defined_loop

semantic47_not_read:
    XOR A
    RET

semantic32_close_empty:
    CALL semantic32_none
    LD A,144
    JR semantic47_empty
semantic32_tell_empty:
    CALL semantic32_none
    LD A,147
    JR semantic47_empty
semantic32_eof_empty:
    CALL semantic32_none
    LD A,148
semantic47_empty:
    CALL semantic32_setup
    JP semantic32_leaf
