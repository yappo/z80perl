; Software binary64. Expanded significands have bit 55 as the implicit one
; and three guard/round/sticky bits. Rounding is nearest, ties to even.
; IX points to a 16-byte numeric slot. Scratch contains no managed owners.
f64_unpack:
    XOR A
    LD (IX+9),A
    LD (IX+12),A
    LD (IX+10),55
    LD (IX+11),0
    LD A,(IX+8)
    CP 2
    JR Z,f64_unpack_float
    OR A
    JR NZ,f64_normalize
    BIT 7,(IX+7)
    JR Z,f64_normalize
    LD (IX+9),128
    PUSH IX
    POP HL
    CALL u64_negate
    JR f64_normalize
f64_unpack_float:
    LD A,(IX+7)
    AND 128
    LD (IX+9),A
    LD A,(IX+7)
    AND 127
    LD H,0
    LD L,A
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD A,(IX+6)
    RRCA
    RRCA
    RRCA
    RRCA
    AND 15
    OR L
    LD L,A
    LD A,(IX+6)
    AND 15
    LD (IX+6),A
    LD (IX+7),0
    LD DE,2047
    OR A
    SBC HL,DE
    JR Z,f64_unpack_special
    ADD HL,DE
    LD A,H
    OR L
    JR Z,f64_unpack_subnormal
    SET 4,(IX+6)
    LD DE,1023
    OR A
    SBC HL,DE
    JR f64_unpack_exponent
f64_unpack_subnormal:
    LD HL,-1022
f64_unpack_exponent:
    LD (IX+10),L
    LD (IX+11),H
    LD B,3
f64_unpack_shift:
    PUSH BC
    PUSH IX
    POP HL
    CALL u64_left
    POP BC
    DJNZ f64_unpack_shift
    JR f64_normalize
f64_unpack_special:
    PUSH IX
    POP HL
    CALL u64_iszero
    LD A,1
    JR Z,f64_unpack_special_ready
    INC A
f64_unpack_special_ready:
    LD (IX+12),A
    RET
f64_normalize:
    PUSH IX
    POP HL
    CALL u64_iszero
    RET Z
f64_normalize_right:
    LD A,(IX+7)
    OR A
    JR Z,f64_normalize_left
    PUSH IX
    POP HL
    CALL u64_jam
    LD L,(IX+10)
    LD H,(IX+11)
    INC HL
    LD (IX+10),L
    LD (IX+11),H
    JR f64_normalize_right
f64_normalize_left:
    BIT 7,(IX+6)
    RET NZ
    PUSH IX
    POP HL
    CALL u64_left
    LD L,(IX+10)
    LD H,(IX+11)
    DEC HL
    LD (IX+10),L
    LD (IX+11),H
    JR f64_normalize_left

f64_operands:
    LD IX,N39_A
    CALL f64_operand
    LD IX,N39_B
    JP f64_operand
; Conversion to NV rounds each integer before a floating operation, just as
; Perl's SvNV conversion does. Keeping extra integer bits until the final
; arithmetic rounding would silently introduce extended precision.
f64_operand:
    LD A,(IX+8)
    CP 2
    JP Z,f64_unpack
    CALL f64_unpack
    PUSH IX
    POP DE
    LD HL,N39_R
    CALL n39_copy_slot
    PUSH IX
    CALL f64_pack
    POP IX
    PUSH IX
    POP HL
    LD DE,N39_R
    CALL n39_copy_slot
    JP f64_unpack
f64_nan:
    LD HL,N39_R
    CALL u64_zero
    LD HL,0x7FF8
    LD (N39_R+6),HL
    JR f64_done
f64_infinity:
    LD HL,N39_R
    CALL u64_zero
    LD A,(N39_R+9)
    OR 127
    LD (N39_R+7),A
    LD A,240
    LD (N39_R+6),A
    JR f64_done
f64_zero:
    LD HL,N39_R
    CALL u64_zero
    LD A,(N39_R+9)
    LD (N39_R+7),A
f64_done:
    LD A,2
    LD (N39_R+8),A
    XOR A
    RET
f64_pack:
    LD IX,N39_R
    LD A,(IX+12)
    CP 2
    JP Z,f64_nan
    OR A
    JP NZ,f64_infinity
    PUSH IX
    POP HL
    CALL u64_iszero
    JR Z,f64_zero
    CALL f64_normalize
f64_pack_underflow:
    LD HL,(N39_R+10)
    LD DE,-1022
    OR A
    SBC HL,DE
    JP P,f64_pack_round
    LD HL,N39_R
    CALL u64_jam
    LD HL,(N39_R+10)
    INC HL
    LD (N39_R+10),HL
    JR f64_pack_underflow
