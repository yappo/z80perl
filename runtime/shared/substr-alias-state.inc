; Nesting substr can re-enter string operations. Save their contiguous scratch
; on the CPU stack, preserving BC/DE/HL/IX/IY. Alternate registers are local
; to these non-calling loops; the runtime has no enabled interrupts.
m19_save_scratch:
    EXX
    LD HL,0
    ADD HL,SP
    LD DE,CPU_STACK_MIN+128
    OR A
    SBC HL,DE
    JP C,error_cpu_stack
    EXX
    POP AF
    EX AF,AF'
    EXX
    LD HL,STR_SCRATCH_END-2
    LD B,(STR_SCRATCH_END-M20_STATE_BASE)/2
m19_save_word:
    LD E,(HL)
    INC HL
    LD D,(HL)
    PUSH DE
    DEC HL
    DEC HL
    DEC HL
    DJNZ m19_save_word
    EXX
    EX AF,AF'
    PUSH AF
    RET
m19_restore_scratch:
    POP AF
    EX AF,AF'
    EXX
    LD HL,M20_STATE_BASE
    LD B,(STR_SCRATCH_END-M20_STATE_BASE)/2
m19_restore_word:
    POP DE
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    DJNZ m19_restore_word
    EXX
    EX AF,AF'
    PUSH AF
    RET
