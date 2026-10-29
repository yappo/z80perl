; Synchronous readline scratch shares CE00..CE70 with other OP handlers,
; never with nested callbacks. Owners remain in the normal transient slots.
R47_BUFFER EQU 0xCE00
R47_CAPACITY EQU 0xCE04
R47_LENGTH EQU 0xCE08
R47_BYTE EQU 0xCE0C
R47_MODE EQU 0xCE0D
R47_WANT EQU 0xCE0E
R47_OLD_BUFFER EQU 0xCE10
R47_OLD_SIZE EQU 0xCE14
R47_SEPARATOR EQU 0xCE18
R47_LIMIT EQU 0xCE24
R47_COMPARE EQU 0xCE28
R47_TAIL EQU 0xCE2C
R47_PARAGRAPH EQU 0xCE30
R47_COUNT EQU 0xCE34

run47_readline:
    CALL io46_one_handle
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,io46_bad_handle
    PUSH DE
    PUSH HL
    CALL io47_touch
    POP HL
    POP DE
    RET C
    CALL sv32_retain
    RET C
    LD (X32_RECORD_TEMP),HL
    LD (X32_RECORD_TEMP+2),DE
    XOR A
    LD (AR48_PHASE),A
    CALL io48_argv_prepare
    RET C
    CP 2
    RET Z
    OR A
    JP Z,io47_readline_error_return
io48_readline_prepared:
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    CALL io46_require_read
    JP C,io46_file_error
    CALL run32_list_context
    RET C
    LD (R47_WANT),A
    CALL io47_separator
    RET C
    LD HL,X32_START
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
    LD HL,0
    LD (R47_COUNT),HL
    LD (R47_COUNT+2),HL
io47_record_next:
    CALL io52_layer
    RET C
    LD HL,X32_EXTRA
    CALL sv32_clear_owner
    RET C
    CALL io47_builder_init
    RET C
    LD HL,0
    LD (I52_CHAR_COUNT),HL
    LD (I52_CHAR_COUNT+2),HL
    XOR A
    LD (R47_PARAGRAPH),A
