; A substring lvalue owns its target and a private range descriptor. Its cached
; read value is refreshed on every get, never copied as another lvalue.
; SV +2 descriptor (8 bytes): target ID, signed offset, signed length, arity.
; SV +4 cached rvalue ID; SV flags bit0 retains a negative offset even at zero.
m19_new_alias:
    PUSH IY
    LD BC,8
    CALL pv_alloc
    PUSH HL
    POP IY
    XOR A
    CALL m19_arg
    CALL sv_retain
    LD (IY+0),L
    LD (IY+1),H
    LD HL,(STR_OFFSET)
    LD (IY+2),L
    LD (IY+3),H
    LD HL,(STR_LIMIT)
    LD (IY+4),L
    LD (IY+5),H
    LD HL,(STR_ARG_COUNT)
    LD (IY+6),L
    LD (IY+7),H
    CALL sv_alloc
    PUSH HL
    CALL resolve_sv_raw
    LD (HL),SV_SUBSTR
    INC HL
    BIT 7,(IY+3)
    JR Z,m19_alias_positive
    SET 0,(HL)
m19_alias_positive:
    INC HL
    PUSH IY
    POP DE
    CALL m11_write_word
    POP HL
    POP IY
    JP m19_return_owned
