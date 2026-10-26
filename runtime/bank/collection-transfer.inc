; Transfer private collection contents without copying the scalar identities.
; exchange(DE:HL target, CT32_DONOR) swaps AV/HV storage; donor must be a
; distinct mutable collection with refcount 1 and the same tag as target.
; insert_owned is AV-only: transfer all donor element owners to target at
; the end (CT32_FRONT=0) or beginning (1); donor remains live but empty.
; Allocation precedes any element move. No callback or device transaction
; provides atomicity; the following byte transfers execute as Z80 software.
CT32_TARGET EQU 0xE5E0
CT32_DONOR EQU 0xE5E4
CT32_TARGET_VECTOR EQU 0xE5E8
CT32_DONOR_VECTOR EQU 0xE5EC
CT32_TARGET_COUNT EQU 0xE5F0
CT32_DONOR_COUNT EQU 0xE5F4
CT32_TOTAL EQU 0xE5F8
CT32_FRONT EQU 0xE5FC
CT32_TAG EQU 0xE5FD
CT32_TARGET_BUFFER EQU 0xE600
CT32_DONOR_BUFFER EQU 0xE604

collection32_check:
    LD (CT32_TARGET),HL
    LD (CT32_TARGET+2),DE
    LD BC,(CT32_DONOR)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    JR NZ,collection32_distinct
    EX DE,HL
    LD BC,(CT32_DONOR+2)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    JP Z,mm_range
collection32_distinct:
    LD HL,(CT32_TARGET)
    LD DE,(CT32_TARGET+2)
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_AV
    JR Z,collection32_type
    CP V32_HV
    JP NZ,av32_type_error
collection32_type:
    CALL inheritance34_mutating
    LD (CT32_TAG),A
    INC HL
    BIT 7,(HL)
    JP NZ,sv32_assign_readonly
    LD DE,7
    ADD HL,DE
    LD DE,CT32_TARGET_VECTOR
    LD BC,4
    LDIR
    LD HL,(CT32_DONOR)
    LD DE,(CT32_DONOR+2)
    CALL sv32_view
    RET C
    LD A,(CT32_TAG)
    CP (HL)
    JP NZ,av32_type_error
    INC HL
    BIT 7,(HL)
    JP NZ,sv32_assign_readonly
    LD DE,3
    ADD HL,DE
    LD A,(HL)
    CP 1
    JP NZ,mm_range
    INC HL
    LD A,(HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    JP NZ,mm_range
    INC HL
    LD DE,CT32_DONOR_VECTOR
    LD BC,4
    LDIR
    XOR A
    RET
collection32_exchange:
    CALL hints40_exchange_target
    RET C
    CALL collection32_check
    RET C
    CALL args42_reset_history
    RET C
    LD HL,(CT32_TARGET)
    LD DE,(CT32_TARGET+2)
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    EX DE,HL
    LD HL,CT32_DONOR_VECTOR
    LD BC,4
    LDIR
    LD HL,(CT32_DONOR)
    LD DE,(CT32_DONOR+2)
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    EX DE,HL
    LD HL,CT32_TARGET_VECTOR
    LD BC,4
    LDIR
    CALL hints40_hash_replaced
    RET C
    JP stash42_collection_replaced
av32_insert_owned:
    CALL collection32_check
    RET C
    LD A,(CT32_TAG)
    CP V32_AV
    JP NZ,av32_type_error
    LD HL,(CT32_DONOR_VECTOR)
    LD DE,(CT32_DONOR_VECTOR+2)
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD (CT32_DONOR_COUNT),HL
    LD (CT32_DONOR_COUNT+2),DE
    LD HL,VC_CACHE+8
    LD DE,CT32_DONOR_BUFFER
    LD BC,4
    LDIR
    LD HL,(CT32_TARGET_VECTOR)
    LD DE,(CT32_TARGET_VECTOR+2)
    CALL vec_length
    RET C
    LD (CT32_TARGET_COUNT),HL
    LD (CT32_TARGET_COUNT+2),DE
    LD BC,(CT32_DONOR_COUNT)
    ADD HL,BC
    LD (CT32_TOTAL),HL
    EX DE,HL
    LD BC,(CT32_DONOR_COUNT+2)
    ADC HL,BC
    JP C,buf_overflow
    LD (CT32_TOTAL+2),HL
    LD HL,CT32_TOTAL
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(CT32_TARGET_VECTOR)
    LD DE,(CT32_TARGET_VECTOR+2)
    CALL vec_resize
    RET C
    LD HL,VC_CACHE+8
    LD DE,CT32_TARGET_BUFFER
    LD BC,4
    LDIR
    CALL args42_unshift_history
    RET C
    LD HL,(CT32_TARGET_COUNT)
    LD DE,(CT32_TARGET_COUNT+2)
    CALL collection32_bytes
    LD (CT32_TARGET_COUNT),HL
    LD (CT32_TARGET_COUNT+2),DE
    LD HL,(CT32_DONOR_COUNT)
    LD DE,(CT32_DONOR_COUNT+2)
    CALL collection32_bytes
    LD (CT32_DONOR_COUNT),HL
    LD (CT32_DONOR_COUNT+2),DE
    LD A,(CT32_FRONT)
    OR A
    JR Z,collection32_append
    LD HL,CT32_TARGET_BUFFER
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,CT32_TARGET_BUFFER
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_SRC_POS),HL
    LD (BF_SRC_POS+2),HL
    LD HL,CT32_DONOR_COUNT
    LD DE,BF_DST_POS
    LD BC,4
    LDIR
    LD HL,CT32_TARGET_COUNT
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL buf_copy
    RET C
    LD HL,0
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    JR collection32_insert
collection32_append:
    LD HL,CT32_TARGET_COUNT
    LD DE,BF_DST_POS
    LD BC,4
    LDIR
collection32_insert:
    LD HL,CT32_TARGET_BUFFER
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,CT32_DONOR_BUFFER
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_SRC_POS),HL
    LD (BF_SRC_POS+2),HL
    LD HL,CT32_DONOR_COUNT
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL buf_copy
    RET C
    LD HL,0
    LD (VC_COUNT),HL
    LD (VC_COUNT+2),HL
    LD HL,(CT32_DONOR_VECTOR)
    LD DE,(CT32_DONOR_VECTOR+2)
    JP vec_resize
collection32_bytes:
    ; vec_resize has already checked total * 4, bounding both summands.
    ADD HL,HL
    RL E
    RL D
    ADD HL,HL
    RL E
    RL D
    RET
