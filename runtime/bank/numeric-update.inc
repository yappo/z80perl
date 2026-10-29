; Increment a never-numerically-used PV matching [A-Za-z]*[0-9]*. Preserve
; leading zeroes and alphabetic carry. EXTRA (postincrement's old snapshot)
; is untouched; RESULT owns the unpublished replacement on every exit.
; A=1 handled, A=0 numeric path, carry error.
n39_string_increment:
    LD A,(X32_OP)
    CP 13
    JR Z,n39_string_increment_target
n39_string_increment_skip:
    XOR A
    RET
n39_string_increment_target:
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_PV
    JR NZ,n39_string_increment_skip
    LD A,(S32_CACHE+1)
    AND 4
    JR NZ,n39_string_increment_skip
    CALL scalar32_pv_range
    RET C
    LD HL,S32_CACHE+8
    LD DE,R32_RANGE
    LD BC,12
    LDIR
    LD HL,R32_RANGE+4
    LD DE,R32_POSITION
    LD BC,4
    LDIR
    LD HL,R32_RANGE+8
    LD DE,X32_JOIN_LENGTH
    LD BC,4
    LDIR
    XOR A
    LD (R32_MODE),A
    LD HL,(X32_JOIN_LENGTH)
    LD DE,(X32_JOIN_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,n39_string_increment_skip
n39_string_validate:
    CALL range32_byte
    RET C
    LD A,(HL)
    CP 48
    JR C,n39_string_increment_skip
    CP 58
    JR C,n39_string_digit
    LD A,(R32_MODE)
    OR A
    JR NZ,n39_string_increment_skip
    LD A,(HL)
    CP 65
    JR C,n39_string_increment_skip
    CP 91
    JR C,n39_string_valid
    CP 97
    JR C,n39_string_increment_skip
    CP 123
    JR NC,n39_string_increment_skip
    JR n39_string_valid
n39_string_digit:
    LD A,1
    LD (R32_MODE),A
n39_string_valid:
    LD HL,R32_POSITION
    CALL run32_inc_cell
    RET C
    LD HL,X32_JOIN_LENGTH
    CALL slice32_decrement_cell
    LD HL,(X32_JOIN_LENGTH)
    LD DE,(X32_JOIN_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,n39_string_validate
    LD HL,R32_RANGE+8
    LD DE,X32_JOIN_LENGTH
    LD BC,4
    LDIR
    LD HL,X32_JOIN_LENGTH
    CALL run32_inc_cell
    RET C
    LD HL,(X32_JOIN_LENGTH)
    LD DE,(X32_JOIN_LENGTH+2)
    CALL buf_new
    RET C
    LD (X32_JOIN_BUFFER),HL
    LD (X32_JOIN_BUFFER+2),DE
    CALL sv32_make_pv
    JP C,run32_join_buffer_failed
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    PUSH DE
    PUSH HL
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL unicode51_flag
    POP HL
    POP DE
    OR A
    CALL NZ,unicode51_set_utf8
    LD HL,(X32_JOIN_BUFFER)
    LD DE,(X32_JOIN_BUFFER+2)
    CALL buf_release
    RET C
    LD HL,X32_JOIN_BUFFER
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,1
    LD (BF_DST_POS),HL
    DEC HL
    LD (BF_DST_POS+2),HL
    LD HL,R32_RANGE
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD DE,BF_SRC_POS
    LD BC,4
    LDIR
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL buf_copy
    RET C
    LD HL,X32_JOIN_BUFFER
    LD DE,R32_RANGE
    LD BC,4
    LDIR
    LD HL,R32_RANGE+8
    LD DE,R32_POSITION
    LD BC,4
    LDIR
n39_string_carry:
    CALL range32_byte
    RET C
    LD A,(HL)
    CP 57
    JR Z,n39_string_carry_digit
    CP 90
    JR Z,n39_string_carry_upper
    CP 122
    JR Z,n39_string_carry_lower
    INC (HL)
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    CALL sv32_view
    RET C
    LD DE,12
    ADD HL,DE
    LD (HL),1
    LD DE,4
    ADD HL,DE
    EX DE,HL
    LD HL,R32_RANGE+8
    LD BC,4
    LDIR
    JR n39_string_increment_done
n39_string_carry_digit:
    LD (HL),48
    LD A,49
    JR n39_string_carry_byte
n39_string_carry_upper:
    LD (HL),65
    LD A,65
    JR n39_string_carry_byte
n39_string_carry_lower:
    LD (HL),97
    LD A,97
n39_string_carry_byte:
    LD (R32_CARRY),A
    LD HL,R32_POSITION
    CALL slice32_decrement_cell
    LD HL,(R32_POSITION)
    LD DE,(R32_POSITION+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,n39_string_carry
    CALL range32_byte
    RET C
    LD A,(R32_CARRY)
    LD (HL),A
n39_string_increment_done:
    LD A,1
    OR A
    RET

; pp_negate's string case: identifiers acquire '-', '+' swaps to '-', and
; a leading '-' swaps to '+' unless the whole value is a valid number.
; Return A=1 with an owned RESULT, or A=0 for ordinary numeric negation.
n39_string_negate:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_PV
    JP NZ,n39_string_increment_skip
    CALL scalar32_pv_range
    RET C
    LD HL,(S32_LENGTH)
    LD DE,(S32_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,n39_string_increment_skip
    LD HL,S32_CACHE+8
    LD DE,R32_RANGE
    LD BC,12
    LDIR
    LD HL,R32_RANGE+4
    LD DE,R32_POSITION
    LD BC,4
    LDIR
    CALL range32_byte
    RET C
    LD A,(HL)
    LD (R32_MODE),A
    CP 43
    JR Z,n39_negate_sign
    CP 45
    JR Z,n39_negate_probe
    CP 95
    JR Z,n39_negate_identifier
    CP 65
    JP C,n39_string_increment_skip
    CP 91
    JR C,n39_negate_identifier
    CP 97
    JP C,n39_string_increment_skip
    CP 123
    JP NC,n39_string_increment_skip
n39_negate_identifier:
    LD A,(S32_CACHE+1)
    AND 4
    JR Z,n39_negate_prepend
n39_negate_probe:
    LD HL,R32_RANGE
    LD DE,N39_ORIGINAL_A
    LD BC,12
    LDIR
    XOR A
    LD (N39_PARSE_MODE),A
    CALL n39_parse
    RET C
    LD A,(N39_PARSE_VALID)
    CP 2
    JP Z,n39_string_increment_skip
    LD A,(R32_MODE)
    CP 45
    JR Z,n39_negate_sign
n39_negate_prepend:
    LD A,45
    LD (S32_BYTES),A
    LD HL,0
    JR n39_negate_slice
n39_negate_sign:
    LD A,(R32_MODE)
    XOR 6
    LD (S32_BYTES),A
    LD HL,1
n39_negate_slice:
    LD (P32_OFFSET),HL
    LD DE,0
    LD (P32_OFFSET+2),DE
    EX DE,HL
    LD HL,(R32_RANGE+8)
    OR A
    SBC HL,DE
    LD (P32_COUNT),HL
    LD HL,(R32_RANGE+10)
    LD DE,0
    SBC HL,DE
    LD (P32_COUNT+2),HL
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL pv32_slice
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD HL,1
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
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
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD A,1
    OR A
    RET
