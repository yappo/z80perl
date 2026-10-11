; eval is a separate execution frame, while lexical bindings still belong to
; the enclosing function. Its body is compiled now, in inherited context.
CC32_EVAL_BODY EQU 0xC2E0
semantic32_eval:
    CALL semantic32_second
    RET C
    LD A,8
    CALL context32_sem
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_EVAL_BODY
    LD BC,28
    LDIR
    LD A,102
    CALL semantic32_setup
    CALL semantic32_make
    RET C
    CALL semantic32_copy_new_edge
    LD HL,(CC32_EVAL_BODY+4)
    LD DE,(CC32_EVAL_BODY+6)
    LD A,4
    CALL semantic32_edge
    RET C
    LD HL,(CC32_EVAL_BODY+8)
    LD DE,(CC32_EVAL_BODY+10)
    LD A,12
    CALL semantic32_edge
    RET C
    CALL semantic32_first
    RET C
    LD A,101
    CALL semantic32_setup
    LD HL,CC32_EVAL_BODY+8
    LD DE,CC32_NODE+8
    LD BC,4
    LDIR
    LD HL,NS32_PACKAGE
    LD DE,CC32_NODE+24
    LD BC,4
    LDIR
    JP semantic32_leaf

semantic32_die_empty:
    LD A,26
    LD (CC32_OUTPUT_KIND),A
    CALL semantic32_empty_expression
    RET C
    JP semantic32_diagnostic_loaded

; Returns 1 for $@, 2 for $., 0 for other names. Names include the sigil.
; Inspect only
; this exact two-byte key; ordinary symbol names retain their existing flags.
exception32_special_scalar_name:
    LD HL,(CC32_NAME_LENGTH)
    LD DE,2
    OR A
    SBC HL,DE
    JR NZ,exception32_other_name
    LD HL,(CC32_NAME_LENGTH+2)
    LD A,H
    OR L
    JR NZ,exception32_other_name
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    LD HL,(CC32_NAME_BUFFER)
    LD DE,(CC32_NAME_BUFFER+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    LD A,(HL)
    CP 36
    JR NZ,exception32_other_name
    INC HL
    LD A,(HL)
    CP 46
    JR Z,exception32_line_name
    CP 64
    JR NZ,exception32_other_name
    LD A,1
    OR A
    RET
exception32_line_name:
    LD A,2
    OR A
    RET
exception32_other_name:
    XOR A
    RET
exception32_binding_flags:
    PUSH AF
    CALL exception32_special_scalar_name
    POP BC
    RET C
    CP 1
    JR Z,exception32_error_flags
    LD A,B
    OR A
    RET
exception32_error_flags:
    LD A,B
    OR 32
    RET
exception32_lexical_name:
    LD A,(CC32_SYMBOL_SIGIL)
    AND 16
    RET NZ
    CALL exception32_special_scalar_name
    RET C
    OR A
    RET Z
    JP lexer32_unsupported
