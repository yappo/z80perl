U51_SUB_BYTES EQU 0xE950
U51_SUB_VALUE EQU 0xE954
U51_SUB_START EQU 0xE958
U51_SUB_END EQU 0xE95C

unicode51_sub_mode:
    CALL unicode51_bytes
    RET C
    LD (U51_SUB_BYTES),A
    RET
; Capture the PV while computing the logical length. Persistent substr
; aliases use the currently executing operation's bytes hint, as Perl does.
substr32_pv_length:
    LD (U51_SUB_VALUE),HL
    LD (U51_SUB_VALUE+2),DE
    LD A,(U51_SUB_BYTES)
    OR A
    JR NZ,unicode51_sub_byte_length
    CALL unicode51_length
    RET C
    JR unicode51_sub_length_ready
unicode51_sub_byte_length:
    CALL sv32_view
    RET C
    LD DE,16
    ADD HL,DE
    CALL named32_read_id
unicode51_sub_length_ready:
    LD (SB32_LENGTH),HL
    LD (SB32_LENGTH+2),DE
    XOR A
    RET
; Translate a checked character range to kernel byte positions without
; changing SB32_START/SIZE (alias metadata remains in character units).
unicode51_sub_range:
    CALL substr32_copy_range
    LD A,(U51_SUB_BYTES)
    OR A
    RET NZ
    LD HL,(U51_SUB_VALUE)
    LD DE,(U51_SUB_VALUE+2)
    CALL unicode51_flag
    RET C
    OR A
    RET Z
    LD HL,SB32_START
    LD DE,SB32_SIZE
    LD BC,U51_SUB_END
    CALL substr32_add
    RET C
    LD HL,SB32_START
    LD DE,U51_TARGET
    LD BC,4
    LDIR
    LD HL,(U51_SUB_VALUE)
    LD DE,(U51_SUB_VALUE+2)
    CALL unicode51_offset
    RET C
    LD (U51_SUB_START),HL
    LD (U51_SUB_START+2),DE
    LD HL,U51_SUB_END
    LD DE,U51_TARGET
    LD BC,4
    LDIR
    LD HL,(U51_SUB_VALUE)
    LD DE,(U51_SUB_VALUE+2)
    CALL unicode51_offset
    RET C
    LD (U51_SUB_END),HL
    LD (U51_SUB_END+2),DE
    LD HL,U51_SUB_END
    LD DE,U51_SUB_START
    LD BC,P32_COUNT
    CALL substr32_sub
    RET C
    LD HL,U51_SUB_START
    LD DE,P32_OFFSET
    LD BC,4
    LDIR
    XOR A
    RET
unicode51_sub_slice:
    CALL pv32_slice
    RET C
    LD A,(U51_SUB_BYTES)
    OR A
    CALL NZ,unicode51_clear_utf8
    RET
unicode51_sub_splice:
    LD A,(U51_SUB_BYTES)
    OR A
    JP NZ,pv32_splice_bytes
    JP pv32_splice
unicode51_alias_read_length:
    CALL unicode51_sub_mode
    RET C
    PUSH DE
    PUSH HL
    LD HL,(AR32_CURRENT)
    LD DE,(AR32_CURRENT+2)
    CALL sv32_view
    INC HL
    BIT 4,(HL)
    JR Z,unicode51_alias_read_ready
    LD A,1
    LD (U51_SUB_BYTES),A
unicode51_alias_read_ready:
    POP HL
    POP DE
    JP substr32_pv_length
