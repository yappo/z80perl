; Execution-owned numeric temporary. Reuse is allowed only when this context owns
; the sole reference and the SV is an unblessed mutable number. Live references,
; stack entries, aliases and returned values force a separate allocation.
; This is one ordinary SV owner, not a recycled or resurrected managed ID.
X32_IV_TEMP EQU 0xCC00
run32_integer_temporary:
    LD (X32_NUMBER),HL
    ; The integer result is complete; operand owners are no longer needed.
    CALL run32_cleanup
    RET C
    CALL n39_temporary_view
    RET C
    JR NZ,run32_integer_new
    LD (HL),V32_IV
    LD DE,8
    ADD HL,DE
    LD DE,(X32_NUMBER)
    LD (HL),E
    INC HL
    LD (HL),D
    JR run32_integer_ready
run32_integer_new:
    LD BC,(X32_NUMBER)
    CALL sv32_make_iv
    RET C
run32_integer_install:
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD HL,X32_IV_TEMP
    CALL sv32_clear_owner
    RET C
    LD HL,X32_RESULT
    LD DE,X32_IV_TEMP
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),HL
run32_integer_ready:
    LD HL,(X32_IV_TEMP)
    LD DE,(X32_IV_TEMP+2)
    JP run32_push_borrowed
