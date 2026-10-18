; Split owns the original subject, compiled delimiter and result AV. Fields
; are immutable slices; no whole-subject copy is made per separator.
SP37_LIMIT EQU 0xC640
SP37_BEGIN EQU 0xC644
SP37_END EQU 0xC648
SP37_FIELDS EQU 0xC64C
SP37_KEEP EQU 0xC650
SP37_COUNT EQU 0xC654
SP37_AWK EQU 0xC658
run37_split:
    CALL run32_fixed_range
    RET C
    LD HL,0
    LD (SP37_LIMIT),HL
    LD (SP37_LIMIT+2),HL
    LD (SP37_BEGIN),HL
    LD (SP37_BEGIN+2),HL
    LD (SP37_FIELDS),HL
    LD (SP37_FIELDS+2),HL
    LD (SP37_KEEP),HL
    LD (SP37_KEEP+2),HL
    LD (SP37_COUNT),HL
    LD (SP37_COUNT+2),HL
    LD (RX36_MATCH),HL
    LD (RX36_MATCH+2),HL
    LD (R37_FROM),HL
    LD (R37_FROM+2),HL
    LD (R37_GPOS),HL
    LD (R37_GPOS+2),HL
    XOR A
    LD (SP37_AWK),A
    LD (R37_SKIP),A
    LD A,(X32_OP+16)
    CP 3
    JR NZ,split37_subject
    LD A,2
    CALL run32_string_arg
    RET C
    CALL n39_magnitude32
    RET C
    OR A
    JR Z,split39_positive_limit
    LD HL,65535
    LD DE,65535
    JR split39_store_limit
split39_positive_limit:
    BIT 7,D
    JR Z,split39_store_limit
    LD HL,65535
    LD DE,32767
split39_store_limit:
    LD (SP37_LIMIT),HL
    LD (SP37_LIMIT+2),DE
split37_subject:
    LD A,1
    CALL run32_string_arg
    RET C
    CALL regex37_subject_gpos
    RET C
    CALL scalar32_string
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    CALL pv32_capture
    RET C
    LD HL,P32_LEFT+8
    LD DE,SP37_END
    LD BC,4
    LDIR
    XOR A
    CALL run32_string_arg
    RET C
    CALL sv32_retain
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    CALL regex36_pattern
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    CALL split37_special
    RET C
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    RET C
    CALL av32_new
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    LD HL,X32_START
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
    LD HL,(SP37_END)
    LD DE,(SP37_END+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,split37_result
split37_next:
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    CALL sv32_view
    CALL sv32_payload_id
    CALL sv32_view
    CALL sv32_payload_id
    LD BC,X32_LEFT
    CALL regex37_match
    RET C
    LD (RX36_MATCH),HL
    LD (RX36_MATCH+2),DE
    LD A,H
    OR L
    OR D
    OR E
    JP Z,split37_tail
    LD HL,0
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),HL
    LD HL,(RX36_MATCH)
    LD DE,(RX36_MATCH+2)
    CALL vec_get
    JP C,split37_failed
    LD DE,RX36_RANGE
    LD BC,8
    LDIR
    LD HL,RX36_RANGE+4
    LD DE,R37_FROM
    LD BC,4
    LDIR
    LD HL,(RX36_RANGE)
    LD DE,(RX36_RANGE+4)
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,(RX36_RANGE+2)
    LD DE,(RX36_RANGE+6)
    SBC HL,DE
    LD A,H
    OR L
    OR B
    OR C
    LD A,0
    JR NZ,split37_nonempty
    INC A
