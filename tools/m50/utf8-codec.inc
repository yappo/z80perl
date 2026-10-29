; M50 instruction-only prototype, not linked into the production runtime.
; Callers stage at most 13 bytes. No allocations, callbacks or I/O occur.
; MODE=0: Perl extended UTF-8 through IV_MAX; MODE=1: Unicode scalar UTF-8.
; encode: VALUE:u64 -> ENCODED[13], A=length/NC. VALUE is unchanged.
; decode: HL=bytes, B=available -> VALUE:u64, A=used/NC, HL=next byte.
; Failure: C, A=1 truncated, 2 malformed, 3 overflow, 4 non-scalar,
; 5 overlong. A failed decode does not authorize consumption by the caller.
U50_VALUE EQU 0xE800
U50_SHIFT EQU 0xE808
U50_ENCODED EQU 0xE810
U50_MODE EQU 0xE81D
U50_LENGTH EQU 0xE81E
U50_REMAIN EQU 0xE81F
U50_WRITE EQU 0xE820
U50_AVAILABLE EQU 0xE822
U50_EXPECTED EQU 0xE823
U50_NEED EQU 0xE824
U50_BYTE EQU 0xE825

u50_check_value:
    LD A,(U50_VALUE+7)
    BIT 7,A
    JR NZ,u50_overflow
    LD A,(U50_MODE)
    OR A
    RET Z
    LD HL,U50_VALUE+3
    LD B,5
    XOR A
u50_high_bytes:
    OR (HL)
    INC HL
    DJNZ u50_high_bytes
    JR NZ,u50_non_scalar
    LD A,(U50_VALUE+2)
    CP 17
    JR NC,u50_non_scalar
    OR A
    RET NZ
    LD A,(U50_VALUE+1)
    AND 0xF8
    CP 0xD8
    JR Z,u50_non_scalar
    XOR A
    RET
u50_overflow:
    LD A,3
    SCF
    RET
u50_non_scalar:
    LD A,4
    SCF
    RET

u50_encode:
    CALL u50_check_value
    RET C
    PUSH IX
    LD IX,u50_limits
u50_choose_length:
    CALL u50_below_limit
    JR C,u50_chosen
    LD DE,10
    ADD IX,DE
    JR u50_choose_length
u50_chosen:
    LD A,(IX+8)
    LD (U50_LENGTH),A
    DEC A
    LD (U50_REMAIN),A
    LD E,A
    LD D,0
    LD HL,U50_ENCODED
    ADD HL,DE
    LD (U50_WRITE),HL
    LD HL,U50_VALUE
    LD DE,U50_SHIFT
    LD BC,8
    LDIR
u50_encode_next:
    LD A,(U50_REMAIN)
    OR A
    JR Z,u50_encode_lead
    LD A,(U50_SHIFT)
    AND 63
    OR 128
    LD HL,(U50_WRITE)
    LD (HL),A
    DEC HL
    LD (U50_WRITE),HL
    LD B,6
u50_encode_shift:
    LD HL,U50_SHIFT+7
    SRL (HL)
    DEC HL
    RR (HL)
    DEC HL
    RR (HL)
    DEC HL
    RR (HL)
    DEC HL
    RR (HL)
    DEC HL
    RR (HL)
    DEC HL
    RR (HL)
    DEC HL
    RR (HL)
    DJNZ u50_encode_shift
    LD HL,U50_REMAIN
    DEC (HL)
    JR u50_encode_next
u50_encode_lead:
    LD A,(U50_SHIFT)
    OR (IX+9)
    LD (U50_ENCODED),A
    LD A,(U50_LENGTH)
    OR A
    POP IX
    RET
u50_below_limit:
    PUSH IX
    LD DE,7
    ADD IX,DE
    LD HL,U50_VALUE+7
    LD B,8
u50_compare_byte:
    LD A,(HL)
    CP (IX+0)
    JR NZ,u50_compared
    DEC HL
    DEC IX
    DJNZ u50_compare_byte
u50_compared:
    POP IX
    RET
; Exclusive upper bound, width and leading-byte mask.
u50_limits:
    DB 0x80,0,0,0,0,0,0,0,1,0
    DB 0,8,0,0,0,0,0,0,2,0xC0
    DB 0,0,1,0,0,0,0,0,3,0xE0
    DB 0,0,0x20,0,0,0,0,0,4,0xF0
    DB 0,0,0,4,0,0,0,0,5,0xF8
    DB 0,0,0,0x80,0,0,0,0,6,0xFC
    DB 0,0,0,0,0x10,0,0,0,7,0xFE
    DB 0,0,0,0,0,0,0,0x80,13,0xFF

u50_decode:
    PUSH IX
    PUSH HL
    POP IX
    LD A,B
    LD (U50_AVAILABLE),A
    LD HL,U50_VALUE
    LD DE,U50_VALUE+1
    LD BC,7
    LD (HL),0
    LDIR
    CALL u50_take
    JP C,u50_decode_done
    CP 128
    LD B,1
    JP C,u50_decode_start
    CP 0xC2
    JP C,u50_malformed
    CP 0xE0
    LD B,2
    LD C,31
    JR C,u50_decode_mask
    CP 0xF0
    LD B,3
    LD C,15
    JR C,u50_decode_mask
    CP 0xF8
    LD B,4
    LD C,7
    JR C,u50_decode_mask
    CP 0xFC
    LD B,5
    LD C,3
    JR C,u50_decode_mask
    CP 0xFE
    LD B,6
    LD C,1
    JR C,u50_decode_mask
    CP 0xFF
    LD B,7
    LD C,0
    JR C,u50_decode_mask
    LD B,13
u50_decode_mask:
    AND C
u50_decode_start:
    LD (U50_VALUE),A
    LD A,B
    LD (U50_EXPECTED),A
    DEC A
    LD (U50_NEED),A
u50_decode_next:
    LD A,(U50_NEED)
    OR A
    JR Z,u50_decode_validate
    CALL u50_take
    JR C,u50_decode_done
    LD C,A
    AND 0xC0
    CP 0x80
    JR NZ,u50_malformed
    LD A,C
    AND 63
    LD (U50_BYTE),A
    LD C,6
u50_decode_shift:
    LD HL,U50_VALUE
    LD B,8
    OR A
u50_shift_byte:
    RL (HL)
    INC HL
    DJNZ u50_shift_byte
    JR C,u50_decode_overflow
    DEC C
    JR NZ,u50_decode_shift
    LD HL,U50_VALUE
    LD A,(U50_BYTE)
    OR (HL)
    LD (HL),A
    LD HL,U50_NEED
    DEC (HL)
    JR u50_decode_next
u50_decode_validate:
    CALL u50_encode
    JR C,u50_decode_done
    LD B,A
    LD A,(U50_EXPECTED)
    CP B
    JR NZ,u50_overlong
    OR A
    JR u50_decode_done
u50_overlong:
    LD A,5
    SCF
    JR u50_decode_done
u50_decode_overflow:
    LD A,3
    SCF
    JR u50_decode_done
u50_malformed:
    LD A,2
    SCF
u50_decode_done:
    PUSH IX
    POP HL
    POP IX
    RET
u50_take:
    LD A,(U50_AVAILABLE)
    OR A
    JR Z,u50_truncated
    DEC A
    LD (U50_AVAILABLE),A
    LD A,(IX+0)
    INC IX
    OR A
    RET
u50_truncated:
    LD A,1
    SCF
    RET
