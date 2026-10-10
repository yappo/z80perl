; Populate a new empty pad from a borrowed compile-time binding layout.
; DE:HL pad, PD32_LAYOUT vector. Keys are copied, values stay undef ID0.
; No lexical SV is created before executing MY. Generic closure/seed helpers
; may append additional keys; compiled positions remain the initial prefix.
PD32_LAYOUT EQU 0xE5D4
PD32_LAYOUT_INDEX EQU 0xE5D8
PD32_LAYOUT_LENGTH EQU 0xE5DC
pad32_prepare:
    CALL pad32_load
    RET C
    LD HL,(PD32_LAYOUT)
    LD DE,(PD32_LAYOUT+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL vec_length
    RET C
    LD (PD32_LAYOUT_LENGTH),HL
    LD (PD32_LAYOUT_LENGTH+2),DE
    LD (VC_COUNT),HL
    LD (VC_COUNT+2),DE
    LD HL,(C32_VECTOR)
    LD DE,(C32_VECTOR+2)
    CALL vec_resize
    RET C
    LD HL,0
    LD (PD32_LAYOUT_INDEX),HL
    LD (PD32_LAYOUT_INDEX+2),HL
pad32_prepare_next:
    LD HL,(PD32_LAYOUT_INDEX)
    LD DE,(PD32_LAYOUT_LENGTH)
    OR A
    SBC HL,DE
    LD HL,(PD32_LAYOUT_INDEX+2)
    LD DE,(PD32_LAYOUT_LENGTH+2)
    SBC HL,DE
    JR NC,pad32_prepare_done
    LD HL,PD32_LAYOUT_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(PD32_LAYOUT)
    LD DE,(PD32_LAYOUT+2)
    CALL vec_read
    RET C
    LD HL,0
    LD (VC_ITEM+4),HL
    LD (VC_ITEM+6),HL
    LD HL,(C32_VECTOR)
    LD DE,(C32_VECTOR+2)
    CALL vec_write
    RET C
    LD HL,PD32_LAYOUT_INDEX
    CALL call32_increment
    JR pad32_prepare_next
pad32_prepare_done:
    XOR A
    RET

; Parsing may add bindings after a compile-time use has created this pad.
; Preserve existing SV owners and append only the new layout suffix.
pad32_extend:
    CALL pad32_load
    RET C
    LD HL,(PD32_LAYOUT)
    LD DE,(PD32_LAYOUT+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL vec_length
    RET C
    LD (PD32_LAYOUT_LENGTH),HL
    LD (PD32_LAYOUT_LENGTH+2),DE
    LD HL,(C32_VECTOR)
    LD DE,(C32_VECTOR+2)
    CALL vec_length
    RET C
    LD (PD32_LAYOUT_INDEX),HL
    LD (PD32_LAYOUT_INDEX+2),DE
    LD BC,(PD32_LAYOUT_LENGTH)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(PD32_LAYOUT_LENGTH+2)
    SBC HL,BC
    JR C,pad32_extend_grow
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP mm_range
pad32_extend_grow:
    LD HL,PD32_LAYOUT_LENGTH
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(C32_VECTOR)
    LD DE,(C32_VECTOR+2)
    CALL vec_resize
    RET C
    JP pad32_prepare_next

; Active OP slot, validated against the binding ID. Returns the same scratch
; contract as pad32_find. Only the indexed lookup replaces its linear scan.
pad32_op_find:
    CALL pad32_cached_slot
    RET C
    LD DE,VC_ITEM
    LD BC,8
    LDIR
    LD HL,(VC_ITEM)
    LD DE,(C32_BINDING)
    OR A
    SBC HL,DE
    JP NZ,mm_range
    LD HL,(VC_ITEM+2)
    LD DE,(C32_BINDING+2)
    OR A
    SBC HL,DE
    JP NZ,mm_range
    LD HL,VC_ITEM+4
    LD DE,C32_OLD_VALUE
    LD BC,4
    LDIR
    LD A,1
    LD (C32_FOUND),A
    XOR A
    RET
pad32_op_get:
    CALL pad32_op_find
    RET C
    LD HL,(C32_OLD_VALUE)
    LD DE,(C32_OLD_VALUE+2)
    XOR A
    RET
pad32_op_ensure:
    LD (PD32_ID),HL
    LD (PD32_ID+2),DE
    CALL pad32_op_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    ; C32_INDEX/vector are the checked slot. Allocate only at write time.
    CALL sv32_new
    RET C
    LD (PD32_NEW),HL
    LD (PD32_NEW+2),DE
    LD (C32_VALUE),HL
    LD (C32_VALUE+2),DE
    CALL pad32_set_found
    LD (PD32_ERRNO),A
    PUSH AF
    LD HL,(PD32_NEW)
    LD DE,(PD32_NEW+2)
    CALL sv32_release
    POP AF
    RET
