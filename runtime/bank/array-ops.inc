; Array binding, list enumeration and elements use full u32 lengths. Language
; indices are signed 16-bit IVs; negative indices are subtracted from that
; length before any lookup. The array owner remains live across bank calls.
X32_CONTAINER EQU 0xC0B8
X32_ARRAY_LENGTH EQU 0xC0BC
X32_ARRAY_INDEX EQU 0xC0C0
X32_ELEMENT_INDEX EQU 0xC0C4
X32_ELEMENT_NEGATIVE EQU 0xC0C8
X32_CONTAINER_MODE EQU 0xC0C9
X32_CONTAINER_TYPE EQU 0xC0CA

run32_array_read:
    LD A,V32_AV
    LD (X32_CONTAINER_TYPE),A
    XOR A
    JR run32_array_binding
run32_array_write:
    LD A,V32_AV
    LD (X32_CONTAINER_TYPE),A
    LD A,1
run32_array_binding:
    LD (X32_CONTAINER_MODE),A
    LD A,(X32_OP+2)
    AND 128
    JR Z,run32_array_named
    CALL run32_pop_right
    RET C
    XOR A
    CALL alias32_resolve
    JR run32_array_value
run32_array_named:
    LD A,(X32_CONTAINER_MODE)
    OR A
    JR Z,run32_array_named_read
    CALL run32_binding_write
    JR run32_array_value
run32_array_named_read:
    LD A,(X32_OP+2)
    AND 4
    JR Z,run32_array_existing_read
    CALL run32_container_ref
    RET C
    CALL run32_pop_left
    JR run32_array_value
run32_array_existing_read:
    CALL run32_binding_read
run32_array_value:
    RET C
    LD (X32_CONTAINER),HL
    LD (X32_CONTAINER+2),DE
    CALL sv32_view
    RET C
    LD A,(X32_CONTAINER_TYPE)
    CP (HL)
    JR Z,run32_array_length
    LD A,(HL)
    OR A
    JP NZ,av32_type_error
    LD A,(X32_CONTAINER_MODE)
    OR A
    JR Z,run32_array_empty
    INC HL
    BIT 7,(HL)
    JP NZ,sv32_assign_readonly
    LD BC,4
    LD A,(X32_CONTAINER_TYPE)
    CP V32_HV
    JR NZ,run32_container_width
    LD C,8
run32_container_width:
    CALL vec_new
    RET C
    PUSH DE
    PUSH HL
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    CALL sv32_view
    POP BC
    POP DE
    LD A,(X32_CONTAINER_TYPE)
    LD (HL),A
    ; Use a short-lived view only; no remapping helper runs during this write.
    PUSH DE
    LD DE,8
    ADD HL,DE
    POP DE
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    LD (HL),E
    INC HL
    LD (HL),D
run32_array_empty:
    LD HL,0
    LD DE,0
    JR run32_array_length_ready
run32_array_length:
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    LD A,(X32_CONTAINER_TYPE)
    CP V32_HV
    JR NZ,run32_container_av_length
    CALL hv32_length
    JR run32_container_length_ready
run32_container_av_length:
    CALL av32_length
run32_container_length_ready:
    RET C
run32_array_length_ready:
    LD (X32_ARRAY_LENGTH),HL
    LD (X32_ARRAY_LENGTH+2),DE
    XOR A
    RET
run32_avref:
    LD A,V32_AV
    LD (X32_CONTAINER_TYPE),A
run32_container_ref:
    LD A,(X32_OP+2)
    AND 4
    JR Z,run32_avref_existing
    CALL run32_binding_read
    RET C
    LD A,(X32_CONTAINER_TYPE)
    CP V32_HV
    LD B,2
    JR NZ,run32_container_sigil
    LD B,4
run32_container_sigil:
    LD A,(B32_CACHE+12)
    AND 7
    CP B
    JP NZ,run32_binding_bad
    LD A,(X32_CONTAINER_TYPE)
    CP V32_HV
    JR NZ,run32_container_new_av
    CALL hv32_new
    JR run32_container_created
run32_container_new_av:
    CALL av32_new
run32_container_created:
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD (X32_TARGET),HL
    LD (X32_TARGET+2),DE
    CALL named32_declaration
    RET C
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    LD (X32_CONTAINER),HL
    LD (X32_CONTAINER+2),DE
    LD (C32_VALUE),HL
    LD (C32_VALUE+2),DE
    LD HL,X32_BINDING_ID
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    LD HL,(X32_PAD_ID)
    LD DE,(X32_PAD_ID+2)
    CALL pad32_set
    RET C
    JR run32_avref_push
