; M39 numeric workspace. F020..F0FF is disjoint from the bank gateway,
; directory caches and CPU stack. No Perl callback runs while it is live.
; A/B/R: eight little-endian payload bytes; +8=0 IV,1 UV,2 binary64.
; Expanded floating values use +9 sign, +10 exponent, +12 special.
N39_A EQU 0xF020
N39_B EQU 0xF030
N39_R EQU 0xF040
N39_T EQU 0xF050
N39_U EQU 0xF060
N39_V EQU 0xF070
N39_P EQU 0xF080
N39_W EQU 0xF090
N39_OP EQU 0xF0A0
N39_SIGN EQU 0xF0A1
N39_COUNT EQU 0xF0A2
N39_ERROR EQU 0xF0A3
N39_TEXT EQU 0xF0B0
N39_ORIGINAL_A EQU 0xF0D0
N39_ORIGINAL_B EQU 0xF0E0

; HL=destination, DE=source. Leaf helpers touch no banks or owners.
u64_copy:
    EX DE,HL
    LD BC,8
    LDIR
    RET
u64_zero:
    LD B,8
    XOR A
u64_zero_loop:
    LD (HL),A
    INC HL
    DJNZ u64_zero_loop
    RET
u64_iszero:
    LD B,8
    XOR A
u64_iszero_loop:
    OR (HL)
    INC HL
    DJNZ u64_iszero_loop
    RET
u64_add:
    LD B,8
    OR A
u64_add_loop:
    LD A,(DE)
    ADC A,(HL)
    LD (HL),A
    INC HL
    INC DE
    DJNZ u64_add_loop
    RET
u64_sub:
    LD B,8
    OR A
u64_sub_loop:
    LD A,(DE)
    LD C,A
    LD A,(HL)
    SBC A,C
    LD (HL),A
    INC HL
    INC DE
    DJNZ u64_sub_loop
    RET
u64_compare:
    LD BC,7
    ADD HL,BC
    EX DE,HL
    ADD HL,BC
    EX DE,HL
    LD B,8
u64_compare_loop:
    LD A,(DE)
    LD C,A
    LD A,(HL)
    CP C
    RET NZ
    DEC HL
    DEC DE
    DJNZ u64_compare_loop
    RET
u64_negate:
    LD B,8
    SCF
u64_negate_loop:
    LD A,(HL)
    CPL
    ADC A,0
    LD (HL),A
    INC HL
    DJNZ u64_negate_loop
    RET
u64_left:
    LD B,8
    OR A
u64_left_loop:
    RL (HL)
    INC HL
    DJNZ u64_left_loop
    RET
u64_right:
    LD BC,7
    ADD HL,BC
    LD B,8
    OR A
u64_right_loop:
    RR (HL)
    DEC HL
    DJNZ u64_right_loop
    RET
; Right shift with sticky bit, for round-to-nearest-even arithmetic.
u64_jam:
    PUSH HL
    CALL u64_right
    POP HL
    RET NC
    SET 0,(HL)
    RET

; Unsigned full product A*B -> P[16]. Inputs are preserved.
u64_multiply:
    LD HL,N39_T
    LD DE,N39_A
    CALL u64_copy
    LD HL,N39_T+8
    CALL u64_zero
    LD HL,N39_U
    LD DE,N39_B
    CALL u64_copy
    LD HL,N39_P
    CALL u64_zero
    CALL u64_zero
    ; Scan once: process only the multiplier's significant bits.
    LD HL,N39_U+7
    LD C,64
u64_multiply_scan:
    LD A,(HL)
    OR A
    JR NZ,u64_multiply_bits
    DEC HL
    LD A,C
    SUB 8
    LD C,A
    JR NZ,u64_multiply_scan
    RET
u64_multiply_bits:
    BIT 7,A
    JR NZ,u64_multiply_ready
    ADD A,A
    DEC C
    JR u64_multiply_bits
u64_multiply_ready:
    LD A,C
    LD (N39_COUNT),A
u64_multiply_loop:
    LD A,(N39_U)
    AND 1
    JR Z,u64_multiply_shift
    LD HL,N39_P
    LD DE,N39_T
    LD B,16
    OR A
u64_multiply_add:
    LD A,(DE)
    ADC A,(HL)
    LD (HL),A
    INC HL
    INC DE
    DJNZ u64_multiply_add
u64_multiply_shift:
    LD HL,N39_T
    LD B,16
    OR A
u64_multiply_left:
    RL (HL)
    INC HL
    DJNZ u64_multiply_left
    LD HL,N39_U
    CALL u64_right
    LD A,(N39_COUNT)
    DEC A
    LD (N39_COUNT),A
    JR NZ,u64_multiply_loop
    RET

; A/B unsigned division -> R quotient, U remainder; divisor must be nonzero.
u64_divide:
    LD HL,N39_R
    LD DE,N39_A
    CALL u64_copy
    LD HL,N39_U
    CALL u64_zero
    LD A,64
    LD (N39_COUNT),A
u64_divide_loop:
    LD HL,N39_R
    CALL u64_left
    LD HL,N39_U
    LD B,8
u64_divide_rem:
    RL (HL)
    INC HL
    DJNZ u64_divide_rem
    JR C,u64_divide_subtract
    LD HL,N39_U
    LD DE,N39_B
    CALL u64_compare
    JR C,u64_divide_next
u64_divide_subtract:
    LD HL,N39_U
    LD DE,N39_B
    CALL u64_sub
    LD HL,N39_R
    SET 0,(HL)
u64_divide_next:
    LD A,(N39_COUNT)
    DEC A
    LD (N39_COUNT),A
    JR NZ,u64_divide_loop
    XOR A
    RET

; Decimal digit extraction. HL points to an unsigned value updated in place.
; A=remainder 0..9, quotient retained at HL's original address.
u64_div10:
    LD DE,7
    ADD HL,DE
    LD B,8
u64_div10_scan:
    LD A,(HL)
    OR A
    JR NZ,u64_div10_ready
    DEC HL
    DJNZ u64_div10_scan
    RET
u64_div10_ready:
    XOR A
u64_div10_byte:
    LD C,8
u64_div10_bit:
    SLA (HL)
    RLA
    CP 10
    JR C,u64_div10_next
    SUB 10
    INC (HL)
u64_div10_next:
    DEC C
    JR NZ,u64_div10_bit
    DEC HL
    DJNZ u64_div10_byte
    RET
