; pp.c S_do_chomp(..., false): mutate the same scalar/container traversal
; as chomp, but return the last removed character and never consult $/.
chop59_initialize:
    CALL sv32_new
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    XOR A
    RET
chop59_done:
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    JP run32_push_borrowed
chop59_scalar:
    LD A,1
    CALL alias32_resolve
    RET C
    LD (X32_TARGET),HL
    LD (X32_TARGET+2),DE
    CALL sv32_view
    RET C
    INC HL
    BIT 7,(HL)
    JP NZ,sv32_assign_readonly
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL scalar32_string
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    CALL unicode51_capture
    RET C
    CALL unicode51_bytes
    RET C
    OR A
    JR Z,chop59_mode_ready
    XOR A
    LD (U51_FLAGS),A
chop59_mode_ready:
    LD A,(U51_FLAGS)
    LD (CH59_UTF8),A
    LD HL,U51_RANGE
    LD DE,CH59_HAY
    LD BC,12
    LDIR
    LD HL,U51_RANGE+8
    LD DE,CH59_KEEP
    LD BC,4
    LDIR
    LD HL,(CH59_KEEP)
    LD DE,(CH59_KEEP+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,chop59_tail_ready
chop59_back:
    LD HL,(CH59_KEEP)
    LD DE,(CH59_KEEP+2)
    LD A,H
    OR L
    DEC HL
    JR NZ,chop59_back_low
    DEC DE
chop59_back_low:
    LD (CH59_KEEP),HL
    LD (CH59_KEEP+2),DE
    LD A,(CH59_UTF8)
    OR A
    JR Z,chop59_tail_ready
    CALL chomp59_tail_position
    RET C
    LD HL,(CH59_HAY)
    LD DE,(CH59_HAY+2)
    CALL buf_page
    RET C
    CALL byte32_map
    LD A,(HL)
    AND 0xC0
    CP 0x80
    JR NZ,chop59_tail_ready
    LD HL,(CH59_KEEP)
    LD DE,(CH59_KEEP+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,chop59_back
chop59_tail_ready:
    LD HL,CH59_KEEP
    LD DE,P32_OFFSET
    LD BC,4
    LDIR
    LD HL,(CH59_HAY+8)
    LD DE,(CH59_KEEP)
    OR A
    SBC HL,DE
    LD (P32_COUNT),HL
    LD HL,(CH59_HAY+10)
    LD DE,(CH59_KEEP+2)
    SBC HL,DE
    LD (P32_COUNT+2),HL
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL pv32_slice
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD A,(CH59_UTF8)
    OR A
    JR NZ,chop59_assign_prefix
    CALL sv32_view
    RET C
    INC HL
    INC HL
    INC HL
    RES 1,(HL)
chop59_assign_prefix:
    ; Empty and undef inputs keep their original value, as SvPV does.
    LD HL,(CH59_HAY+8)
    LD DE,(CH59_HAY+10)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,chomp59_cleanup
    LD HL,0
    LD (P32_OFFSET),HL
    LD (P32_OFFSET+2),HL
    LD HL,CH59_KEEP
    LD DE,P32_COUNT
    LD BC,4
    LDIR
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL pv32_slice
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD (V32_SOURCE_ID),HL
    LD (V32_SOURCE_ID+2),DE
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_assign
    RET C
    JP chomp59_cleanup
