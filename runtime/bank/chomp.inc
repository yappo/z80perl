; pp.c do_chomp: mutate scalar identities, use $/, return removed characters.
; The operand stack owns containers and scalars throughout the operation.
CH59_BEGIN EQU 0xC100
CH59_END EQU 0xC104
CH59_INDEX EQU 0xC108
CH59_CONTAINER EQU 0xC10C
CH59_INNER EQU 0xC110
CH59_LIMIT EQU 0xC114
CH59_VECTOR EQU 0xC118
CH59_MODE EQU 0xC11C
CH59_UTF8 EQU 0xC11D
CH59_HAY EQU 0xC120
CH59_SEP EQU 0xC12C
CH59_KEEP EQU 0xC138
CH59_REMOVED EQU 0xC13C
CH59_TOTAL EQU 0xC144

semantic32_59_chomp:
    LD HL,1
    JR chomp59_semantic_arg
semantic32_59_chomp_call:
    LD HL,2
chomp59_semantic_arg:
    CALL semantic32_rhs
    RET C
    JR chomp59_semantic
semantic32_59_chomp_default:
    CALL semantic32_default
    RET C
chomp59_semantic:
    LD A,5
    CALL context32_sem
    RET C
    LD HL,0
    CALL compile32_rhs
    RET C
    LD A,(CC32_FRAME+4)
    CALL semantic32_setup
    CALL semantic32_append
    RET C
    JP semantic32_prepend_mark

chomp59_run:
    LD A,(X32_OP)
    CP 169
    JR NZ,chomp59_begin
    CALL chop59_initialize
    RET C
chomp59_begin:
    CALL run32_mark_pop
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,CH59_BEGIN
    LD BC,8
    LDIR
    LD HL,CH59_BEGIN
    LD DE,CH59_INDEX
    LD BC,4
    LDIR
    LD HL,CH59_TOTAL
    CALL u64_zero
