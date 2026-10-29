run46_print:
    CALL warning41_print_resume
    RET C
    LD (I46_PRINT_RESUMED),A
    OR A
    JR NZ,io46_print_handle
    CALL run32_mark_pop
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_START
    LD BC,4
    LDIR
    LD HL,X32_LIST_END
    LD DE,X32_END
    LD BC,4
    LDIR
io46_print_handle:
    XOR A
    CALL run32_string_arg
    RET C
    XOR A
    CALL io46_handle
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,io46_bad_handle
    CALL sv32_view
    CALL sv32_payload_id
    LD (IO46_BUF),HL
    LD (IO46_BUF+2),DE
    CALL io46_state_pointer
    RET C
    LD DE,8
    ADD HL,DE
    BIT 1,(HL)
    JP Z,io46_bad_handle
    LD A,(I46_PRINT_RESUMED)
    OR A
    JR NZ,io46_print_next
    LD HL,X32_START
    LD DE,X32_INDEX
    LD BC,4
    LDIR
    LD HL,X32_INDEX
    CALL source32_increment
    RET C
io46_print_next:
    LD HL,(X32_INDEX)
    LD BC,(X32_END)
    OR A
    SBC HL,BC
    JR NZ,io46_print_arg
    LD HL,(X32_INDEX+2)
    LD BC,(X32_END+2)
    SBC HL,BC
    JP Z,io46_true
io46_print_arg:
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    RET C
    LD HL,X32_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    CALL warning41_print_value
    RET C
    CP 2
    RET Z
    OR A
    JP NZ,io46_print_next
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL scalar32_string
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    CALL io46_range
    RET C
    LD HL,I46_RANGE
    LD DE,I46_BUFFER
    LD BC,4
    LDIR
    LD HL,I46_RANGE+4
    LD DE,I46_OFFSET
    LD BC,4
    LDIR
    LD HL,I46_RANGE+8
    LD DE,I46_LENGTH
    LD BC,4
    LDIR
    LD HL,0
    LD (I46_DONE),HL
    LD (I46_DONE+2),HL
io46_print_bytes:
    LD HL,(I46_LENGTH)
    LD DE,(I46_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,io46_print_advance
    CALL io46_transfer_chunk
    RET C
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    LD A,3
    CALL io46_operation
    JP C,io46_boolean_result
    CALL io46_progress
    JR io46_print_bytes
io46_print_advance:
    LD HL,X32_INDEX
    CALL source32_increment
    RET C
    JR io46_print_next
