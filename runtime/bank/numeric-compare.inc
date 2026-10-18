; A/B packed numbers -> C: equal=0, less=1, greater=2, unordered=3.
n39_compare:
    PUSH IX
    PUSH IY
    CALL n39_compact_pair
    JR NZ,n39_compare_general
    LD HL,(N39_A)
    LD DE,(N39_B)
    LD A,H
    XOR D
    JP M,n39_compare_compact_sign
    OR A
    SBC HL,DE
    JP Z,n39_compare_equal
    LD C,1
    JP C,n39_compare_done
    LD C,2
    JP n39_compare_done
n39_compare_compact_sign:
    LD C,1
    BIT 7,H
    JP NZ,n39_compare_done
    LD C,2
    JP n39_compare_done
n39_compare_general:
    LD IX,N39_A
    CALL n39_try_integer
    LD IX,N39_B
    CALL n39_try_integer
    LD A,(N39_A+8)
    CP 2
    JR Z,n39_compare_float
    LD A,(N39_B+8)
    CP 2
    JR Z,n39_compare_float
    LD IX,N39_A
    CALL n39_magnitude
    LD IX,N39_B
    CALL n39_magnitude
    JR n39_compare_sign
n39_compare_float:
    CALL f64_operands
    LD A,2
    LD (N39_A+8),A
    LD (N39_B+8),A
    LD A,(N39_A+12)
    CP 2
    JR Z,n39_compare_unordered
    LD A,(N39_B+12)
    CP 2
    JR Z,n39_compare_unordered
    ; Clear the sign of zero before sign comparison.
    LD IX,N39_A
    CALL n39_compare_zero
    LD IX,N39_B
    CALL n39_compare_zero
n39_compare_sign:
    LD A,(N39_A+9)
    LD B,A
    LD A,(N39_B+9)
    XOR B
    JR NZ,n39_compare_different_sign
    LD A,(N39_A+8)
    CP 2
    JR NZ,n39_compare_mantissa
    LD A,(N39_B+12)
    LD B,A
    LD A,(N39_A+12)
    CP B
    JR NZ,n39_compare_flags
    OR A
    JR NZ,n39_compare_equal
    LD HL,N39_A
    CALL u64_iszero
    JR Z,n39_compare_zero_left
    LD HL,N39_B
    CALL u64_iszero
    JR Z,n39_compare_positive_greater
    LD HL,(N39_A+10)
    LD DE,(N39_B+10)
    LD A,H
    XOR D
    JP M,n39_compare_exponent_sign
    OR A
    SBC HL,DE
    JR NZ,n39_compare_flags
n39_compare_mantissa:
    LD HL,N39_A
    LD DE,N39_B
    CALL u64_compare
    JR Z,n39_compare_equal
n39_compare_flags:
    LD C,1
    JR C,n39_compare_magnitude_order
n39_compare_positive_greater:
    LD C,2
n39_compare_magnitude_order:
    LD A,(N39_A+9)
    OR A
    JR Z,n39_compare_done
    LD A,C
    XOR 3
    LD C,A
    JR n39_compare_done
n39_compare_exponent_sign:
    BIT 7,H
    LD C,1
    JR NZ,n39_compare_magnitude_order
    JR n39_compare_positive_greater
n39_compare_zero_left:
    LD HL,N39_B
    CALL u64_iszero
    JR Z,n39_compare_equal
    LD C,1
    JR n39_compare_magnitude_order
n39_compare_different_sign:
    LD A,B
    OR A
    LD C,1
    JR NZ,n39_compare_done
    LD C,2
    JR n39_compare_done
n39_compare_equal:
    LD C,0
    JR n39_compare_done
n39_compare_unordered:
    LD C,3
n39_compare_done:
    POP IY
    POP IX
    XOR A
    RET
n39_compare_zero:
    PUSH IX
    POP HL
    CALL u64_iszero
    RET NZ
    LD A,(IX+12)
    OR A
    RET NZ
    LD (IX+9),0
    RET
run39_compare:
    CALL run32_pop_right
    RET C
    CALL run32_pop_left
    RET C
    CALL n39_compare_inputs
    RET C
    OR A
    JP NZ,run32_order_ready
    CALL n39_compare
    LD A,C
    CP 3
    JP NZ,run32_order_ready
    LD A,(X32_OP)
    CP 18
    JP Z,run32_true
    CP 40
    JP NZ,run32_false
    LD HL,0
    LD DE,0
    JP run32_push_borrowed