f64_pack_round:
    LD A,(N39_R)
    AND 7
    CP 4
    JR C,f64_pack_rounded
    JR NZ,f64_pack_increment
    LD A,(N39_R)
    AND 8
    JR Z,f64_pack_rounded
f64_pack_increment:
    LD HL,N39_T
    CALL u64_zero
    LD A,8
    LD (N39_T),A
    LD HL,N39_R
    LD DE,N39_T
    CALL u64_add
    LD A,(N39_R+7)
    OR A
    JR Z,f64_pack_rounded
    LD HL,N39_R
    CALL u64_right
    LD HL,(N39_R+10)
    INC HL
    LD (N39_R+10),HL
f64_pack_rounded:
    LD HL,(N39_R+10)
    LD DE,1023
    OR A
    SBC HL,DE
    JR Z,f64_pack_finite
    JP P,f64_infinity
f64_pack_finite:
    LD B,3
f64_pack_shift:
    PUSH BC
    LD HL,N39_R
    CALL u64_right
    POP BC
    DJNZ f64_pack_shift
    LD HL,(N39_R+10)
    LD DE,1023
    ADD HL,DE
    LD A,(N39_R+6)
    BIT 4,A
    JR NZ,f64_pack_normal
    LD HL,0
f64_pack_normal:
    AND 15
    LD C,A
    LD A,L
    AND 15
    RLCA
    RLCA
    RLCA
    RLCA
    OR C
    LD (N39_R+6),A
    SRL H
    RR L
    SRL H
    RR L
    SRL H
    RR L
    SRL H
    RR L
    LD A,(N39_R+9)
    OR L
    LD (N39_R+7),A
    JP f64_done

; A +/- B, after unpack. Swap complete slots to align the smaller operand.
f64_add:
    LD A,(N39_A+12)
    CP 2
    JP Z,f64_nan
    LD A,(N39_B+12)
    CP 2
    JP Z,f64_nan
    LD A,(N39_A+12)
    OR A
    JR Z,f64_add_b_special
    LD A,(N39_B+12)
    OR A
    JR Z,f64_a_result
    LD A,(N39_A+9)
    LD B,A
    LD A,(N39_B+9)
    XOR B
    JP NZ,f64_nan
    JR f64_a_result
f64_add_b_special:
    LD A,(N39_B+12)
    OR A
    JP NZ,f64_b_result
    LD HL,N39_A
    CALL u64_iszero
    JR NZ,f64_add_a_nonzero
    LD HL,N39_B
    CALL u64_iszero
    JP NZ,f64_b_result
    LD A,(N39_A+9)
    LD B,A
    LD A,(N39_B+9)
    AND B
    LD (N39_R+9),A
    JP f64_zero
f64_add_a_nonzero:
    LD HL,N39_B
    CALL u64_iszero
    JP Z,f64_a_result
    LD HL,(N39_A+10)
    LD DE,(N39_B+10)
    OR A
    SBC HL,DE
    JP P,f64_add_align
    LD HL,N39_A
    LD DE,N39_B
    LD B,16
f64_add_swap:
    LD A,(DE)
    LD C,(HL)
    LD (HL),A
    LD A,C
    LD (DE),A
    INC HL
    INC DE
    DJNZ f64_add_swap
f64_add_align:
    LD HL,(N39_A+10)
    LD DE,(N39_B+10)
    OR A
    SBC HL,DE
    LD A,H
    OR A
    JR NZ,f64_add_tiny
    LD A,L
    CP 64
    JR NC,f64_add_tiny
    LD (N39_COUNT),A
f64_add_shift:
    LD A,(N39_COUNT)
    OR A
    JR Z,f64_add_aligned
    DEC A
    LD (N39_COUNT),A
    LD HL,N39_B
    CALL u64_jam
    JR f64_add_shift
f64_add_tiny:
    LD HL,N39_B
    CALL u64_iszero
    LD C,0
    JR Z,f64_add_tiny_value
    INC C
f64_add_tiny_value:
    PUSH BC
    LD HL,N39_B
    CALL u64_zero
    POP BC
    LD A,C
    LD (N39_B),A
f64_add_aligned:
    LD HL,N39_R
    LD DE,N39_A
    CALL n39_copy_slot
    LD A,(N39_A+9)
    LD B,A
    LD A,(N39_B+9)
    XOR B
    JR NZ,f64_add_opposite
    LD HL,N39_R
    LD DE,N39_B
    CALL u64_add
    JP f64_pack