chomp59_next:
    LD HL,(CH59_INDEX)
    LD DE,(CH59_END)
    OR A
    SBC HL,DE
    LD HL,(CH59_INDEX+2)
    LD DE,(CH59_END+2)
    SBC HL,DE
    JP NC,chomp59_done
    LD HL,CH59_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    LD (CH59_CONTAINER),HL
    LD (CH59_CONTAINER+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_AV
    JR Z,chomp59_array
    CP V32_HV
    JR Z,chomp59_hash
    LD HL,(CH59_CONTAINER)
    LD DE,(CH59_CONTAINER+2)
    CALL chomp59_scalar
    RET C
    JR chomp59_advance
chomp59_array:
    LD A,1
    LD (CH59_MODE),A
    LD HL,(CH59_CONTAINER)
    LD DE,(CH59_CONTAINER+2)
    CALL av32_length
    JR chomp59_container_ready
chomp59_hash:
    LD A,2
    LD (CH59_MODE),A
    LD HL,(CH59_CONTAINER)
    LD DE,(CH59_CONTAINER+2)
    CALL tie59_object
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,run32_unported
    LD HL,(CH59_CONTAINER)
    LD DE,(CH59_CONTAINER+2)
    CALL hv32_load
    RET C
    LD HL,(H32_VECTOR)
    LD DE,(H32_VECTOR+2)
    LD (CH59_VECTOR),HL
    LD (CH59_VECTOR+2),DE
    CALL vec_length
chomp59_container_ready:
    RET C
    LD (CH59_LIMIT),HL
    LD (CH59_LIMIT+2),DE
    LD HL,0
    LD (CH59_INNER),HL
    LD (CH59_INNER+2),HL
chomp59_inner:
    LD HL,(CH59_INNER)
    LD DE,(CH59_LIMIT)
    OR A
    SBC HL,DE
    LD HL,(CH59_INNER+2)
    LD DE,(CH59_LIMIT+2)
    SBC HL,DE
    JR NC,chomp59_advance
    LD A,(CH59_MODE)
    CP 2
    JR Z,chomp59_hash_item
    LD HL,CH59_INNER
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(CH59_CONTAINER)
    LD DE,(CH59_CONTAINER+2)
    CALL av32_get
    JR chomp59_item_ready
chomp59_hash_item:
    LD HL,CH59_INNER
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(CH59_VECTOR)
    LD DE,(CH59_VECTOR+2)
    CALL vec_read
    RET C
    LD HL,(VC_ITEM+4)
    LD DE,(VC_ITEM+6)
chomp59_item_ready:
    RET C
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,chomp59_scalar
    RET C
    LD HL,CH59_INNER
    CALL source32_increment
    RET C
    JR chomp59_inner
chomp59_advance:
    LD HL,CH59_INDEX
    CALL source32_increment
    RET C
    JP chomp59_next
chomp59_done:
    LD HL,CH59_BEGIN
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
    LD A,(X32_OP)
    CP 169
    JP Z,chop59_done
    LD HL,CH59_TOTAL
    LD DE,N39_R
    LD BC,8
    LDIR
    XOR A
    LD (N39_R+8),A
    CALL n39_make
    RET C
    JP run32_push_owned

chomp59_scalar:
    LD (X32_TARGET),HL
    LD (X32_TARGET+2),DE
    LD A,(X32_OP)
    CP 169
    JP Z,chop59_scalar
    LD A,47
    CALL io47_output_global
    CALL NC,scalar32_capture
    RET C
    LD A,(S32_CACHE)
    OR A
    RET Z
    CP V32_RV
    JP Z,chomp59_noop
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL scalar32_string
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    CALL unicode51_length
    RET C
    LD (CH59_REMOVED),HL
    LD (CH59_REMOVED+2),DE
    LD HL,0
    LD (CH59_REMOVED+4),HL
    LD (CH59_REMOVED+6),HL
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    LD A,1
    CALL alias32_resolve
    RET C
    LD (X32_TARGET),HL
    LD (X32_TARGET+2),DE
    CALL sv32_view
    RET C
    INC HL
    BIT 7,(HL)
    JP NZ,sv32_assign_readonly
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL scalar32_string
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    CALL unicode51_flag
    RET C
    LD (CH59_UTF8),A
    LD HL,X32_LEFT
    LD DE,X32_RIGHT
    CALL unicode51_align
    RET C
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,CH59_HAY
    LD BC,12
    LDIR
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,CH59_SEP
    LD BC,12
    LDIR
    LD HL,CH59_HAY+8
    LD DE,CH59_KEEP
    LD BC,4
    LDIR
    LD HL,(CH59_SEP+8)
    LD DE,(CH59_SEP+10)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,chomp59_paragraph
    LD HL,(CH59_KEEP)
    LD DE,(CH59_SEP+8)
    OR A
    SBC HL,DE
    LD (CH59_KEEP),HL
    LD HL,(CH59_KEEP+2)
    LD DE,(CH59_SEP+10)
    SBC HL,DE
    LD (CH59_KEEP+2),HL
    JP C,chomp59_cleanup
    CALL chomp59_tail_position
    RET C
    LD HL,BF_POS
    LD DE,BF_SRC_POS
    LD BC,4
    LDIR
    LD HL,CH59_HAY
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,CH59_SEP
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD DE,BF_DST_POS
    LD BC,4
    LDIR
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL buf_compare
    RET C
    OR A
    JP NZ,chomp59_cleanup
    JR chomp59_assign
chomp59_paragraph:
    LD HL,(CH59_KEEP)
    LD DE,(CH59_KEEP+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,chomp59_paragraph_done
    LD A,H
    OR L
    DEC HL
    JR NZ,chomp59_paragraph_decremented
    DEC DE
chomp59_paragraph_decremented:
    LD (CH59_KEEP),HL
    LD (CH59_KEEP+2),DE
    CALL chomp59_tail_position
    RET C
    LD HL,(CH59_HAY)
    LD DE,(CH59_HAY+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    LD A,(HL)
    CP 10
    JR NZ,chomp59_paragraph_restore
    LD HL,CH59_REMOVED
    CALL source32_increment
    RET C
    JR chomp59_paragraph
chomp59_paragraph_restore:
    LD HL,CH59_KEEP
    CALL source32_increment
    RET C
chomp59_paragraph_done:
    LD HL,CH59_REMOVED
    CALL u64_iszero
    JP Z,chomp59_cleanup
chomp59_assign:
    LD HL,0
    LD (P32_OFFSET),HL
    LD (P32_OFFSET+2),HL
    LD HL,CH59_KEEP
    LD DE,P32_COUNT
    LD BC,4
    LDIR
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL pv32_slice
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD A,(CH59_UTF8)
    OR A
    JR NZ,chomp59_write
    CALL unicode51_flag
    RET C
    OR A
    JR Z,chomp59_write
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    CALL unicode51_downgrade
    RET C
    PUSH DE
    PUSH HL
    LD HL,X32_EXTRA
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
chomp59_write:
    LD HL,X32_EXTRA
    LD DE,V32_SOURCE_ID
    LD BC,4
    LDIR
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_assign
    RET C
    LD HL,CH59_TOTAL
    LD DE,CH59_REMOVED
    CALL u64_add
chomp59_cleanup:
    LD HL,X32_EXTRA
    CALL sv32_clear_owner
    RET C
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    RET C
    LD HL,X32_RIGHT
    JP sv32_clear_owner
chomp59_tail_position:
    LD HL,(CH59_HAY+4)
    LD DE,(CH59_KEEP)
    ADD HL,DE
    LD (BF_POS),HL
    LD HL,(CH59_HAY+6)
    LD DE,(CH59_KEEP+2)
    ADC HL,DE
    LD (BF_POS+2),HL
    RET NC
    JP buf_overflow
chomp59_noop:
    XOR A
    RET
