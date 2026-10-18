byte39_numeric:
    CALL n39_binary_captured
    RET C
    LD HL,N39_R
    LD DE,N39_A
    CALL n39_copy_slot
    CALL n39_truncate
    RET C
    LD HL,N39_ORIGINAL_A
    LD DE,N39_R
    CALL n39_copy_slot
    LD HL,N39_R
    LD DE,N39_B
    CALL n39_copy_slot
    CALL n39_truncate
    RET C
    LD HL,N39_B
    LD DE,N39_R
    CALL n39_copy_slot
    LD HL,N39_R
    LD DE,N39_ORIGINAL_A
    CALL n39_copy_slot
    LD A,(X32_OP)
    CP 119
    JP NC,byte39_shift
    LD (N39_OP),A
    LD HL,N39_R
    LD DE,N39_B
    LD B,8
byte39_bit_loop:
    LD A,(N39_OP)
    CP 115
    JR Z,byte39_and
    CP 116
    JR Z,byte39_or
    LD A,(DE)
    XOR (HL)
    JR byte39_bit_store
byte39_and:
    LD A,(DE)
    AND (HL)
    JR byte39_bit_store
byte39_or:
    LD A,(DE)
    OR (HL)
byte39_bit_store:
    LD (HL),A
    INC HL
    INC DE
    DJNZ byte39_bit_loop
byte39_result:
    LD A,(N39_R+7)
    RLCA
    AND 1
    LD (N39_R+8),A
    JP run39_number
byte39_not:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL n39_integer
    RET C
    LD HL,N39_R
    LD B,8
byte39_not_byte:
    LD A,(HL)
    CPL
    LD (HL),A
    INC HL
    DJNZ byte39_not_byte
    JR byte39_result
byte39_shift:
    SUB 119
    LD (N39_OP),A
    PUSH IX
    LD IX,N39_B
    CALL n39_magnitude
    POP IX
    LD A,(N39_B+9)
    OR A
    JR Z,byte39_shift_count
    LD A,(N39_OP)
    XOR 1
    LD (N39_OP),A
byte39_shift_count:
    LD HL,N39_B+1
    LD B,7
    XOR A
byte39_shift_large:
    OR (HL)
    INC HL
    DJNZ byte39_shift_large
    JR NZ,byte39_shift_zero
    LD A,(N39_B)
    CP 64
    JR NC,byte39_shift_zero
    LD (N39_COUNT),A
    OR A
    JR Z,byte39_result
byte39_shift_loop:
    LD HL,N39_R
    LD A,(N39_OP)
    OR A
    JR NZ,byte39_shift_right
    CALL u64_left
    JR byte39_shift_next
byte39_shift_right:
    CALL u64_right
byte39_shift_next:
    LD A,(N39_COUNT)
    DEC A
    LD (N39_COUNT),A
    JR NZ,byte39_shift_loop
    JR byte39_result
byte39_shift_zero:
    LD HL,N39_R
    CALL u64_zero
    JR byte39_result

; Consume unsigned R, returning its remainder in A. The format reader and
; padding routines do not reenter arithmetic while the digits are built.
sprintf39_divide:
    LD A,(SP32_BASE)
    CP 10
    LD HL,N39_R
    JP Z,u64_div10
    LD B,A
    DEC A
    LD C,A
    LD A,(N39_R)
    AND C
    LD (N39_SIGN),A
    LD A,B
    LD B,1
    CP 2
    JR Z,sprintf39_shift
    LD B,3
    CP 8
    JR Z,sprintf39_shift
    INC B
sprintf39_shift:
    PUSH BC
    LD HL,N39_R
    CALL u64_right
    POP BC
    DJNZ sprintf39_shift
    LD A,(N39_SIGN)
    RET
