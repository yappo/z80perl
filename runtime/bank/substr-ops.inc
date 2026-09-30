; Substr values are immutable PV snapshots. Replacement builds a new whole
; PV before assigning its payload to the original scalar identity.
X32_SUB_OFFSET EQU 0xC178
X32_SUB_COUNT EQU 0xC17C
X32_SUB_FLAGS EQU 0xC180
X32_SUB_TARGET EQU 0xC184
X32_SUB_START EQU 0xC188
X32_SUB_SIZE EQU 0xC18C

run32_substr:
    LD HL,(X32_OP+18)
    LD A,H
    OR L
    JP NZ,run32_join_arguments
    LD HL,(X32_OP+16)
    LD A,H
    OR A
    JP NZ,run32_join_arguments
    LD A,L
    CP 2
    JP C,run32_join_arguments
    CP 5
    JP NC,run32_join_arguments
    CALL run32_fixed_range
    RET C
    XOR A
    LD (X32_SUB_FLAGS),A
    LD HL,0
    LD (X32_SUB_OFFSET+2),HL
    LD (X32_SUB_COUNT),HL
    LD (X32_SUB_COUNT+2),HL
    LD A,1
    CALL run32_string_arg
    RET C
    CALL scalar32_number
    RET C
    BIT 7,H
    JR Z,run32_sub_offset
    CALL scalar32_negate
    LD A,1
    LD (X32_SUB_FLAGS),A
run32_sub_offset:
    LD (X32_SUB_OFFSET),HL
    LD A,(X32_OP+16)
    CP 3
    JR C,run32_sub_source
    LD A,2
    CALL run32_string_arg
    RET C
    CALL scalar32_number
    RET C
    LD A,(X32_SUB_FLAGS)
    OR 4
    LD (X32_SUB_FLAGS),A
    BIT 7,H
    JR Z,run32_sub_length
    CALL scalar32_negate
    LD A,(X32_SUB_FLAGS)
    OR 2
    LD (X32_SUB_FLAGS),A
run32_sub_length:
    LD (X32_SUB_COUNT),HL
run32_sub_source:
    LD A,(X32_OP+2)
    AND 1
    JP NZ,run32_sub_lvalue
    XOR A
    CALL run32_string_arg
    RET C
    LD (X32_SUB_TARGET),HL
    LD (X32_SUB_TARGET+2),DE
    CALL scalar32_string
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    CALL sv32_view
    RET C
    LD DE,16
    ADD HL,DE
    LD DE,SB32_LENGTH
    LD BC,4
    LDIR
    LD HL,X32_SUB_OFFSET
    LD DE,SB32_OFFSET
    LD BC,9
    LDIR
    CALL substr32_range
    JR C,run32_sub_outside
    LD HL,SB32_START
    LD DE,X32_SUB_START
    LD BC,4
    LDIR
    LD HL,SB32_SIZE
    LD DE,X32_SUB_SIZE
    LD BC,4
    LDIR
    CALL run32_sub_range
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL pv32_slice
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD A,(X32_OP+16)
    CP 4
    JR NZ,run32_sub_return
    LD A,3
    CALL run32_string_arg
    RET C
    CALL scalar32_string
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    LD (P32_OTHER),HL
    LD (P32_OTHER+2),DE
    CALL run32_sub_range
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL pv32_splice
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD HL,(X32_SUB_TARGET)
    LD DE,(X32_SUB_TARGET+2)
    LD A,1
    CALL alias32_resolve
    RET C
    LD BC,(X32_EXTRA)
    LD (V32_SOURCE_ID),BC
    LD BC,(X32_EXTRA+2)
    LD (V32_SOURCE_ID+2),BC
    CALL sv32_assign
    RET C
run32_sub_return:
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    JP run32_string_return
run32_sub_range:
    LD HL,X32_SUB_START
    LD DE,P32_OFFSET
    LD BC,8
    LDIR
    RET
run32_sub_outside:
    LD A,(X32_OP+16)
    CP 4
    JP Z,substr32_outside
    LD HL,0
    LD DE,0
    JP run32_string_return

run32_sub_lvalue:
    LD A,(X32_OP+16)
    CP 4
    JP Z,run32_join_arguments
    LD HL,X32_SUB_OFFSET
    LD DE,SB32_OFFSET
    LD BC,9
    LDIR
    XOR A
    CALL run32_string_arg
    RET C
    CALL substr32_new
    RET C
    JP run32_string_return