run32_avref_existing:
    LD A,1
    CALL run32_array_binding
    RET C
run32_avref_push:
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    JP run32_push_borrowed
run32_array:
    CALL run32_array_read
    RET C
    CALL run32_list_context
    RET C
    JP Z,run32_array_number
    LD HL,X32_VALUES
    LD DE,X32_ENUM_STACK
    LD BC,4
    LDIR
run32_array_enumerate:
    LD HL,0
    LD (X32_ARRAY_INDEX),HL
    LD (X32_ARRAY_INDEX+2),HL
run32_array_next:
    LD HL,(X32_ARRAY_INDEX)
    LD BC,(X32_ARRAY_LENGTH)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    JR NZ,run32_array_item
    LD HL,(X32_ARRAY_INDEX+2)
    LD BC,(X32_ARRAY_LENGTH+2)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    RET Z
run32_array_item:
    LD HL,X32_ARRAY_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    CALL av32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,run32_array_push
    LD A,(X32_OP+2)
    AND 2
    JR Z,run32_array_push
    LD HL,X32_ARRAY_INDEX
    LD DE,L32_INDEX
    LD BC,4
    LDIR
    XOR A
    LD (L32_NEGATIVE),A
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    CALL alias32_array
    RET C
    CALL run32_enum_owned
    JR run32_array_advance
run32_array_push:
    CALL run32_enum_borrowed
run32_array_advance:
    RET C
    LD HL,(X32_ARRAY_INDEX)
    INC HL
    LD (X32_ARRAY_INDEX),HL
    LD A,H
    OR L
    JR NZ,run32_array_next
    LD HL,(X32_ARRAY_INDEX+2)
    INC HL
    LD (X32_ARRAY_INDEX+2),HL
    JP run32_array_next
run32_array_number:
    LD HL,(X32_ARRAY_LENGTH)
    LD DE,(X32_ARRAY_LENGTH+2)
    JP run39_count
run32_alast:
    LD A,(X32_OP+2)
    AND 3
    JR Z,run42_alast_value
    CALL run32_array_write
    RET C
    CALL alast42_new
    RET C
    JP run32_push_owned
run42_alast_value:
    CALL run32_array_read
    RET C
    LD HL,(X32_ARRAY_LENGTH)
    LD DE,(X32_ARRAY_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,run39_alast_nonempty
    LD HL,-1
    JP run32_number
run39_alast_nonempty:
    LD A,H
    OR L
    JR NZ,run39_alast_decrement
    DEC DE
run39_alast_decrement:
    DEC HL
    JP run39_count
run32_element:
    CALL run32_pop_left
    RET C
    CALL n39_magnitude32
    RET C
    LD (X32_ELEMENT_NEGATIVE),A
    LD (X32_ELEMENT_INDEX),HL
    LD (X32_ELEMENT_INDEX+2),DE
    LD A,(X32_OP+2)
    AND 3
    JR Z,run32_element_read
    CALL run32_array_write
    JR run32_element_container
run32_element_read:
    CALL run32_array_read
run32_element_container:
    RET C
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,run32_push_borrowed
    CALL sv32_view
    RET C
    LD A,(HL)
    OR A
    JR NZ,run32_element_alias
    LD HL,0
    LD DE,0
    JP run32_push_borrowed
run32_element_alias:
    LD A,(X32_OP+2)
    AND 16
    CALL NZ,local32_array_element
    RET C
    LD HL,X32_ELEMENT_INDEX
    LD DE,L32_INDEX
    LD BC,4
    LDIR
    LD A,(X32_ELEMENT_NEGATIVE)
    LD (L32_NEGATIVE),A
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    CALL alias32_array
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD A,(X32_OP+2)
    AND 1
    JR Z,run32_element_resolve
    LD A,5
run32_element_resolve:
    CALL alias32_resolve
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,run32_push_borrowed
    LD A,(X32_OP+2)
    AND 2
    JP Z,run32_push_borrowed
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    JP run32_push_borrowed
run32_apop:
    CALL run32_pop_left
    RET C
    XOR A
    CALL alias32_resolve
    RET C
    LD A,(X32_OP+2)
    AND 1
    JR NZ,run32_ashift
    CALL av32_pop
    JR run32_apop_result
run32_ashift:
    CALL av32_shift
run32_apop_result:
    RET C
    JP run32_push_owned
