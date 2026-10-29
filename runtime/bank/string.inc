; Immutable PV byte ranges. These entries accept PV scalars after language
; string conversion and signed substr clipping have taken place. Their u32
; offsets/lengths are byte counts, independent of 16-bit language IVs.
; slice(DE:HL source, P32_OFFSET, P32_COUNT) -> owned mutable PV snapshot.
; splice(DE:HL source, P32_OTHER replacement, OFFSET, COUNT) -> owned PV.
; concat(DE:HL left, P32_OTHER right) -> owned PV. Inputs remain unchanged.
; All three reject invalid ranges and allocation failure before publication.
P32_LEFT EQU 0xE340
P32_RIGHT EQU 0xE34C
P32_OFFSET EQU 0xE358
P32_COUNT EQU 0xE35C
P32_OTHER EQU 0xE360
P32_NEW_BUFFER EQU 0xE364
P32_NEW_LENGTH EQU 0xE368
P32_TAIL_LENGTH EQU 0xE36C
P32_END EQU 0xE370
P32_RESULT EQU 0xE374
P32_ERRNO EQU 0xE378

pv32_capture:
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_PV
    JP NZ,av32_type_error
    INC HL
    INC HL
    INC HL
    LD A,(HL)
    AND V51_UTF8
    LD (P51_FLAGS),A
    LD DE,5
    ADD HL,DE
    LD DE,P32_LEFT
    LD BC,12
    LDIR
    XOR A
    RET
; Save offset+count, checking addition and the complete u32 source range.
pv32_range:
    LD HL,(P32_OFFSET)
    LD BC,(P32_COUNT)
    ADD HL,BC
    LD (P32_END),HL
    LD HL,(P32_OFFSET+2)
    LD BC,(P32_COUNT+2)
    ADC HL,BC
    JP C,mm_range
    LD (P32_END+2),HL
    LD HL,(P32_LEFT+8)
    LD BC,(P32_END)
    OR A
    SBC HL,BC
    LD (P32_TAIL_LENGTH),HL
    LD HL,(P32_LEFT+10)
    LD BC,(P32_END+2)
    SBC HL,BC
    JP C,mm_range
    LD (P32_TAIL_LENGTH+2),HL
    XOR A
    RET
pv32_slice:
    CALL pv32_capture
    RET C
    CALL pv32_range
    RET C
    LD HL,(P32_LEFT)
    LD DE,(P32_LEFT+2)
    CALL sv32_make_pv
    RET C
    LD (P32_RESULT),HL
    LD (P32_RESULT+2),DE
    CALL sv32_view
    LD DE,12
    ADD HL,DE
    PUSH HL
    LD HL,(P32_LEFT+4)
    LD DE,(P32_OFFSET)
    ADD HL,DE
    LD (P32_END),HL
    LD HL,(P32_LEFT+6)
    LD DE,(P32_OFFSET+2)
    ADC HL,DE
    LD (P32_END+2),HL
    POP DE
    LD HL,P32_END
    LD BC,4
    LDIR
    LD HL,P32_COUNT
    LD BC,4
    LDIR
pv32_result:
    LD HL,(P32_RESULT)
    LD DE,(P32_RESULT+2)
    LD A,(P51_FLAGS)
    OR A
    CALL NZ,unicode51_set_utf8
    RET

pv32_concat_bytes:
    CALL pv32_capture
    RET C
    LD HL,P32_LEFT+8
    LD DE,P32_OFFSET
    LD BC,4
    LDIR
    LD HL,0
    LD (P32_COUNT),HL
    LD (P32_COUNT+2),HL
    JR pv32_splice_loaded
pv32_splice_bytes:
    CALL pv32_capture
    RET C
pv32_splice_loaded:
    CALL pv32_range
    RET C
    LD HL,(P32_OTHER)
    LD DE,(P32_OTHER+2)
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_PV
    JP NZ,av32_type_error
    LD DE,8
    ADD HL,DE
    LD DE,P32_RIGHT
    LD BC,12
    LDIR
    LD HL,(P32_LEFT+8)
    LD BC,(P32_COUNT)
    OR A
    SBC HL,BC
    LD (P32_NEW_LENGTH),HL
    LD HL,(P32_LEFT+10)
    LD BC,(P32_COUNT+2)
    SBC HL,BC
    LD (P32_NEW_LENGTH+2),HL
    LD HL,(P32_NEW_LENGTH)
    LD BC,(P32_RIGHT+8)
    ADD HL,BC
    LD (P32_NEW_LENGTH),HL
    LD HL,(P32_NEW_LENGTH+2)
    LD BC,(P32_RIGHT+10)
    ADC HL,BC
    JP C,buf_overflow
    LD D,H
    LD E,L
    LD HL,(P32_NEW_LENGTH)
    CALL buf_new
    RET C
    LD (P32_NEW_BUFFER),HL
    LD (P32_NEW_BUFFER+2),DE
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    ; Prefix from the source's own range, not from byte zero of its buffer.
    LD HL,P32_LEFT
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,P32_LEFT+4
    LD DE,BF_SRC_POS
    LD BC,4
    LDIR
    LD HL,P32_OFFSET
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    CALL buf_copy
    JP C,pv32_failed
    ; Replacement is also a frozen byte range. It can share the source.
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
    LD HL,P32_OFFSET
    LD DE,BF_DST_POS
    LD BC,4
    LDIR
    CALL buf_copy
    JR C,pv32_failed
    ; Tail begins after the removed range.
    LD HL,P32_LEFT
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,P32_TAIL_LENGTH
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    LD HL,(P32_LEFT+4)
    LD BC,(P32_END)
    ADD HL,BC
    LD (BF_SRC_POS),HL
    LD HL,(P32_LEFT+6)
    LD BC,(P32_END+2)
    ADC HL,BC
    LD (BF_SRC_POS+2),HL
    LD HL,(P32_OFFSET)
    LD BC,(P32_RIGHT+8)
    ADD HL,BC
    LD (BF_DST_POS),HL
    LD HL,(P32_OFFSET+2)
    LD BC,(P32_RIGHT+10)
    ADC HL,BC
    LD (BF_DST_POS+2),HL
    CALL buf_copy
    JR C,pv32_failed
    LD HL,(P32_NEW_BUFFER)
    LD DE,(P32_NEW_BUFFER+2)
    CALL sv32_make_pv
    JR C,pv32_failed
    LD (P32_RESULT),HL
    LD (P32_RESULT+2),DE
    LD HL,(P32_NEW_BUFFER)
    LD DE,(P32_NEW_BUFFER+2)
    CALL buf_release
    RET C
    JP pv32_result
pv32_failed:
    LD (P32_ERRNO),A
    LD HL,(P32_NEW_BUFFER)
    LD DE,(P32_NEW_BUFFER+2)
    CALL buf_release
    LD A,(P32_ERRNO)
    SCF
    RET
