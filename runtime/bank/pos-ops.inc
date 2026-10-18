; pos() lvalues own their target and a replaceable cached read result.
; Alias resolution preserves identity for writes and references.
V32_POS EQU 14
PS37_ALIAS EQU 0xC5F8
PS37_TARGET EQU 0xC5FC
PS37_NUMBER EQU 0xEEBC
PS37_LENGTH EQU 0xEEC0
run37_pos:
    CALL run32_pop_left
    RET C
    LD A,2
    CALL alias32_resolve
    RET C
    CALL sv32_retain
    RET C
    LD (PS37_TARGET),HL
    LD (PS37_TARGET+2),DE
    CALL sv32_new
    JR NC,pos37_allocated
    PUSH AF
    LD HL,(PS37_TARGET)
    LD DE,(PS37_TARGET+2)
    CALL sv32_release
    POP AF
    RET
pos37_allocated:
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_POS
    LD DE,8
    ADD HL,DE
    EX DE,HL
    LD HL,PS37_TARGET
    LD BC,4
    LDIR
    POP HL
    POP DE
    LD A,(X32_OP+2)
    AND 1
    JP NZ,run32_push_owned
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    XOR A
    CALL alias32_resolve
    RET C
    CALL sv32_clone
    RET C
    JP run32_push_owned
pos37_resolve:
    LD A,(L32_MODE)
    OR A
    JR Z,pos37_read
    LD HL,(L32_CURRENT)
    LD DE,(L32_CURRENT+2)
    XOR A
    RET
pos37_read:
    LD HL,L32_CURRENT
    LD DE,PS37_ALIAS
    LD BC,4
    LDIR
    LD HL,(L32_VIEW)
    CALL sv32_payload_id
    CALL sv32_view
    RET C
    LD DE,3
    ADD HL,DE
    BIT 0,(HL)
    LD BC,0
    JR Z,pos37_read_undef
    LD DE,25
    ADD HL,DE
    LD C,(HL)
    INC HL
    LD B,(HL)
    CALL sv32_make_iv
    RET C
    JR pos37_read_cache
pos37_read_undef:
    LD HL,0
    LD DE,0
pos37_read_cache:
    PUSH DE
    PUSH HL
    LD HL,(PS37_ALIAS)
    LD DE,(PS37_ALIAS+2)
    CALL sv32_view
    LD DE,20
    ADD HL,DE
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    PUSH DE
    PUSH HL
    LD HL,(PS37_ALIAS)
    LD DE,(PS37_ALIAS+2)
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
    DEC HL
    DEC HL
    DEC HL
    CALL named32_read_id
    JP alias32_resolve_next
pos37_write:
    CALL sv32_payload_id
    LD (PS37_TARGET),HL
    LD (PS37_TARGET+2),DE
    LD HL,(V32_SOURCE_ID)
    LD DE,(V32_SOURCE_ID+2)
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    OR A
    JR NZ,pos37_write_defined
    LD HL,(PS37_TARGET)
    LD DE,(PS37_TARGET+2)
    CALL sv32_view
    RET C
    LD DE,3
    ADD HL,DE
    LD (HL),0
    XOR A
    RET
pos37_write_defined:
    LD HL,(V32_SOURCE_ID)
    LD DE,(V32_SOURCE_ID+2)
    CALL scalar32_number
    RET C
    LD (PS37_NUMBER),HL
    LD HL,(PS37_TARGET)
    LD DE,(PS37_TARGET+2)
    CALL scalar32_string
    RET C
    PUSH DE
    PUSH HL
    CALL pv32_capture
    LD HL,P32_LEFT+8
    LD DE,PS37_LENGTH
    LD BC,4
    LDIR
    POP HL
    POP DE
    CALL sv32_release
    RET C
    LD HL,(PS37_NUMBER)
    BIT 7,H
    JR Z,pos37_positive
    CALL scalar32_negate
    EX DE,HL
    LD HL,(PS37_LENGTH)
    OR A
    SBC HL,DE
    LD (PS37_NUMBER),HL
    LD HL,(PS37_LENGTH+2)
    LD DE,0
    SBC HL,DE
    LD (PS37_NUMBER+2),HL
    JR NC,pos37_store
    LD HL,0
    LD (PS37_NUMBER),HL
    LD (PS37_NUMBER+2),HL
    JR pos37_store
pos37_positive:
    LD DE,0
    LD (PS37_NUMBER+2),DE
    LD DE,(PS37_LENGTH+2)
    LD A,D
    OR E
    JR NZ,pos37_store
    LD DE,(PS37_LENGTH)
    OR A
    SBC HL,DE
    JR C,pos37_store
    LD (PS37_NUMBER),DE
pos37_store:
    LD HL,(PS37_TARGET)
    LD DE,(PS37_TARGET+2)
    CALL sv32_view
    RET C
    LD DE,3
    ADD HL,DE
    LD (HL),1
    LD DE,25
    ADD HL,DE
    EX DE,HL
    LD HL,PS37_NUMBER
    LD BC,4
    LDIR
    XOR A
    RET
