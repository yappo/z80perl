; Common scalar capture and alias entry stay in the resident ROM pair.
; Readonly checks and the validated SV view are identical for every tag.
; Ordinary values need no banked alias dispatch; deferred/magic values still
; use the existing resolver, which may allocate, remap or resume other code.
alias32_resolve:
    LD (L32_MODE),A
alias32_resolve_next:
    LD (L32_CURRENT),HL
    LD (L32_CURRENT+2),DE
    CALL sv32_view
    RET C
    LD (L32_VIEW),HL
    LD A,(L32_MODE)
    BIT 2,A
    JR NZ,alias53_classify
    AND 1
    JR Z,alias53_classify
    INC HL
    BIT 7,(HL)
    DEC HL
    JP NZ,sv32_assign_readonly
alias53_classify:
    LD A,(HL)
    CP 5
    JR C,alias53_plain
    CP V32_IV64
    JP C,alias32_readable
    CP V32_NV+1
    JP NC,alias32_readable
alias53_plain:
    LD HL,(L32_CURRENT)
    LD DE,(L32_CURRENT+2)
    XOR A
    RET

scalar32_capture:
    XOR A
    CALL alias32_resolve
    RET C
    LD (S32_ID),HL
    LD (S32_ID+2),DE
    LD HL,(L32_VIEW)
    LD DE,S32_CACHE
    LD BC,24
    LDIR
    XOR A
    RET