io47_record_byte:
    CALL io52_getbyte
    JR C,io47_record_end
    LD (R47_BYTE),A
    LD A,(R47_MODE)
    CP 2
    LD A,(R47_BYTE)
    JR NZ,io47_record_keep
    CP 10
    JR NZ,io47_record_keep
    LD HL,(R47_LENGTH)
    LD DE,(R47_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,io47_record_byte
    LD A,10
io47_record_keep:
    CALL io47_builder_put
    RET C
    LD A,(I52_END)
    OR A
    JR Z,io47_record_byte
    LD HL,I52_CHAR_COUNT
    CALL run32_inc_cell
    RET C
    LD A,(R47_MODE)
    OR A
    JR Z,io47_record_byte
    CP 3
    JR Z,io47_record_fixed
    CP 2
    JR Z,io47_record_paragraph
    CALL io47_separator_match
    RET C
    OR A
    JR Z,io47_record_byte
    JR io47_record_ready
io47_record_fixed:
    LD HL,(I52_CHAR_COUNT)
    LD BC,(R47_LIMIT)
    OR A
    SBC HL,BC
    JR NZ,io47_record_byte
    LD HL,(I52_CHAR_COUNT+2)
    LD BC,(R47_LIMIT+2)
    SBC HL,BC
    JR NZ,io47_record_byte
    JR io47_record_ready
io47_record_paragraph:
    LD A,(R47_BYTE)
    CP 10
    JR NZ,io47_paragraph_clear
    LD A,(R47_PARAGRAPH)
    OR A
    JR NZ,io47_paragraph_skip
    INC A
    LD (R47_PARAGRAPH),A
    JR io47_record_byte
io47_paragraph_clear:
    XOR A
    LD (R47_PARAGRAPH),A
    JR io47_record_byte
io47_paragraph_skip:
    CALL io52_getbyte
    JR C,io47_record_ready
    CP 10
    JR Z,io47_paragraph_skip
    CALL io52_unget
    RET C
    JR io47_record_ready
io47_record_end:
    LD A,B
    OR A
    JP NZ,io47_record_error
    LD HL,(R47_LENGTH)
    LD DE,(R47_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,io47_record_ready
    LD A,(R47_MODE)
    OR A
    JR NZ,io47_record_eof
    CALL io47_pointer
    RET C
    LD DE,36
    ADD HL,DE
    LD A,(HL)
    OR A
    JR NZ,io47_record_eof
io47_record_ready:
    CALL io47_builder_finish
    RET C
    CALL io52_record_attribute
    RET C
    CALL io47_pointer
    RET C
    LD DE,36
    ADD HL,DE
    LD (HL),1
    LD DE,8
    ADD HL,DE
    LD B,8
io47_line_increment:
    INC (HL)
    JR NZ,io47_line_done
    INC HL
    DJNZ io47_line_increment
io47_line_done:
    CALL io47_implicit_assign
    RET C
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    CALL run32_push_borrowed
    RET C
    LD A,(R47_WANT)
    OR A
    JP NZ,io47_record_next
    XOR A
    RET
io47_record_eof:
    LD A,1
    LD (AR48_PHASE),A
    CALL io48_argv_next
    RET C
    CP 2
    RET Z
io48_record_advanced:
    OR A
    JP NZ,io47_record_next
    LD HL,X32_EXTRA
    CALL sv32_clear_owner
    RET C
    CALL io47_implicit_assign
    RET C
    LD A,(R47_WANT)
    OR A
    RET NZ
    LD HL,0
    LD DE,0
    JP run32_push_borrowed
io47_record_error:
    LD B,A
    LD A,(IO46_SYSTEM)
    OR A
    LD A,B
    SCF
    RET NZ
    CALL io46_set_errno
    JP io47_record_eof

io47_separator:
    LD HL,io47_separator_key
    LD BC,2
    CALL io47_global
    RET C
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    OR A
    LD (R47_MODE),A
    RET Z
    CP V32_RV
    JR Z,io47_fixed_separator
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL scalar32_string
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    CALL io52_separator
    LD DE,8
    ADD HL,DE
    LD DE,R47_SEPARATOR
    LD BC,12
    LDIR
    LD HL,(R47_SEPARATOR+8)
    LD DE,(R47_SEPARATOR+10)
    LD A,H
    OR L
    OR D
    OR E
    LD A,1
    JR NZ,io47_separator_mode
    INC A
io47_separator_mode:
    LD (R47_MODE),A
    XOR A
    RET
io47_fixed_separator:
    LD HL,(S32_CACHE+8)
    LD DE,(S32_CACHE+10)
    CALL io46_integer
    RET C
    OR A
    JP NZ,io46_invalid
    LD A,H
    OR L
    OR D
    OR E
    JP Z,io46_invalid
    LD (R47_LIMIT),HL
    LD (R47_LIMIT+2),DE
    LD A,3
    JR io47_separator_mode
io47_separator_key:
    DB "$/"
; Check the suffix only when enough bytes exist; all positions are u32.
io47_separator_match:
    LD HL,(R47_LENGTH)
    LD BC,(R47_SEPARATOR+8)
    OR A
    SBC HL,BC
    LD (R47_TAIL),HL
    LD HL,(R47_LENGTH+2)
    LD BC,(R47_SEPARATOR+10)
    SBC HL,BC
    LD (R47_TAIL+2),HL
    JR NC,io47_compare_start
    XOR A
    RET
io47_compare_start:
    LD HL,0
    LD (R47_COMPARE),HL
    LD (R47_COMPARE+2),HL
io47_compare_byte:
    LD HL,(R47_COMPARE)
    LD BC,(R47_SEPARATOR+4)
    ADD HL,BC
    LD (BF_POS),HL
    LD HL,(R47_COMPARE+2)
    LD BC,(R47_SEPARATOR+6)
    ADC HL,BC
    LD (BF_POS+2),HL
    LD HL,(R47_SEPARATOR)
    LD DE,(R47_SEPARATOR+2)
    CALL buf_page
    RET C
    CALL byte32_map
    LD A,(HL)
    PUSH AF
    LD HL,R47_TAIL
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(R47_BUFFER)
    LD DE,(R47_BUFFER+2)
    CALL buf_page
    JR C,io47_compare_failed
    CALL byte32_map
    POP AF
    CP (HL)
    JR NZ,io47_compare_no
    LD HL,R47_TAIL
    CALL source32_increment
    RET C
    LD HL,R47_COMPARE
    CALL source32_increment
    RET C
    LD HL,(R47_COMPARE)
    LD BC,(R47_SEPARATOR+8)
    OR A
    SBC HL,BC
    JR NZ,io47_compare_byte
    LD HL,(R47_COMPARE+2)
    LD BC,(R47_SEPARATOR+10)
    SBC HL,BC
    JR NZ,io47_compare_byte
    LD A,1
    OR A
    RET
io47_compare_failed:
    POP BC
    RET
io47_compare_no:
    XOR A
    RET

io47_builder_init:
    LD HL,64
    LD (R47_CAPACITY),HL
    LD HL,0
    LD (R47_CAPACITY+2),HL
    LD (R47_LENGTH),HL
    LD (R47_LENGTH+2),HL
    JP io47_builder_allocate
io47_builder_put:
    LD (R47_BYTE),A
    CALL io47_builder_end
    JR NZ,io47_builder_put_ready
    ; Grow geometrically, keeping the old owner until the copy is complete.
    LD HL,R47_BUFFER
    LD DE,R47_OLD_BUFFER
    LD BC,4
    LDIR
    LD HL,R47_CAPACITY
    LD DE,R47_OLD_SIZE
    LD BC,4
    LDIR
    LD HL,R47_CAPACITY
    SLA (HL)
    INC HL
    RL (HL)
    INC HL
    RL (HL)
    INC HL
    RL (HL)
    JP C,buf_overflow
    LD HL,X32_EXTRA
    LD DE,X32_RESULT
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),HL
    CALL io47_builder_allocate
    RET C
    LD HL,R47_OLD_BUFFER
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,R47_BUFFER
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_SRC_POS),HL
    LD (BF_SRC_POS+2),HL
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    LD HL,R47_OLD_SIZE
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL buf_copy
    RET C
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
io47_builder_put_ready:
    LD A,(R47_BYTE)
    CALL io47_builder_byte
    RET C
    LD HL,R47_LENGTH
    JP run32_inc_cell
