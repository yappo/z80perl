m19_read_alias:
    PUSH IX
    PUSH IY
    PUSH HL
    POP IY
    CALL m19_save_scratch
    CALL m19_alias_range
    LD HL,0
    JR C,m19_alias_read_ready
    LD BC,(STR_SLICE_LEN)
    LD HL,(STR_SOURCE_PTR)
    LD DE,(STR_OFFSET)
    ADD HL,DE
    CALL m19_new_pv
m19_alias_read_ready:
    LD E,(IY+4)
    LD D,(IY+5)
    LD (IY+4),L
    LD (IY+5),H
    EX DE,HL
    CALL sv_release
    EX DE,HL
    CALL resolve_sv_raw
    CALL m19_restore_scratch
    POP IY
    POP IX
    RET

; HL=raw alias SV address, DE=borrowed replacement ID.
m19_write_alias:
    PUSH IX
    PUSH IY
    PUSH HL
    POP IY
    CALL m19_save_scratch
    EX DE,HL
    CALL m10_string_view
    ; Freeze converted bytes before reading the target (which may be magic).
    CALL m19_new_pv
    PUSH HL
    CALL m10_string_view
    LD (STR_REPL_PTR),HL
    LD (STR_REPL_LEN),BC
    CALL m19_alias_range
    JP C,m19_substr_error
    CALL m19_replace_slice
    LD A,(IX+6)
    CP 2
    JR Z,m19_alias_length_ready
    BIT 7,(IX+5)
    JR NZ,m19_alias_length_ready
    LD HL,(STR_REPL_LEN)
    LD (IX+4),L
    LD (IX+5),H
m19_alias_length_ready:
    BIT 0,(IY+1)
    JR Z,m19_alias_written
    LD L,(IX+2)
    LD H,(IX+3)
    LD DE,(STR_REPL_LEN)
    OR A
    SBC HL,DE
    LD DE,(STR_SLICE_LEN)
    ADD HL,DE
    LD (IX+2),L
    LD (IX+3),H
m19_alias_written:
    POP HL
    CALL sv_release
    CALL m19_restore_scratch
    POP IY
    POP IX
    RET
