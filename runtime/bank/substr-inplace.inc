; Flat substring writes borrow ordinary PV descriptors instead of creating
; conversion temporaries and traversal vectors. An uncached, equal-length
; write may reuse an exclusively owned buffer. Otherwise splice builds a new
; buffer before publishing the target and alias metadata. SV owners may share
; the variable identity; buffer ownership decides whether bytes can be reused.
; No allocation/callback occurs between proving exclusivity and copying.
AW32_DIRECT EQU 0xE6A8
; Returns A=1/NC when done, A=0/NC for the ordinary path, or error/C.
substr32_try_inplace:
    LD A,1
    LD (AW32_DIRECT),A
    LD HL,(AW32_DEST)
    LD DE,(AW32_DEST+2)
    CALL sv32_view
    RET C
    PUSH HL
    LD DE,20
    ADD HL,DE
    LD A,(HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    POP HL
    JR Z,substr32_inplace_uncached
    XOR A
    LD (AW32_DIRECT),A
substr32_inplace_uncached:
    INC HL
    BIT 4,(HL)
    JP NZ,substr32_inplace_fallback
    LD A,(HL)
    AND 15
    LD (AW32_ENTRY+12),A
    LD DE,7
    ADD HL,DE
    LD DE,AW32_TARGET
    LD BC,4
    LDIR
    LD DE,AW32_ENTRY+4
    LD BC,8
    LDIR
    LD HL,(AW32_TARGET)
    LD DE,(AW32_TARGET+2)
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_PV
    JP NZ,substr32_inplace_fallback
    PUSH HL
    LD DE,3
    ADD HL,DE
    BIT 1,(HL)
    POP HL
    JP NZ,substr32_inplace_fallback
    INC HL
    BIT 7,(HL)
    JP NZ,substr32_inplace_fallback
    LD DE,7
    ADD HL,DE
    LD DE,P32_LEFT
    LD BC,12
    LDIR
    LD HL,(P32_LEFT)
    LD DE,(P32_LEFT+2)
    CALL buf_length
    RET C
    LD A,(BF_CACHE)
    CP 1
    JR NZ,substr32_inplace_shared
    LD A,(BF_CACHE+1)
    LD B,A
    LD A,(BF_CACHE+2)
    OR B
    LD B,A
    LD A,(BF_CACHE+3)
    OR B
    JR Z,substr32_inplace_buffer_ready
substr32_inplace_shared:
    XOR A
    LD (AW32_DIRECT),A
substr32_inplace_buffer_ready:
    ; Check the full target range before considering any mutation.
    LD BC,(P32_LEFT+4)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(P32_LEFT+6)
    SBC HL,BC
    JP C,mm_range
    EX DE,HL
    LD BC,(P32_LEFT+8)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(P32_LEFT+10)
    SBC HL,BC
    JP C,mm_range
    LD HL,(V32_SOURCE_ID)
    LD DE,(V32_SOURCE_ID+2)
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_PV
    JP NZ,substr32_inplace_fallback
    PUSH HL
    LD DE,3
    ADD HL,DE
    BIT 1,(HL)
    POP HL
    JP NZ,substr32_inplace_fallback
    LD DE,8
    ADD HL,DE
    LD DE,P32_RIGHT
    LD BC,12
    LDIR
    LD HL,P32_LEFT+8
    LD DE,SB32_LENGTH
    LD BC,4
    LDIR
    LD HL,AW32_ENTRY+4
    LD DE,SB32_OFFSET
    LD BC,9
    LDIR
    CALL substr32_effective_flags
    CALL substr32_range
    RET C
    LD HL,SB32_SIZE
    LD DE,AW32_REMOVED
    LD BC,4
    LDIR
    LD HL,P32_RIGHT+8
    LD DE,AW32_REPL_LEN
    LD BC,4
    LDIR
    CALL substr32_write_metadata
    RET C
    LD A,(AW32_DIRECT)
    OR A
    JP Z,substr32_flat_copy
    LD HL,(SB32_SIZE)
    LD DE,(P32_RIGHT+8)
    OR A
    SBC HL,DE
    JP NZ,substr32_flat_copy
    LD HL,(SB32_SIZE+2)
    LD DE,(P32_RIGHT+10)
    OR A
    SBC HL,DE
    JP NZ,substr32_flat_copy
    LD HL,P32_LEFT
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,(P32_LEFT+4)
    LD DE,(SB32_START)
    ADD HL,DE
    LD (BF_DST_POS),HL
    LD HL,(P32_LEFT+6)
    LD DE,(SB32_START+2)
    ADC HL,DE
    JP C,mm_range
    LD (BF_DST_POS+2),HL
    LD HL,P32_RIGHT
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,P32_RIGHT+4
    LD DE,BF_SRC_POS
    LD BC,4
    LDIR
    LD HL,P32_RIGHT+8
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    ; buf_copy validates both complete ranges before copying. It also handles
    ; overlap when the replacement is the same scalar as the target.
substr32_inplace_commit:
    CALL buf_copy
    RET C
    LD HL,(AW32_TARGET)
    LD DE,(AW32_TARGET+2)
    CALL sv32_view
    RET C
    INC HL
    LD (HL),0
    INC HL
    INC HL
    LD (HL),0
substr32_flat_publish:
    LD HL,(AW32_DEST)
    LD DE,(AW32_DEST+2)
    CALL sv32_view
    RET C
    INC HL
    LD A,(AW32_ENTRY+12)
    LD (HL),A
    LD DE,11
    ADD HL,DE
    EX DE,HL
    LD HL,AW32_ENTRY+4
    LD BC,8
    LDIR
    EX DE,HL
    CALL sv32_clear_owner
    RET C
substr32_inplace_done:
    LD A,1
    OR A
    RET
substr32_inplace_fallback:
    XOR A
    RET

; Inputs are borrowed from live SVs. Only AW32_NEW is an owned temporary.
; pv32_splice keeps both inputs unchanged, even for self replacement.
substr32_flat_copy:
    CALL substr32_copy_range
    LD HL,V32_SOURCE_ID
    LD DE,P32_OTHER
    LD BC,4
    LDIR
    LD HL,(AW32_TARGET)
    LD DE,(AW32_TARGET+2)
    CALL pv32_splice
    RET C
    LD (AW32_NEW),HL
    LD (AW32_NEW+2),DE
    LD (V32_SOURCE_ID),HL
    LD (V32_SOURCE_ID+2),DE
    LD HL,(AW32_TARGET)
    LD DE,(AW32_TARGET+2)
    CALL sv32_assign
    JR C,substr32_flat_failed
    LD HL,AW32_NEW
    CALL sv32_clear_owner
    RET C
    JP substr32_flat_publish
substr32_flat_failed:
    LD (AW32_ERRNO),A
    LD HL,AW32_NEW
    CALL sv32_clear_owner
    LD A,(AW32_ERRNO)
    SCF
    RET
