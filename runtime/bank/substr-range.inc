; Range translation shared by substr reads, replacements and persistent
; lvalues. Magnitudes are u32, separate from sign bits, so a negative offset
; can remain relative to the end after replacing it with more than 64 KiB.
; INPUT: LENGTH, OFFSET magnitude, COUNT magnitude, FLAGS:
; bit0 negative offset, bit1 negative length, bit2 length explicitly supplied.
; OUTPUT: START, SIZE in [0,LENGTH], A=0/NC; wholly outside A=19/C.
SB32_LENGTH EQU 0xE610
SB32_OFFSET EQU 0xE614
SB32_COUNT EQU 0xE618
SB32_FLAGS EQU 0xE61C
SB32_START_NEG EQU 0xE61D
SB32_END_NEG EQU 0xE61E
SB32_START EQU 0xE620
SB32_END EQU 0xE624
SB32_SIZE EQU 0xE628
MM_E_SUBSTR EQU 19

substr32_range:
    XOR A
    LD (SB32_START_NEG),A
    LD (SB32_END_NEG),A
    LD A,(SB32_FLAGS)
    AND 1
    JR NZ,substr32_negative_start
    LD HL,SB32_OFFSET
    LD DE,SB32_START
    LD BC,4
    LDIR
    LD HL,SB32_LENGTH
    LD DE,SB32_START
    LD BC,SB32_SIZE
    CALL substr32_sub
    JP C,substr32_outside
    JR substr32_end
substr32_negative_start:
    ; Perl passes -(IV)magnitude to its translator. A preserved negative
    ; origin with magnitude zero is still numeric zero, not an end offset.
    LD HL,(SB32_OFFSET)
    LD DE,(SB32_OFFSET+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,substr32_negative_nonzero
    LD (SB32_START),HL
    LD (SB32_START+2),DE
    JR substr32_end
substr32_negative_nonzero:
    LD HL,SB32_LENGTH
    LD DE,SB32_OFFSET
    LD BC,SB32_START
    CALL substr32_sub
    JR NC,substr32_end
    LD A,1
    LD (SB32_START_NEG),A
    LD HL,SB32_OFFSET
    LD DE,SB32_LENGTH
    LD BC,SB32_START
    CALL substr32_sub
substr32_end:
    LD A,(SB32_FLAGS)
    AND 4
    JR Z,substr32_end_at_length
    LD A,(SB32_FLAGS)
    AND 2
    JR NZ,substr32_negative_length
    LD A,(SB32_START_NEG)
    OR A
    JR NZ,substr32_end_before_start
    LD HL,SB32_START
    LD DE,SB32_COUNT
    LD BC,SB32_END
    CALL substr32_add
    JR NC,substr32_clip
substr32_end_at_length:
    LD HL,SB32_LENGTH
    LD DE,SB32_END
    LD BC,4
    LDIR
    JR substr32_clip
substr32_end_before_start:
    LD HL,SB32_COUNT
    LD DE,SB32_START
    LD BC,SB32_END
    CALL substr32_sub
    JR NC,substr32_clip
    ; Only the end sign is required when both endpoints are before zero.
    LD A,1
    LD (SB32_END_NEG),A
    JR substr32_clip
substr32_negative_length:
    LD HL,SB32_LENGTH
    LD DE,SB32_COUNT
    LD BC,SB32_END
    CALL substr32_sub
    JR NC,substr32_clip
    LD A,1
    LD (SB32_END_NEG),A
substr32_clip:
    LD A,(SB32_END_NEG)
    OR A
    JR Z,substr32_clip_start
    LD A,(SB32_START_NEG)
    OR A
    JR NZ,substr32_outside
    LD HL,0
    LD (SB32_END),HL
    LD (SB32_END+2),HL
substr32_clip_start:
    LD A,(SB32_START_NEG)
    OR A
    JR Z,substr32_clip_end
    LD HL,0
    LD (SB32_START),HL
    LD (SB32_START+2),HL
substr32_clip_end:
    LD HL,SB32_LENGTH
    LD DE,SB32_END
    LD BC,SB32_SIZE
    CALL substr32_sub
    JR NC,substr32_size
    LD HL,SB32_LENGTH
    LD DE,SB32_END
    LD BC,4
    LDIR
substr32_size:
    LD HL,SB32_END
    LD DE,SB32_START
    LD BC,SB32_SIZE
    CALL substr32_sub
    JR NC,substr32_ready
    LD HL,0
    LD (SB32_SIZE),HL
    LD (SB32_SIZE+2),HL
substr32_ready:
    XOR A
    RET
substr32_outside:
    LD A,MM_E_SUBSTR
    SCF
    RET

; Arithmetic on 4 little-endian bytes, safe for in-place result. No sign
; interpretation: carry/borrow leaves the high byte. Preserve IX/IY.
substr32_sub:
    PUSH IX
    PUSH BC
    POP IX
    LD C,4
    OR A
substr32_sub_byte:
    LD A,(DE)
    LD B,A
    LD A,(HL)
    SBC A,B
    LD (IX+0),A
    INC HL
    INC DE
    INC IX
    DEC C
    JR NZ,substr32_sub_byte
    POP IX
    RET
substr32_add:
    PUSH IX
    PUSH BC
    POP IX
    LD C,4
    OR A
substr32_add_byte:
    LD A,(DE)
    LD B,A
    LD A,(HL)
    ADC A,B
    LD (IX+0),A
    INC HL
    INC DE
    INC IX
    DEC C
    JR NZ,substr32_add_byte
    POP IX
    RET
