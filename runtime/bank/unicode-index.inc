U51_INDEX_MAX EQU 0xE960
U51_INDEX_LAST EQU 0xE964

unicode51_index_prepare:
    CALL unicode51_bytes
    RET C
    OR A
    JR Z,unicode51_index_align
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL unicode51_clear_utf8
    RET C
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL unicode51_clear_utf8
    RET C
unicode51_index_align:
    LD HL,X32_LEFT
    LD DE,X32_RIGHT
    CALL unicode51_align
    RET C
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,X32_INDEX_HAY
    LD BC,12
    LDIR
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,X32_INDEX_NEEDLE
    LD BC,12
    LDIR
    LD HL,65535
    LD (U51_INDEX_LAST),HL
    LD (U51_INDEX_LAST+2),HL
    XOR A
    RET
unicode51_index_offset:
    LD HL,X32_INDEX_POSITION
    LD DE,U51_TARGET
    LD BC,4
    LDIR
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL unicode51_offset
    RET C
    LD (X32_INDEX_POSITION),HL
    LD (X32_INDEX_POSITION+2),DE
    XOR A
    RET
unicode51_index_found:
    LD A,(X32_OP+2)
    AND 1
    JR Z,unicode51_index_return
    LD HL,X32_INDEX_POSITION
    LD DE,U51_INDEX_LAST
    LD BC,4
    LDIR
    JP run51_index_continue
unicode51_index_return:
    LD HL,X32_INDEX_POSITION
    LD DE,U51_TARGET
    LD BC,4
    LDIR
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL unicode51_charpos
    RET C
    JP run51_index_number
unicode51_index_missing:
    LD A,(X32_OP+2)
    AND 1
    JR Z,unicode51_index_absent
    LD HL,U51_INDEX_LAST
    LD DE,X32_INDEX_POSITION
    LD BC,4
    LDIR
    LD HL,(U51_INDEX_LAST+2)
    INC HL
    LD A,H
    OR L
    JR NZ,unicode51_index_return
unicode51_index_absent:
    LD HL,65535
    JP run32_string_number
unicode51_index_reverse_limit:
    LD A,(X32_OP+2)
    AND 1
    JR Z,unicode51_index_limit_done
    LD HL,(X32_INDEX_LIMIT)
    LD DE,(X32_INDEX_POSITION)
    OR A
    SBC HL,DE
    LD HL,(X32_INDEX_LIMIT+2)
    LD DE,(X32_INDEX_POSITION+2)
    SBC HL,DE
    JR C,unicode51_index_reverse_start
    LD HL,X32_INDEX_POSITION
    LD DE,X32_INDEX_LIMIT
    LD BC,4
    LDIR
unicode51_index_reverse_start:
    LD HL,0
    LD (X32_INDEX_POSITION),HL
    LD (X32_INDEX_POSITION+2),HL
unicode51_index_limit_done:
    XOR A
    RET
semantic32_51_rindex:
    LD HL,1
    JR semantic51_rindex_build
semantic32_51_rindex_call:
    LD HL,2
semantic51_rindex_build:
    LD A,89
    CALL semantic32_string_fixed
    RET C
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    INC HL
    INC HL
    SET 0,(HL)
    XOR A
    RET