f64_add_opposite:
    LD HL,N39_A
    LD DE,N39_B
    CALL u64_compare
    JR C,f64_add_b_larger
    JR NZ,f64_add_subtract
    XOR A
    LD (N39_R+9),A
    JP f64_zero
f64_add_subtract:
    LD HL,N39_R
    LD DE,N39_B
    CALL u64_sub
    JP f64_pack
f64_add_b_larger:
    LD HL,N39_R
    LD DE,N39_B
    CALL u64_copy
    LD A,(N39_B+9)
    LD (N39_R+9),A
    LD HL,N39_R
    LD DE,N39_A
    CALL u64_sub
    JP f64_pack
f64_a_result:
    LD DE,N39_A
    JR f64_copy_result
f64_b_result:
    LD DE,N39_B
f64_copy_result:
    LD HL,N39_R
    CALL n39_copy_slot
    JP f64_pack
n39_copy_slot:
    EX DE,HL
    LD BC,16
    LDIR
    RET

f64_product_sign:
    LD A,(N39_A+9)
    LD B,A
    LD A,(N39_B+9)
    XOR B
    LD (N39_R+9),A
    XOR A
    LD (N39_R+12),A
    RET
f64_multiply:
    CALL f64_product_sign
    LD A,(N39_A+12)
    CP 2
    JP Z,f64_nan
    LD A,(N39_B+12)
    CP 2
    JP Z,f64_nan
    LD A,(N39_A+12)
    LD B,A
    LD A,(N39_B+12)
    OR B
    JR Z,f64_multiply_finite
    LD A,(N39_A+12)
    OR A
    JR NZ,f64_multiply_b_zero
    LD HL,N39_A
    CALL u64_iszero
    JP Z,f64_nan
f64_multiply_b_zero:
    LD A,(N39_B+12)
    OR A
    JP NZ,f64_infinity
    LD HL,N39_B
    CALL u64_iszero
    JP Z,f64_nan
    JP f64_infinity
f64_multiply_finite:
    LD HL,(N39_A+10)
    LD DE,(N39_B+10)
    ADD HL,DE
    LD (N39_R+10),HL
    CALL u64_multiply
    ; Shift 48 bits in bytes, preserving discarded bits for rounding.
    LD HL,N39_P
    LD B,6
    XOR A
f64_multiply_sticky:
    OR (HL)
    INC HL
    DJNZ f64_multiply_sticky
    PUSH AF
    LD HL,N39_P+6
    LD DE,N39_P
    LD BC,10
    LDIR
    LD HL,N39_P+10
    LD B,6
    XOR A
f64_multiply_clear:
    LD (HL),A
    INC HL
    DJNZ f64_multiply_clear
    POP AF
    OR A
    JR Z,f64_multiply_shift_ready
    LD HL,N39_P
    SET 0,(HL)
f64_multiply_shift_ready:
    LD A,7
    LD (N39_COUNT),A
f64_multiply_shift:
    LD HL,N39_P+15
    LD B,16
    OR A
f64_multiply_right:
    RR (HL)
    DEC HL
    DJNZ f64_multiply_right
    JR NC,f64_multiply_next
    LD HL,N39_P
    SET 0,(HL)
f64_multiply_next:
    LD A,(N39_COUNT)
    DEC A
    LD (N39_COUNT),A
    JR NZ,f64_multiply_shift
    LD HL,N39_R
    LD DE,N39_P
    CALL u64_copy
    JP f64_pack

f64_divide:
    CALL f64_product_sign
    LD A,(N39_B+12)
    OR A
    JR NZ,f64_divide_nonzero
    LD HL,N39_B
    CALL u64_iszero
    JP Z,iv32_divzero
f64_divide_nonzero:
    LD A,(N39_A+12)
    CP 2
    JP Z,f64_nan
    LD A,(N39_B+12)
    CP 2
    JP Z,f64_nan
    OR A
    JR Z,f64_divide_b_finite
    LD A,(N39_A+12)
    OR A
    JP NZ,f64_nan
    JP f64_zero
f64_divide_b_finite:
    LD A,(N39_A+12)
    OR A
    JP NZ,f64_infinity
    LD HL,N39_A
    CALL u64_iszero
    JP Z,f64_zero
    LD HL,(N39_A+10)
    LD DE,(N39_B+10)
    OR A
    SBC HL,DE
    LD (N39_R+10),HL
    LD HL,N39_U
    LD DE,N39_A
    CALL u64_copy
    LD HL,N39_U
    LD DE,N39_B
    CALL u64_compare
    JR NC,f64_divide_ready
    LD HL,N39_U
    CALL u64_left
    LD HL,(N39_R+10)
    DEC HL
    LD (N39_R+10),HL
