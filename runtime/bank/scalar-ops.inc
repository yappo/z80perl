run32_const:
    LD HL,(X32_OP+16)
    LD DE,(X32_OP+18)
    JP run32_push_borrowed
run32_discard:
    JP run32_call_discard
run32_dup:
    CALL run32_floor
    PUSH DE
    PUSH HL
    LD HL,0
    LD (ST32_DISTANCE),HL
    LD (ST32_DISTANCE+2),HL
    POP HL
    POP DE
    CALL stack32_peek
    RET C
    JP run32_push_borrowed
run32_unary:
    CALL run32_pop_left
    RET C
    CALL scalar32_number
    RET C
    LD A,(X32_OP)
    CP 12
    CALL Z,scalar32_negate
    JP run32_number
run32_arithmetic:
    CALL run32_pop_right
    RET C
    CALL scalar32_number
    RET C
    LD (X32_NUMBER),HL
    CALL run32_pop_left
    RET C
    CALL scalar32_number
    RET C
    LD DE,(X32_NUMBER)
    LD A,(X32_OP)
    CP 7
    JR NZ,run32_not_add
    ADD HL,DE
    JP run32_number
run32_not_add:
    CP 8
    JR NZ,run32_not_subtract
    OR A
    SBC HL,DE
    JP run32_number
run32_not_subtract:
    CP 9
    JR NZ,run32_divide
    LD B,H
    LD C,L
    LD HL,0
    LD A,16
run32_multiply_loop:
    BIT 0,E
    JR Z,run32_multiply_shift
    ADD HL,BC
run32_multiply_shift:
    SLA C
    RL B
    SRL D
    RR E
    DEC A
    JR NZ,run32_multiply_loop
    JP run32_number
run32_divide:
    LD A,D
    OR E
    JR Z,run32_divzero
    LD A,H
    XOR D
    AND 128
    LD (X32_SIGN),A
    BIT 7,H
    CALL NZ,scalar32_negate
    EX DE,HL
    BIT 7,H
    CALL NZ,scalar32_negate
    EX DE,HL
    LD B,H
    LD C,L
    LD HL,0
    LD A,16
run32_divide_loop:
    SLA C
    RL B
    ADC HL,HL
    OR A
    SBC HL,DE
    JR NC,run32_divide_bit
    ADD HL,DE
    JR run32_divide_continue
run32_divide_bit:
    INC C
run32_divide_continue:
    DEC A
    JR NZ,run32_divide_loop
    LD H,B
    LD L,C
    LD A,(X32_SIGN)
    OR A
    CALL NZ,scalar32_negate
    JP run32_number
run32_divzero:
    LD A,MM_E_DIVZERO
    SCF
    RET

run32_compare:
    CALL run32_pop_right
    RET C
    CALL scalar32_number
    RET C
    LD (X32_NUMBER),HL
    CALL run32_pop_left
    RET C
    CALL scalar32_number
    RET C
    LD DE,(X32_NUMBER)
    LD A,H
    XOR D
    JP M,run32_compare_sign
    OR A
    SBC HL,DE
    LD C,0
    JR Z,run32_order_ready
    JR C,run32_order_less
run32_order_greater:
    LD C,2
    JR run32_order_ready
run32_compare_sign:
    BIT 7,H
    JR Z,run32_order_greater
run32_order_less:
    LD C,1
run32_order_ready:
    LD A,(X32_OP)
    CP 41
    JR C,run32_order_numeric
    CP 47
    JR Z,run32_threeway
    SUB 24
run32_order_numeric:
    CP 40
    JR Z,run32_threeway
    CP 17
    JR Z,run32_equal
    CP 18
    JR Z,run32_unequal
    CP 19
    JR Z,run32_less
    CP 20
    JR Z,run32_less_equal
    CP 21
    JR Z,run32_greater
    LD A,C
    CP 1
    JR run32_if_not_equal
run32_equal:
    LD A,C
    OR A
    JR run32_if_equal
run32_unequal:
    LD A,C
    OR A
    JR run32_if_not_equal
run32_less:
    LD A,C
    CP 1
    JR run32_if_equal