io47_builder_finish:
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    CALL sv32_view
    RET C
    LD DE,16
    ADD HL,DE
    EX DE,HL
    LD HL,R47_LENGTH
    LD BC,4
    LDIR
    XOR A
    RET
io47_builder_end:
    LD HL,(R47_LENGTH)
    LD DE,(R47_CAPACITY)
    OR A
    SBC HL,DE
    RET NZ
    LD HL,(R47_LENGTH+2)
    LD DE,(R47_CAPACITY+2)
    SBC HL,DE
    RET
io47_builder_byte:
    PUSH AF
    LD HL,R47_LENGTH
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(R47_BUFFER)
    LD DE,(R47_BUFFER+2)
    CALL buf_page
    JR C,io47_builder_byte_failed
    CALL byte32_map
    POP AF
    LD (HL),A
    XOR A
    RET
io47_builder_byte_failed:
    POP BC
    RET
io47_builder_allocate:
    LD HL,(R47_CAPACITY)
    LD DE,(R47_CAPACITY+2)
    CALL buf_new
    RET C
    LD (R47_BUFFER),HL
    LD (R47_BUFFER+2),DE
    CALL sv32_make_pv
    PUSH AF
    PUSH DE
    PUSH HL
    LD HL,(R47_BUFFER)
    LD DE,(R47_BUFFER+2)
    CALL buf_release
    POP HL
    POP DE
    POP AF
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    XOR A
    RET

io47_implicit_assign:
    LD A,(X32_OP+2)
    AND 8
    RET Z
    LD HL,io47_default_key
    LD BC,2
    CALL io47_global
    RET C
    PUSH DE
    PUSH HL
    LD HL,X32_EXTRA
    LD DE,V32_SOURCE_ID
    LD BC,4
    LDIR
    POP HL
    POP DE
    JP sv32_assign
io47_default_key:
    DB "$_"
io47_condition_value:
    LD A,(X32_OP+2)
    AND 1
    JP Z,scalar32_truth
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    OR A
    RET Z
    LD A,1
    OR A
    RET

io47_readline_error_return:
    CALL run32_list_context
    RET C
    OR A
    JR NZ,io47_error_empty_list
    LD HL,0
    LD DE,0
    JP run32_string_return
io47_error_empty_list:
    LD HL,X32_START
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    JP stack32_truncate