split37_nonempty:
    LD (R37_SKIP),A
    ; Leading whitespace is removed even when LIMIT is 1.
    LD A,(SP37_AWK)
    OR A
    JR Z,split37_limit
    XOR A
    LD (SP37_AWK),A
    LD HL,(RX36_RANGE)
    LD DE,(RX36_RANGE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,split37_limit
    LD HL,(RX36_RANGE+4)
    LD DE,(SP37_END)
    OR A
    SBC HL,DE
    JP NZ,split37_skip
    LD HL,(RX36_RANGE+6)
    LD DE,(SP37_END+2)
    SBC HL,DE
    JP NZ,split37_skip
    CALL split37_drop_match
    RET C
    JP split37_result
split37_limit:
    LD HL,(SP37_LIMIT)
    LD DE,(SP37_LIMIT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,split37_empty_check
    BIT 7,D
    JR NZ,split37_empty_check
    LD A,H
    OR L
    JR NZ,split39_decrement_limit
    DEC DE
split39_decrement_limit:
    DEC HL
    LD BC,(SP37_FIELDS)
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    EX DE,HL
    LD DE,(SP37_FIELDS+2)
    SBC HL,DE
    LD A,H
    OR L
    OR B
    OR C
    JP Z,split37_tail_match
split37_empty_check:
    LD A,(R37_SKIP)
    OR A
    JR Z,split37_field
    LD HL,(RX36_RANGE)
    LD DE,(SP37_BEGIN)
    OR A
    SBC HL,DE
    JR NZ,split37_field
    LD HL,(RX36_RANGE+2)
    LD DE,(SP37_BEGIN+2)
    SBC HL,DE
    JP Z,split37_skip
split37_field:
    LD HL,SP37_BEGIN
    LD DE,P32_OFFSET
    LD BC,4
    LDIR
    LD HL,(RX36_RANGE)
    LD DE,(SP37_BEGIN)
    OR A
    SBC HL,DE
    LD (P32_COUNT),HL
    LD HL,(RX36_RANGE+2)
    LD DE,(SP37_BEGIN+2)
    SBC HL,DE
    LD (P32_COUNT+2),HL
    CALL split37_slice
    JP C,split37_failed
    LD HL,SP37_FIELDS
    CALL run32_inc_cell
    JP C,split37_failed
    LD HL,(RX36_MATCH)
    LD DE,(RX36_MATCH+2)
    CALL vec_length
    JP C,split37_failed
    LD (RX36_LENGTH),HL
    LD (RX36_LENGTH+2),DE
    LD HL,1
    LD (RX36_INDEX),HL
    DEC HL
    LD (RX36_INDEX+2),HL
split37_captures:
    LD HL,(RX36_INDEX)
    LD DE,(RX36_LENGTH)
    OR A
    SBC HL,DE
    LD HL,(RX36_INDEX+2)
    LD DE,(RX36_LENGTH+2)
    SBC HL,DE
    JP NC,split37_skip
    CALL regex36_capture_slice
    JP C,split37_failed
    CALL split37_append
    JP C,split37_failed
    LD HL,RX36_INDEX
    CALL run32_inc_cell
    JP C,split37_failed
    JR split37_captures
split37_skip:
    LD HL,R37_FROM
    LD DE,SP37_BEGIN
    LD BC,4
    LDIR
    CALL split37_drop_match
    RET C
    JP split37_next
split37_tail_match:
    CALL split37_drop_match
    RET C
split37_tail:
    LD HL,SP37_BEGIN
    LD DE,P32_OFFSET
    LD BC,4
    LDIR
    LD HL,(SP37_END)
    LD DE,(SP37_BEGIN)
    OR A
    SBC HL,DE
    LD (P32_COUNT),HL
    LD HL,(SP37_END+2)
    LD DE,(SP37_BEGIN+2)
    SBC HL,DE
    LD (P32_COUNT+2),HL
    CALL split37_slice
    RET C
split37_result:
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL av32_length
    RET C
    LD (SP37_COUNT),HL
    LD (SP37_COUNT+2),DE
    LD HL,(SP37_LIMIT)
    LD DE,(SP37_LIMIT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,split37_context
    LD HL,SP37_KEEP
    LD DE,SP37_COUNT
    LD BC,4
    LDIR
split37_context:
    CALL run32_list_context
    RET C
    JR NZ,split37_list
    LD HL,(SP37_COUNT)
    LD DE,(SP37_COUNT+2)
    CALL n39_from_u32
    CALL n39_make
    RET C
    JP run32_push_owned
split37_list:
    LD HL,0
    LD (RX36_INDEX),HL
    LD (RX36_INDEX+2),HL
split37_return_next:
    LD HL,(RX36_INDEX)
    LD DE,(SP37_COUNT)
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,(RX36_INDEX+2)
    LD DE,(SP37_COUNT+2)
    SBC HL,DE
    LD A,H
    OR L
    OR B
    OR C
    RET Z
    LD HL,RX36_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL av32_get
    RET C
    CALL run32_push_borrowed
    RET C
    LD HL,RX36_INDEX
    CALL run32_inc_cell
    RET C
    JR split37_return_next
split37_slice:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL pv32_slice
    RET C
split37_append:
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL av32_length
    RET C
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL av32_set
    RET C
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    CALL sv32_view
    RET C
    LD A,(HL)
    OR A
    JR Z,split37_append_done
    LD DE,16
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR Z,split37_append_done
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL av32_length
    RET C
    LD (SP37_KEEP),HL
    LD (SP37_KEEP+2),DE
split37_append_done:
    LD HL,X32_RESULT
    JP sv32_clear_owner
split37_drop_match:
    LD HL,(RX36_MATCH)
    LD DE,(RX36_MATCH+2)
    LD BC,0
    LD (RX36_MATCH),BC
    LD (RX36_MATCH+2),BC
    JP vec_delete
split37_failed:
    PUSH AF
    CALL split37_drop_match
    POP AF
    RET
; A raw single space becomes \s+ with leading whitespace removal. A lone
; ^ delimiter is multiline. These are split rules, not general m// rules.
split37_special:
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    CALL sv32_view
    CALL sv32_payload_id
    CALL sv32_view
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    CALL pv32_capture
    RET C
    LD HL,(P32_LEFT+10)
    LD A,H
    OR L
    RET NZ
    LD HL,(P32_LEFT+8)
    DEC HL
    LD A,H
    OR L
    RET NZ
    LD HL,P32_LEFT+4
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(P32_LEFT)
    LD DE,(P32_LEFT+2)
    CALL buf_page
    RET C
    CALL byte32_map
    LD A,(HL)
    CP 94
    JR Z,split37_bol
    CP 32
    RET NZ
    LD A,(RX36_STRING_PATTERN)
    OR A
    RET Z
    LD (SP37_AWK),A
    LD HL,split37_spaces
    LD DE,S32_BYTES
    LD BC,3
    LDIR
    LD HL,3
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    XOR A
    JR split37_recompile
split37_bol:
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    CALL sv32_view
    CALL sv32_payload_id
    CALL sv32_view
    LD DE,16
    ADD HL,DE
    LD A,(HL)
    OR 2
    PUSH AF
    LD DE,-4
    ADD HL,DE
    CALL named32_read_id
    POP AF
split37_recompile:
    CALL regex36_new
    RET C
    PUSH DE
    PUSH HL
    LD HL,X32_EXTRA
    CALL sv32_clear_owner
    POP HL
    POP DE
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD HL,X32_RESULT
    JP sv32_clear_owner
split37_spaces:
    DB 92,115,43
