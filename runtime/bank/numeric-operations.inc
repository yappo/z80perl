; Numeric arithmetic shares one entry between runops and constant folding.
; Integer work uses unsigned magnitudes, promoting overflow to binary64.
n39_operation:
    LD (N39_OP),A
    PUSH IX
    PUSH IY
    CP 7
    JR Z,n39_compact_operation
    CP 8
    JR NZ,n39_operation_general
n39_compact_operation:
    CALL n39_compact_pair
    JR NZ,n39_operation_general
    LD HL,(N39_A)
    LD DE,(N39_B)
    LD A,(N39_OP)
    CP 8
    JR Z,n39_compact_subtract
    OR A
    ADC HL,DE
    JR n39_compact_result
n39_compact_subtract:
    OR A
    SBC HL,DE
n39_compact_result:
    JP PE,n39_operation_general
    CALL n39_from_i16
    JP n39_return
n39_operation_general:
    LD HL,N39_ORIGINAL_A
    LD DE,N39_A
    CALL n39_copy_slot
    LD HL,N39_ORIGINAL_B
    LD DE,N39_B
    CALL n39_copy_slot
    LD IX,N39_A
    CALL n39_try_integer
    LD IX,N39_B
    CALL n39_try_integer
    LD A,(N39_A+8)
    CP 2
    JP Z,n39_float
    LD A,(N39_B+8)
    CP 2
    JP Z,n39_float
    LD IX,N39_A
    CALL n39_magnitude
    LD IX,N39_B
    CALL n39_magnitude
    LD A,(N39_OP)
    CP 9
    JR Z,n39_multiply
    CP 10
    JP Z,n39_divide
    CP 8
    JR NZ,n39_add
    LD A,(N39_B+9)
    XOR 128
    LD (N39_B+9),A
n39_add:
    LD HL,N39_R
    LD DE,N39_A
    CALL u64_copy
    LD A,(N39_A+9)
    LD (N39_SIGN),A
    LD B,A
    LD A,(N39_B+9)
    XOR B
    JR NZ,n39_subtract
    LD HL,N39_R
    LD DE,N39_B
    CALL u64_add
    JP C,n39_float
    JP n39_classify
n39_subtract:
    LD HL,N39_A
    LD DE,N39_B
    CALL u64_compare
    JR C,n39_subtract_b
    LD HL,N39_R
    LD DE,N39_B
    CALL u64_sub
    JP n39_classify
n39_subtract_b:
    LD HL,N39_R
    LD DE,N39_B
    CALL u64_copy
    LD A,(N39_B+9)
    LD (N39_SIGN),A
    LD HL,N39_R
    LD DE,N39_A
    CALL u64_sub
    JP n39_classify
n39_product_sign:
    LD A,(N39_A+9)
    LD B,A
    LD A,(N39_B+9)
    XOR B
    LD (N39_SIGN),A
    RET
n39_multiply:
    CALL n39_product_sign
    CALL u64_multiply
    LD HL,N39_P+8
    CALL u64_iszero
    JP NZ,n39_float
    LD HL,N39_R
    LD DE,N39_P
    CALL u64_copy
    JR n39_classify
n39_divide:
    LD HL,N39_B
    CALL u64_iszero
    JR NZ,n39_divide_nonzero
    CALL iv32_divzero
    JR n39_return
n39_divide_nonzero:
    ; pp_divide only preserves an exact integer quotient when the dividend
    ; exceeds the precision of NV (2^53). Ordinary division produces NV.
    LD HL,N39_A
    LD DE,n39_double_integer_limit
    CALL u64_compare
    JP C,n39_float
    JP Z,n39_float
    CALL n39_product_sign
    CALL u64_divide
    LD HL,N39_U
    CALL u64_iszero
    JR NZ,n39_float
n39_classify:
    LD HL,N39_R
    CALL u64_iszero
    JR Z,n39_signed
    LD A,(N39_SIGN)
    OR A
    JR NZ,n39_negative
    LD A,(N39_R+7)
    AND 128
    JR Z,n39_signed
    LD A,1
    JR n39_kind
n39_negative:
    LD A,(N39_R+7)
    CP 128
    JR C,n39_negate
    JR NZ,n39_float
    LD HL,N39_R
    LD B,7
    XOR A
n39_negative_limit:
    OR (HL)
    INC HL
    DJNZ n39_negative_limit
    JR NZ,n39_float
n39_negate:
    LD HL,N39_R
    CALL u64_negate
n39_signed:
    XOR A
n39_kind:
    LD (N39_R+8),A
    XOR A
n39_return:
    POP IY
    POP IX
    RET
n39_float:
    LD HL,N39_A
    LD DE,N39_ORIGINAL_A
    CALL n39_copy_slot
    LD HL,N39_B
    LD DE,N39_ORIGINAL_B
    CALL n39_copy_slot
    LD A,(N39_OP)
    CALL f64_operation
    JR n39_return
n39_magnitude:
    LD (IX+9),0
    LD A,(IX+8)
    OR A
    RET NZ
    BIT 7,(IX+7)
    RET Z
    LD (IX+9),128
    PUSH IX
    POP HL
    JP u64_negate
n39_double_integer_limit:
    DB 0,0,0,0,0,0,32,0

; Z iff both packed inputs fit signed16 exactly. No input mutation.
n39_compact_pair:
    LD IX,N39_A
    CALL n39_compact_slot
    RET NZ
    LD IX,N39_B
n39_compact_slot:
    LD A,(IX+8)
    OR A
    RET NZ
    LD A,(IX+1)
    ADD A,A
    SBC A,A
    PUSH IX
    POP HL
    INC HL
    INC HL
    LD B,6
n39_compact_byte:
    CP (HL)
    RET NZ
    INC HL
    DJNZ n39_compact_byte
    RET
