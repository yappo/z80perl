; Optional unit-owned AV indexed by function slot. It owns prototype PVs
; independently of the main constant pool, including failed compilations.
; These strings cannot point back to CVs, so ownership creates no unit cycle.
; Keep Function64 within its existing allocation class.
P56_TEXT_LENGTH EQU 0xEA30
P56_UNIT EQU 0xEA24
P56_SLOT EQU 0xEA28
P56_VECTOR EQU 0xEA2C
prototype56_space:
    CP 32
    RET Z
    CP 9
    RET Z
    CP 10
    RET Z
    CP 13
    RET
prototype56_store:
    LD HL,(CC32_FUNCTION)
    LD DE,(CC32_FUNCTION+2)
    CALL function32_read
    RET C
    LD HL,FN32_CACHE
    LD DE,P56_UNIT
    LD BC,4
    LDIR
    LD HL,FN32_CACHE+28
    LD DE,P56_SLOT
    LD BC,4
    LDIR
    LD HL,(P56_UNIT)
    LD DE,(P56_UNIT+2)
    CALL unit32_view
    RET C
    LD DE,76
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,prototype56_store_vector
    CALL av32_new
    RET C
    LD (P56_VECTOR),HL
    LD (P56_VECTOR+2),DE
    LD HL,(P56_UNIT)
    LD DE,(P56_UNIT+2)
    CALL unit32_view
    RET C
    LD DE,76
    ADD HL,DE
    EX DE,HL
    LD HL,P56_VECTOR
    LD BC,4
    LDIR
    LD HL,(P56_VECTOR)
    LD DE,(P56_VECTOR+2)
prototype56_store_vector:
    LD (P56_VECTOR),HL
    LD (P56_VECTOR+2),DE
prototype56_store_ready:
    LD HL,P56_SLOT
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,P51_PROTO_VALUE
    LD DE,A32_VALUE
    LD BC,4
    LDIR
    LD HL,(P56_VECTOR)
    LD DE,(P56_VECTOR+2)
    JP av32_set
; FN32_CACHE -> borrowed prototype PV, zero for no recorded text. Does not
; overwrite FN32_CACHE, so callers may continue reading function metadata.
prototype56_cached:
    LD HL,(FN32_CACHE)
    LD DE,(FN32_CACHE+2)
    CALL unit32_view
    RET C
    LD DE,76
    ADD HL,DE
    CALL named32_read_id
    LD (P56_VECTOR),HL
    LD (P56_VECTOR+2),DE
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL av32_length
    RET C
    LD BC,(FN32_CACHE+28)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(FN32_CACHE+30)
    SBC HL,BC
    JR C,prototype56_absent
    LD A,H
    OR L
    OR D
    OR E
    JR Z,prototype56_absent
    LD HL,FN32_CACHE+28
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(P56_VECTOR)
    LD DE,(P56_VECTOR+2)
    JP av32_get
prototype56_absent:
    LD HL,0
    LD DE,0
    XOR A
    RET
prototype56_function:
    CALL function32_read
    RET C
    JP prototype56_cached
prototype56_drop_unit:
    LD HL,(U32_DROP_ID)
    LD DE,(U32_DROP_ID+2)
    CALL unit32_view
    RET C
    LD DE,76
    ADD HL,DE
    CALL named32_read_id
    JP sv32_release
