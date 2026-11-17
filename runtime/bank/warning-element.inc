; sv.c:find_uninit_var can describe a named array with a constant subscript
; without re-evaluating the expression. Retain no alias or temporary slot.
warning56_array_name:
    LD A,(WN56_AMBIGUOUS)
    OR A
    JR NZ,warning56_array_unknown
    PUSH HL
    LD DE,2
    ADD HL,DE
    BIT 7,(HL)
    POP HL
    JR NZ,warning56_array_unknown
    PUSH HL
    LD DE,8
    ADD HL,DE
    CALL named32_read_id
    CALL op32_view
    JR C,warning56_array_failed
    LD A,(HL)
    CP 1
    JR NZ,warning56_array_not_constant
    LD DE,16
    ADD HL,DE
    CALL named32_read_id
    CALL n39_magnitude32
    JR C,warning56_array_failed
    LD (WN56_NEGATIVE),A
    LD (WN56_INDEX),HL
    LD (WN56_INDEX+2),DE
    LD A,1
    LD (WN56_ELEMENT),A
    POP HL
    JP warning41_operand_binding
warning56_array_not_constant:
    POP HL
warning56_array_unknown:
    XOR A
    RET
warning56_array_failed:
    POP HL
    RET

; Perl cannot identify which missing element supplied the shared undef when
; both operands are undefined. Inspect them before conversion replaces any
; stack entry, and keep this fact across a user warning hook.
warning56_array_ambiguity:
    XOR A
    LD (WN56_AMBIGUOUS),A
    CALL warning41_arity
    LD A,B
    OR A
    RET NZ
    LD A,C
    CP 2
    JR NZ,warning56_array_pair_clear
    LD HL,(WN41_END)
    LD DE,(WN41_END+2)
    OR A
    SBC HL,BC
    JR NC,warning56_array_pair_index
    DEC DE
warning56_array_pair_index:
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    PUSH DE
    PUSH HL
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    CALL NC,scalar32_capture
    POP HL
    POP DE
    RET C
    LD A,(S32_CACHE)
    OR A
    RET NZ
    INC HL
    LD A,H
    OR L
    JR NZ,warning56_array_pair_second
    INC DE
warning56_array_pair_second:
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    CALL NC,scalar32_capture
    RET C
    LD A,(S32_CACHE)
    OR A
    RET NZ
    LD A,1
    LD (WN56_AMBIGUOUS),A
warning56_array_pair_clear:
    XOR A
    RET

warning56_print_name:
    LD A,(WN56_ELEMENT)
    OR A
    JP Z,scalar32_print_buffer
    LD (S32_BUFFER),HL
    LD (S32_BUFFER+2),DE
    CALL buf_length
    RET C
    LD A,H
    OR L
    DEC HL
    JR NZ,warning56_array_length
    DEC DE
warning56_array_length:
    LD (S32_LENGTH),HL
    LD (S32_LENGTH+2),DE
    LD HL,1
    LD (S32_POSITION),HL
    DEC HL
    LD (S32_POSITION+2),HL
    LD A,36
    CALL exception32_emit_byte
    CALL scalar32_print_buffer_range
    RET C
    LD A,91
    CALL exception32_emit_byte
    LD A,(WN56_NEGATIVE)
    OR A
    JR Z,warning56_array_index
    LD A,45
    CALL exception32_emit_byte
warning56_array_index:
    LD HL,(X32_DIAG_LINE+2)
    PUSH HL
    LD HL,(X32_DIAG_LINE)
    PUSH HL
    LD HL,WN56_INDEX
    LD DE,X32_DIAG_LINE
    LD BC,4
    LDIR
    CALL diagnostic32_decimal
    POP HL
    LD (X32_DIAG_LINE),HL
    POP HL
    LD (X32_DIAG_LINE+2),HL
    LD A,93
    CALL exception32_emit_byte
    XOR A
    RET
