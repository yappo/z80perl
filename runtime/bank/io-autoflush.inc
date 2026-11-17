; $| reads/writes the currently selected IO. Device writes are unbuffered;
; retaining the flag still matters when select/local switches handles.
V32_FLUSH EQU 27
io58_flush_new:
    CALL sv32_new
    RET C
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_FLUSH
    POP HL
    XOR A
    RET
io58_selected:
    XOR A
    CALL io47_root_get
    RET C
    CALL sv32_view
    RET C
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    PUSH DE
    PUSH HL
    CALL io46_slot_index
    POP HL
    POP DE
    CALL av32_get
    RET C
    CALL sv32_view
    RET C
    INC HL
    INC HL
    INC HL
    OR A
    RET
io58_flush_resolve:
    LD A,(L32_MODE)
    OR A
    JR Z,io58_flush_read
    LD HL,(L32_CURRENT)
    LD DE,(L32_CURRENT+2)
    XOR A
    RET
io58_flush_read:
    LD HL,L32_CURRENT
    LD DE,PS37_ALIAS
    LD BC,4
    LDIR
    CALL io58_selected
    RET C
    LD A,(HL)
    AND 1
    LD C,A
    LD B,0
    CALL sv32_make_iv
    RET C
    JP pos37_read_cache
io58_flush_write:
    LD HL,(V32_SOURCE_ID)
    LD DE,(V32_SOURCE_ID+2)
    CALL n39_integer
    RET C
    LD HL,N39_R
    LD B,8
    XOR A
io58_flush_numeric:
    OR (HL)
    INC HL
    DJNZ io58_flush_numeric
    JR Z,io58_flush_boolean
    LD A,1
io58_flush_boolean:
    PUSH AF
    CALL io58_selected
    POP BC
    RET C
    LD A,(HL)
    AND 254
    OR B
    LD (HL),A
    XOR A
    RET
 ; local restores through the magic of whichever IO is selected at unwind,
; as mg.c writes IoFLAGS(GvIOp(PL_defoutgv)); it does not pin the old IO.
io58_flush_local:
    CALL io58_selected
    RET C
    LD A,(HL)
    AND 1
    LD C,A
    LD B,0
    CALL sv32_make_iv
    RET C
    LD (LC41_SAVED),HL
    LD (LC41_SAVED+2),DE
    LD (LC40_HINTS),HL
    LD (LC40_HINTS+2),DE
    LD A,134
    LD (LC32_KIND),A
    XOR A
    RET
io58_flush_zero:
    CALL io58_selected
    RET C
    RES 0,(HL)
    XOR A
    RET
io58_flush_restore:
    LD HL,(VC_ITEM+24)
    LD DE,(VC_ITEM+26)
    LD (LC41_SAVED),HL
    LD (LC41_SAVED+2),DE
    CALL n39_load
    RET C
    LD A,(N39_R)
    PUSH AF
    CALL io58_selected
    POP BC
    RET C
    LD A,(HL)
    AND 254
    OR B
    LD (HL),A
io58_flush_restore_row:
    LD HL,LC32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_LOCALS)
    LD DE,(X32_LOCALS+2)
    JP vec_read
