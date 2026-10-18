; Numeric integer context truncates NV toward zero. As in fixed Perl's
; sv_2iuv conversion, overflow saturates to UV_MAX / IV_MIN; NaN becomes 0.
n39_integer:
    CALL n39_load
    RET C
n39_truncate:
    LD A,(N39_R+8)
    CP 2
    JR Z,n39_truncate_float
    XOR A
    RET
n39_truncate_float:
    PUSH IX
    LD IX,N39_R
    CALL f64_unpack
    LD A,(N39_R+12)
    CP 2
    JR Z,n39_truncate_zero
    OR A
    JR NZ,n39_truncate_limit
    LD HL,(N39_R+10)
    BIT 7,H
    JR NZ,n39_truncate_zero
    LD DE,64
    OR A
    SBC HL,DE
    JR NC,n39_truncate_limit
    LD HL,(N39_R+10)
    LD A,(N39_R+9)
    OR A
    JR Z,n39_truncate_shift
    LD A,L
    CP 63
    JR NC,n39_truncate_limit
n39_truncate_shift:
    LD A,L
    SUB 55
    JR C,n39_truncate_right_count
    JR Z,n39_truncate_sign
    LD (N39_COUNT),A
n39_truncate_left:
    LD HL,N39_R
    CALL u64_left
    LD A,(N39_COUNT)
    DEC A
    LD (N39_COUNT),A
    JR NZ,n39_truncate_left
    JR n39_truncate_sign
n39_truncate_right_count:
    NEG
    LD (N39_COUNT),A
n39_truncate_right:
    LD HL,N39_R
    CALL u64_right
    LD A,(N39_COUNT)
    DEC A
    LD (N39_COUNT),A
    JR NZ,n39_truncate_right
n39_truncate_sign:
    LD A,(N39_R+9)
    OR A
    JR NZ,n39_truncate_negative
    LD A,(N39_R+7)
    RLCA
    AND 1
    JR n39_truncate_kind
n39_truncate_negative:
    LD HL,N39_R
    CALL u64_negate
    XOR A
    JR n39_truncate_kind
n39_truncate_limit:
    LD A,(N39_R+9)
    OR A
    JR NZ,n39_truncate_min
    LD HL,N39_R
    LD B,8
n39_truncate_max:
    LD (HL),255
    INC HL
    DJNZ n39_truncate_max
    LD A,1
    JR n39_truncate_kind
n39_truncate_min:
    LD HL,N39_R
    CALL u64_zero
    LD A,128
    LD (N39_R+7),A
    XOR A
    JR n39_truncate_kind
n39_truncate_zero:
    LD HL,N39_R
    CALL u64_zero
n39_truncate_kind:
    LD (N39_R+8),A
    POP IX
    XOR A
    RET

; Legacy bounded counters must reject overflow rather than wrap. Callers
; handling source/array positions use n39_magnitude32 instead.
n39_i16:
    CALL n39_integer
    RET C
    CALL n39_small
    JP NZ,mm_range
    LD HL,(N39_R)
    XOR A
    RET
; Borrowed scalar -> absolute magnitude DE:HL and sign A=0/1. Magnitudes
; beyond unsigned32 saturate; they cannot alias an in-range managed offset.
n39_magnitude32:
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_IV
    JR NZ,n39_magnitude32_general
    LD HL,(S32_CACHE+8)
    BIT 7,H
    LD A,0
    JR Z,n39_magnitude32_small_ready
    CALL scalar32_negate
    LD A,1
n39_magnitude32_small_ready:
    LD DE,0
    OR A
    RET
n39_magnitude32_general:
    CALL n39_load_cache
    RET C
    CALL n39_truncate
    RET C
    PUSH IX
    LD IX,N39_R
    CALL n39_magnitude
    POP IX
    LD HL,N39_R+4
    LD B,4
    XOR A
n39_magnitude32_high:
    OR (HL)
    INC HL
    DJNZ n39_magnitude32_high
    LD HL,65535
    LD DE,65535
    JR NZ,n39_magnitude32_sign
    LD HL,(N39_R)
    LD DE,(N39_R+2)
n39_magnitude32_sign:
    LD A,(N39_R+9)
    RLCA
    AND 1
    RET
; Unsigned32 storage counts become positive language integers, never IV16.
n39_from_u32:
    PUSH DE
    PUSH HL
    LD HL,N39_R
    CALL u64_zero
    POP HL
    POP DE
    LD (N39_R),HL
    LD (N39_R+2),DE
    XOR A
    LD (N39_R+8),A
    RET
run39_count:
    LD A,D
    OR E
    JR NZ,run39_count_wide
    BIT 7,H
    JP Z,run32_number
run39_count_wide:
    CALL n39_from_u32
    JP run39_number

; sort's callback result is interpreted as an integer sign, not a 16-bit
; value. Small non-integral results therefore truncate to zero as in Perl.
n39_integer_order:
    CALL n39_integer
    RET C
    LD HL,N39_R
    CALL u64_iszero
    LD HL,0
    RET Z
    INC HL
    LD A,(N39_R+8)
    OR A
    RET NZ
    LD A,(N39_R+7)
    BIT 7,A
    RET Z
    LD HL,-1
    XOR A
    RET
