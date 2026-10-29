; $/ owns a scalar snapshot in +20. Its write hook validates fixed-length
; references at assignment, so an exception leaves the previous separator.
V32_RS EQU 26
io47_rs_new:
    CALL sv32_new
    RET C
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_RS
    POP HL
    XOR A
    RET
io47_rs_default:
    CALL io47_rs_new
    RET C
    PUSH DE
    PUSH HL
    LD A,10
    LD (S32_BYTES),A
    LD HL,1
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    JR C,io47_rs_default_failed
    PUSH DE
    PUSH HL
    LD HL,4
    ADD HL,SP
    CALL named32_read_id
    CALL sv32_view
    LD DE,20
    ADD HL,DE
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    POP HL
    POP DE
    XOR A
    RET
io47_rs_default_failed:
    POP HL
    POP DE
    PUSH AF
    CALL sv32_release
    POP AF
    RET
io47_rs_resolve:
    LD HL,(L32_CURRENT)
    LD DE,(L32_CURRENT+2)
    LD A,(L32_MODE)
    OR A
    JR Z,io47_rs_read
    XOR A
    RET
io47_rs_read:
    CALL sv32_view
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    JP alias32_resolve_next
io47_rs_write:
    LD HL,(V32_DEST_ID)
    PUSH HL
    LD HL,(V32_DEST_ID+2)
    PUSH HL
    LD HL,(V32_SOURCE_ID)
    LD DE,(V32_SOURCE_ID+2)
    XOR A
    CALL alias32_resolve
    JR C,io47_rs_write_failed
    PUSH DE
    PUSH HL
    CALL scalar32_capture
    JR C,io47_rs_write_value_failed
    LD A,(S32_CACHE)
    CP V32_RV
    JR NZ,io47_rs_valid
    LD HL,(S32_CACHE+8)
    LD DE,(S32_CACHE+10)
    CALL sv32_view
    JR C,io47_rs_write_value_failed
    LD A,(HL)
    CP V32_PV+1
    JR C,io47_rs_numeric
    CP V32_IV64
    JR C,io47_rs_bad_type
    CP V32_NV+1
    JR NC,io47_rs_bad_type
io47_rs_numeric:
    LD HL,(S32_CACHE+8)
    LD DE,(S32_CACHE+10)
    CALL n39_integer
    JR C,io47_rs_write_value_failed
    LD A,(N39_R+7)
    BIT 7,A
    JR NZ,io47_rs_negative
    LD HL,N39_R
    LD B,8
    XOR A
io47_rs_nonzero:
    OR (HL)
    INC HL
    DJNZ io47_rs_nonzero
    JR Z,io47_rs_zero
io47_rs_valid:
    POP HL
    POP DE
    CALL sv32_clone
    JR C,io47_rs_write_failed
    POP BC
    LD (PS37_ALIAS+2),BC
    POP BC
    LD (PS37_ALIAS),BC
    JP pos37_read_cache
io47_rs_bad_type:
    ; Preserve the referent tag for a diagnostic in the IO text group.
    JR io47_rs_invalid
io47_rs_negative:
    LD A,255
    JR io47_rs_invalid
io47_rs_zero:
    LD A,254
io47_rs_invalid:
    POP BC
    POP BC
    POP BC
    POP BC
    JP io47_bad_separator
io47_rs_write_value_failed:
    POP BC
    POP BC
io47_rs_write_failed:
    POP BC
    POP BC
    RET
io47_rs_local:
    LD A,133
    LD (LC32_KIND),A
    LD HL,0
    LD (LC40_HINTS),HL
    LD (LC40_HINTS+2),HL
    XOR A
    RET
