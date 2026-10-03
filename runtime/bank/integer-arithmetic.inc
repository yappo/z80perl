; A=OP kind 7..12, HL=left IV, DE=right IV -> HL=result, A=0/NC.
; Shared by runtime and compile-time folding. No execution-context fields,
; SV ownership or page mappings are touched. Division truncates toward zero;
; all arithmetic wraps to 16 bits. Only division by zero returns carry.
iv32_arithmetic:
    CP 11
    JR C,iv32_binary
    CP 12
    CALL Z,scalar32_negate
    JR iv32_done
iv32_binary:
    CP 7
    JR NZ,iv32_not_add
    ADD HL,DE
    JP iv32_done
iv32_not_add:
    CP 8
    JR NZ,iv32_not_subtract
    OR A
    SBC HL,DE
    JP iv32_done
iv32_not_subtract:
    CP 9
    JR NZ,iv32_divide
    LD B,H
    LD C,L
    LD HL,0
    LD A,16
iv32_multiply_loop:
    BIT 0,E
    JR Z,iv32_multiply_shift
    ADD HL,BC
iv32_multiply_shift:
    SLA C
    RL B
    SRL D
    RR E
    DEC A
    JR NZ,iv32_multiply_loop
    JP iv32_done
iv32_divide:
    LD A,D
    OR E
    JR Z,iv32_divzero
    LD A,H
    XOR D
    AND 128
    PUSH AF
    BIT 7,H
    CALL NZ,scalar32_negate
    EX DE,HL
    BIT 7,H
    CALL NZ,scalar32_negate
    EX DE,HL
    LD B,H
    LD C,L
    LD HL,0
    LD A,16
iv32_divide_loop:
    SLA C
    RL B
    ADC HL,HL
    OR A
    SBC HL,DE
    JR NC,iv32_divide_bit
    ADD HL,DE
    JR iv32_divide_continue
iv32_divide_bit:
    INC C
iv32_divide_continue:
    DEC A
    JR NZ,iv32_divide_loop
    LD H,B
    LD L,C
    POP AF
    OR A
    CALL NZ,scalar32_negate
    JP iv32_done
iv32_divzero:
    LD A,MM_E_DIVZERO
    SCF
    RET

iv32_done:
    XOR A
    RET