run32_less_equal:
    LD A,C
    CP 2
    JR run32_if_not_equal
run32_greater:
    LD A,C
    CP 2
run32_if_equal:
    JR Z,run32_true
run32_false:
    XOR A
    JP run32_boolean
run32_if_not_equal:
    JR Z,run32_false
run32_true:
    LD A,1
    JP run32_boolean
run32_threeway:
    LD HL,0
    LD A,C
    OR A
    JP Z,run32_number
    INC HL
    CP 2
    JP Z,run32_number
    LD HL,65535
    JP run32_number
run32_not:
    CALL run32_pop_left
    RET C
    CALL scalar32_truth
    RET C
    XOR 1
    JP run32_boolean
run32_defined:
    CALL run32_pop_left
    RET C
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    JP run32_boolean
run32_select:
    CALL run32_pop_left
    RET C
    CALL scalar32_truth
    RET C
    OR A
    RET NZ
    JR run32_jump_operand
run32_logic:
    CALL run32_pop_left
    RET C
    LD A,(X32_OP)
    CP 37
    JR Z,run32_logic_defined
    CALL scalar32_truth
    JR run32_logic_test
run32_logic_defined:
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    OR A
    JR Z,run32_logic_test
    LD A,1
run32_logic_test:
    RET C
    LD B,A
    LD A,(X32_OP)
    CP 35
    LD A,B
    JR NZ,run32_logic_or
    XOR 1
run32_logic_or:
    OR A
    RET Z
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL run32_push_borrowed
    RET C
run32_jump_operand:
    LD HL,X32_OP+16
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    XOR A
    RET

; Fixed and marked argument lists share the checked [start,end) output path.
run32_print:
    LD A,(X32_OP+2)
    AND 16
    JP NZ,run32_print_marked
    LD HL,(X32_OP+16)
    LD DE,(X32_OP+18)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,run32_print_range
    LD A,MM_E_ARGUMENTS
    SCF
    RET
run32_print_range:
    CALL run32_fixed_range
    RET C
    JR run32_print_start
; Obtain [START,END) from a full u32 fixed operand count. Zero is permitted
; here (interpolation); callers such as print impose their own arity rule.
run32_fixed_range:
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_length
    RET C
    LD (X32_END),HL
    LD (X32_END+2),DE
    LD BC,(X32_OP+16)
    OR A
    SBC HL,BC
    LD (X32_START),HL
    LD (X32_INDEX),HL
    EX DE,HL
    LD BC,(X32_OP+18)
    SBC HL,BC
    JP C,stack32_underflow
    LD (X32_START+2),HL
    LD (X32_INDEX+2),HL
    EX DE,HL
    LD HL,(X32_START)
    LD BC,(X32_FLOOR)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(X32_FLOOR+2)
    SBC HL,BC
    JP C,stack32_underflow
    XOR A
    RET
run32_print_start:
    LD A,0xF0
    LD (S32_PORT),A
run32_print_next:
    LD HL,(X32_INDEX)
    LD DE,(X32_END)
    OR A
    SBC HL,DE
    JR NZ,run32_print_value
    LD HL,(X32_INDEX+2)
    LD DE,(X32_END+2)
    OR A
    SBC HL,DE
    JR Z,run32_print_done
run32_print_value:
    LD HL,X32_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    CALL scalar32_print
    RET C
    LD HL,(X32_INDEX)
    INC HL
    LD (X32_INDEX),HL
    LD A,H
    OR L
    JR NZ,run32_print_next
    LD HL,(X32_INDEX+2)
    INC HL
    LD (X32_INDEX+2),HL
    JR run32_print_next
run32_print_marked:
    CALL run32_mark_pop
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_START
    LD BC,4
    LDIR
    LD HL,X32_LIST_BEGIN
    LD DE,X32_INDEX
    LD BC,4
    LDIR
    LD HL,X32_LIST_END
    LD DE,X32_END
    LD BC,4
    LDIR
    JP run32_print_start
run32_print_done:
    LD HL,X32_START
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
    LD HL,1
    JP run32_number

