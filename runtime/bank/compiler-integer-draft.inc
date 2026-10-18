; Fold a scalar IV binary expression before allocating its operator OP.
; Both operands must be standalone CONST leaves. Reuse the left OP only;
; never mutate its SV, since a constant sub may share that SV elsewhere.
; Its old value and the right OP stay unit-owned until the normal sweep.
; A=1/NC handled, A=0/NC ordinary construction, A=error/C failure.
fold32_binary_draft:
    LD A,(CC32_ACTION)
    CP 7
    JP C,fold32_draft_skip
    CP 11
    JP NC,fold32_draft_skip
    LD HL,CC32_SEM
    CALL fold32_draft_value
    RET C
    OR A
    RET Z
    LD (CC32_FOLD_IV_LEFT),DE
    LD HL,CC32_RIGHT
    CALL fold32_draft_value
    RET C
    OR A
    RET Z
    LD (CC32_FOLD_IV_RIGHT),DE
    LD A,(CC32_ACTION)
    LD (CC32_FOLD_KIND),A
    CP 10
    JR NZ,fold32_draft_ready
    LD A,D
    OR E
    JR Z,fold32_draft_skip
fold32_draft_ready:
    CALL n39_fold_inputs
    RET C
    CALL n39_small
    JP NZ,fold32_draft_skip
    XOR A
    LD (CC32_FOLD_TOKEN_OWNER),A
    CALL draft32_binary_result
    RET C
    LD A,1
    OR A
    RET
fold32_draft_value:
    PUSH HL
    LD DE,20
    ADD HL,DE
    LD A,(HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    POP HL
    JR NZ,fold32_draft_skip
    PUSH HL
    LD D,H
    LD E,L
    LD BC,4
    ADD HL,BC
    CALL fold32_draft_same
    POP HL
    JR NZ,fold32_draft_skip
    PUSH HL
    LD D,H
    LD E,L
    LD BC,8
    ADD HL,BC
    CALL fold32_draft_same
    POP HL
    JR NZ,fold32_draft_skip
    CALL fold32_load_id
    LD A,H
    OR L
    OR D
    OR E
    JR Z,fold32_draft_skip
    CALL op32_view
    RET C
    LD A,(HL)
    CP O32_DRAFT_IV
    JR Z,fold32_draft_inline
    CP 1
    JR NZ,fold32_draft_skip
    LD DE,16
    ADD HL,DE
    CALL fold32_load_id
    LD A,H
    OR L
    OR D
    OR E
    JR Z,fold32_draft_skip
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_IV
    JR NZ,fold32_draft_skip
    LD DE,8
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD A,1
    OR A
    RET
fold32_draft_inline:
    LD DE,16
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD A,1
    OR A
    RET
fold32_draft_same:
    LD B,4
fold32_draft_same_byte:
    LD A,(DE)
    CP (HL)
    RET NZ
    INC HL
    INC DE
    DJNZ fold32_draft_same_byte
    RET
fold32_draft_skip:
    XOR A
    RET
