semantic32_local_scalar:
    CALL semantic32_variable
    JR semantic32_local_flag
semantic32_local_array:
    LD A,50
    LD B,2
    CALL semantic32_collection
    JR semantic32_local_flag
semantic32_local_hash:
    LD A,69
    LD B,4
    CALL semantic32_collection
semantic32_local_flag:
    RET C
    CALL compiler32_hint_block
    LD HL,(CC32_SYMBOL_BINDING)
    LD DE,(CC32_SYMBOL_BINDING+2)
    CALL binding32_read
    RET C
    LD A,(B32_CACHE+12)
    AND 9
    JP Z,semantic32_unsupported_target
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    INC HL
    INC HL
    SET 4,(HL)
    XOR A
    RET

semantic32_glob:
    LD HL,2
    CALL semantic32_rhs
    RET C
    XOR A
    CALL context32_sem
    RET C
    LD A,96
    CALL semantic32_setup
    LD HL,NS32_PREFIX
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    JP semantic32_append

semantic32_local_element:
    CALL compiler32_hint_block
    LD A,70
    LD B,4
    CALL semantic32_element
    RET C
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    INC HL
    INC HL
    SET 4,(HL)
    SET 0,(HL)
    XOR A
    RET

; Resolve the complete operand before selecting the slots to localize.
semantic32_59_local_target:
    CALL semantic32_second
    RET C
    CALL compiler32_hint_block
    LD A,44
    CALL context32_sem
    RET C
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    INC HL
    INC HL
    INC HL
    BIT 6,(HL)
    JP NZ,semantic32_wrap_list
    XOR A
    RET