f64_divide_ready:
    LD HL,N39_R
    CALL u64_zero
    LD A,56
    LD (N39_COUNT),A
f64_divide_loop:
    LD HL,N39_R
    CALL u64_left
    LD HL,N39_U
    LD DE,N39_B
    CALL u64_compare
    JR C,f64_divide_next
    LD HL,N39_U
    LD DE,N39_B
    CALL u64_sub
    LD HL,N39_R
    SET 0,(HL)
f64_divide_next:
    LD HL,N39_U
    CALL u64_left
    LD A,(N39_COUNT)
    DEC A
    LD (N39_COUNT),A
    JR NZ,f64_divide_loop
    LD HL,N39_U
    CALL u64_iszero
    JR Z,f64_divide_pack
    LD HL,N39_R
    SET 0,(HL)
f64_divide_pack:
    JP f64_pack

; Entry for raw binary64 arithmetic. A=7/8/9/10. Preserve index registers.
f64_operation:
    LD (N39_OP),A
    PUSH IX
    PUSH IY
    CALL f64_operands
    LD A,(N39_OP)
    CP 9
    JR Z,f64_operation_mul
    CP 10
    JR Z,f64_operation_div
    CP 8
    JR NZ,f64_operation_add
    LD A,(N39_B+9)
    XOR 128
    LD (N39_B+9),A
f64_operation_add:
    CALL f64_add
    JR f64_operation_done
f64_operation_mul:
    CALL f64_multiply
    JR f64_operation_done
f64_operation_div:
    CALL f64_divide
f64_operation_done:
    POP IY
    POP IX
    RET

; Like fixed Perl's SvIV_please_nomg: an NV may participate in exact integer
; arithmetic only when integral and abs(value) < 2^53. Failed conversions
; leave the original packed value unchanged (including signed zero).
n39_try_integer:
    LD A,53
    JR n39_try_integer_limit
n39_try_integer64:
    LD A,64
n39_try_integer_limit:
    LD (N39_SIGN),A
    LD A,(IX+8)
    CP 2
    RET NZ
    PUSH IX
    POP DE
    LD HL,N39_W
    CALL n39_copy_slot
    CALL f64_unpack
    LD A,(IX+12)
    OR A
    JR NZ,n39_try_integer_restore
    PUSH IX
    POP HL
    CALL u64_iszero
    JR Z,n39_try_integer_ready
    LD L,(IX+10)
    LD H,(IX+11)
    BIT 7,H
    JR NZ,n39_try_integer_restore
    LD A,(N39_SIGN)
    LD E,A
    LD D,0
    OR A
    SBC HL,DE
    JR NC,n39_try_integer_restore
    LD A,55
    SUB (IX+10)
    JR C,n39_try_integer_left_count
    JR Z,n39_try_integer_sign
    LD (N39_COUNT),A
n39_try_integer_shift:
    PUSH IX
    POP HL
    CALL u64_right
    JR C,n39_try_integer_restore
    LD A,(N39_COUNT)
    DEC A
    LD (N39_COUNT),A
    JR NZ,n39_try_integer_shift
n39_try_integer_sign:
    LD A,(IX+9)
    OR A
    JR Z,n39_try_integer_ready
    LD A,(IX+7)
    CP 128
    JR C,n39_try_integer_negate
    JR NZ,n39_try_integer_restore
    PUSH IX
    POP HL
    LD B,7
    XOR A
n39_try_integer_min:
    OR (HL)
    INC HL
    DJNZ n39_try_integer_min
    JR NZ,n39_try_integer_restore
n39_try_integer_negate:
    PUSH IX
    POP HL
    CALL u64_negate
n39_try_integer_ready:
    LD (IX+8),0
    LD A,(IX+9)
    OR A
    JR NZ,n39_try_integer_done
    LD A,(IX+7)
    RLCA
    AND 1
    LD (IX+8),A
n39_try_integer_done:
    XOR A
    RET
n39_try_integer_restore:
    PUSH IX
    POP HL
    LD DE,N39_W
    CALL n39_copy_slot
    XOR A
    RET

n39_try_integer_left_count:
    NEG
    LD (N39_COUNT),A
n39_try_integer_left:
    PUSH IX
    POP HL
    CALL u64_left
    LD A,(N39_COUNT)
    DEC A
    LD (N39_COUNT),A
    JR NZ,n39_try_integer_left
    JP n39_try_integer_sign