; String operations retain both converted ranges across page remapping.
; RESULT/EXTRA own conversions and LEFT/RIGHT own the original arguments.
run32_strings:
    CALL run32_pop_right
    RET C
    CALL scalar32_string
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    CALL run32_pop_left
    RET C
    CALL scalar32_string
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    XOR A
    RET
run32_strings_release:
    LD HL,X32_RESULT
    CALL run32_clear_owner
    RET C
    LD HL,X32_EXTRA
    JP run32_clear_owner
run32_concat:
    CALL run32_strings
    RET C
    LD HL,X32_EXTRA
    LD DE,P32_OTHER
    LD BC,4
    LDIR
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    CALL pv32_concat
    RET C
    PUSH DE
    PUSH HL
    CALL run32_strings_release
    POP HL
    POP DE
    RET C
    JP run32_push_owned
run32_length:
    CALL run32_pop_left
    RET C
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    OR A
    JR NZ,run32_length_defined
    LD HL,0
    LD DE,0
    JP run32_push_borrowed
run32_length_defined:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL scalar32_string
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    CALL sv32_view
    LD DE,16
    ADD HL,DE
    LD C,(HL)
    INC HL
    LD B,(HL)
    PUSH BC
    LD HL,X32_RESULT
    CALL run32_clear_owner
    POP HL
    RET C
    ; Perl IVs in this machine are signed 16-bit, even when the underlying
    ; PV length is u32. Only this language result wraps, never its storage.
    JP run32_number
run32_string_compare:
    CALL run32_strings
    RET C
    CALL run32_string_order
    RET C
    LD C,A
    JP run32_order_ready
; RESULT/EXTRA own converted PVs. Release them and return 0/1/2 in A.
run32_string_order:
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    CALL sv32_view
    LD DE,8
    ADD HL,DE
    LD DE,X32_STRING_LEFT
    LD BC,12
    LDIR
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    CALL sv32_view
    LD DE,8
    ADD HL,DE
    LD DE,X32_STRING_RIGHT
    LD BC,12
    LDIR
    LD HL,X32_STRING_LEFT
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD DE,BF_SRC_POS
    LD BC,4
    LDIR
    LD HL,X32_STRING_RIGHT
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD DE,BF_DST_POS
    LD BC,4
    LDIR
    CALL run32_string_length_order
    LD HL,X32_STRING_LEFT+8
    CP 2
    JR NZ,run32_string_count
    LD HL,X32_STRING_RIGHT+8
run32_string_count:
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL buf_compare
    RET C
    OR A
    JR Z,run32_string_equal_prefix
    CP 255
    LD A,1
    JR Z,run32_string_ordered
    INC A
    JR run32_string_ordered
run32_string_equal_prefix:
    CALL run32_string_length_order
run32_string_ordered:
    LD (X32_ORDER),A
    CALL run32_strings_release
    RET C
    LD A,(X32_ORDER)
    OR A
    RET
run32_string_length_order:
    LD HL,(X32_STRING_LEFT+10)
    LD DE,(X32_STRING_RIGHT+10)
    OR A
    SBC HL,DE
    JR NZ,run32_string_length_diff
    LD HL,(X32_STRING_LEFT+8)
    LD DE,(X32_STRING_RIGHT+8)
    OR A
    SBC HL,DE
    LD A,0
    RET Z
run32_string_length_diff:
    LD A,1
    RET C
    INC A
    RET

; ref(nonref) returns Perl's readonly false scalar. A reference returns a
; mutable type-name PV, omitting the identity suffix used by stringification.
run32_ref:
    CALL run32_pop_left
    RET C
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_RV
    JR Z,run32_ref_name
    XOR A
    JP run32_boolean
run32_ref_name:
    CALL scalar32_reference_name
    RET C
    LD DE,S32_BYTES
    LD BC,0
run32_ref_copy:
    LD A,(HL)
    CP 40
    JR Z,run32_ref_ready
    LD (DE),A
    INC HL
    INC DE
    INC BC
    JR run32_ref_copy
run32_ref_ready:
    LD (S32_LOCAL_LENGTH),BC
    CALL scalar32_local_pv
    RET C
    JP run32_push_owned
