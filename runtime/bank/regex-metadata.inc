; Match state: regex, subject, starts AV, ends AV, prematch, postmatch,
; then group 0, group 1, ... . All published entries are immutable.
; Array views retain their own empty vector and resolve the active state on
; each access, so a reference to @-/@+ follows dynamic capture restoration.
RG37_ARRAY EQU 0xC660
RG37_COLUMN EQU 0xC664
RG37_LAST EQU 0xC668
regex37_scalar_key:
    LD (RG36_DIGIT),A
    LD HL,(RG36_LENGTH)
    LD DE,2
    OR A
    SBC HL,DE
    JR NZ,regex37_key_no
    LD HL,(RG36_LENGTH+2)
    LD A,H
    OR L
    JR NZ,regex37_key_no
    LD A,(RG36_DIGIT)
    LD HL,0
    LD DE,0
    CP 38
    JR Z,regex37_key_yes
    LD HL,65535
    LD DE,65535
    CP 96
    JR Z,regex37_key_yes
    DEC HL
    CP 39
    JR Z,regex37_key_yes
regex37_key_no:
    XOR A
    RET
regex37_key_yes:
    LD (RG36_NUMBER),HL
    LD (RG36_NUMBER+2),DE
    LD A,1
    OR A
    RET
regex37_array_key:
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_length
    RET C
    LD A,D
    OR E
    OR H
    JR NZ,regex37_key_no
    LD A,L
    CP 2
    JR NZ,regex37_key_no
    LD HL,0
    LD (RG36_POS),HL
    LD (RG36_POS+2),HL
    CALL regex36_key_byte
    RET C
    CP 64
    JR NZ,regex37_key_no
    CALL regex36_key_byte
    RET C
    LD HL,2
    LD DE,0
    CP 45
    JR Z,regex37_key_yes
    INC HL
    CP 43
    JR NZ,regex37_key_no
    LD DE,0
    JR regex37_key_yes
regex37_array_new:
    CALL regex37_array_key
    RET C
    PUSH AF
    CALL av32_new
    POP BC
    RET C
    BIT 6,C
    RET NZ
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    INC HL
    LD (HL),192
    LD DE,27
    ADD HL,DE
    EX DE,HL
    LD HL,RG36_NUMBER
    LD BC,4
    LDIR
    POP HL
    POP DE
    XOR A
    RET
regex37_array_view:
    PUSH HL
    LD DE,28
    ADD HL,DE
    CALL named32_read_id
    PUSH DE
    PUSH HL
    LD HL,(RG36_STATE)
    LD DE,(RG36_STATE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,regex37_array_empty
    CALL sv32_view
    CALL sv32_payload_id
    POP BC
    LD (VC_INDEX),BC
    POP BC
    LD (VC_INDEX+2),BC
    CALL vec_get
    JR C,regex37_array_return
    CALL named32_read_id
    CALL sv32_view
    JR C,regex37_array_return
    CALL sv32_payload_id
    LD (A32_VECTOR),HL
    LD (A32_VECTOR+2),DE
    XOR A
regex37_array_return:
    POP HL
    RET
regex37_array_empty:
    POP BC
    POP BC
    POP HL
    XOR A
    RET
regex37_metadata:
    LD HL,0
    LD (RG37_COLUMN),HL
regex37_offsets_begin:
    CALL av32_new
    RET C
    LD (RX36_CAPTURE),HL
    LD (RX36_CAPTURE+2),DE
    LD (RG37_ARRAY),HL
    LD (RG37_ARRAY+2),DE
    CALL regex36_state_append
    RET C
    LD HL,RX36_CAPTURE
    CALL sv32_clear_owner
    RET C
    LD HL,(RX36_MATCH)
    LD DE,(RX36_MATCH+2)
    CALL vec_length
    RET C
    LD (RX36_LENGTH),HL
    LD (RX36_LENGTH+2),DE
    LD HL,0
    LD (RX36_INDEX),HL
    LD (RX36_INDEX+2),HL
    LD (RG37_LAST),HL
    LD (RG37_LAST+2),HL
regex37_offsets_next:
    LD HL,RX36_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(RX36_MATCH)
    LD DE,(RX36_MATCH+2)
    CALL vec_get
    RET C
    LD DE,(RG37_COLUMN)
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    AND L
    AND D
    AND E
    INC A
    JR Z,regex37_offset_absent
    LD (U51_TARGET),HL
    LD (U51_TARGET+2),DE
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL unicode51_charpos
    RET C
    CALL n39_from_u32
    CALL n39_make
    RET C
    PUSH DE
    PUSH HL
    CALL sv32_view
    INC HL
    SET 7,(HL)
    POP HL
    POP DE
    PUSH DE
    PUSH HL
    LD HL,RX36_INDEX
    LD DE,RG37_LAST
    LD BC,4
    LDIR
    LD HL,RG37_LAST
    CALL run32_inc_cell
    POP HL
    POP DE
    JR regex37_offset_ready
regex37_offset_absent:
    LD HL,0
    LD DE,0
regex37_offset_ready:
    LD (RX36_CAPTURE),HL
    LD (RX36_CAPTURE+2),DE
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,RX36_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(RG37_ARRAY)
    LD DE,(RG37_ARRAY+2)
    CALL av32_set
    RET C
    LD HL,RX36_CAPTURE
    CALL sv32_clear_owner
    RET C
    LD HL,RX36_INDEX
    CALL run32_inc_cell
    RET C
    LD HL,(RX36_INDEX)
    LD DE,(RX36_LENGTH)
    OR A
    SBC HL,DE
    LD HL,(RX36_INDEX+2)
    LD DE,(RX36_LENGTH+2)
    SBC HL,DE
    JP C,regex37_offsets_next
    LD A,(RG37_COLUMN)
    OR A
    JR NZ,regex37_offsets_readonly
    LD HL,RG37_LAST
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    ; Shrinking the private starts array discards only trailing undef slots.
    LD HL,(RG37_ARRAY)
    LD DE,(RG37_ARRAY+2)
    CALL av32_load
    RET C
    LD HL,RG37_LAST
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(A32_VECTOR)
    LD DE,(A32_VECTOR+2)
    CALL vec_resize
    RET C
regex37_offsets_readonly:
    LD HL,(RG37_ARRAY)
    LD DE,(RG37_ARRAY+2)
    CALL sv32_view
    RET C
    INC HL
    SET 7,(HL)
    LD A,(RG37_COLUMN)
    OR A
    JR NZ,regex37_match_sides
    LD HL,4
    LD (RG37_COLUMN),HL
    JP regex37_offsets_begin
regex37_match_sides:
    LD HL,0
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),HL
    LD HL,(RX36_MATCH)
    LD DE,(RX36_MATCH+2)
    CALL vec_get
    RET C
    LD DE,RX36_RANGE
    LD BC,8
    LDIR
    LD HL,0
    LD (P32_OFFSET),HL
    LD (P32_OFFSET+2),HL
    LD HL,RX36_RANGE
    LD DE,P32_COUNT
    LD BC,4
    LDIR
    CALL regex37_side_append
    RET C
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL pv32_capture
    RET C
    LD HL,RX36_RANGE+4
    LD DE,P32_OFFSET
    LD BC,4
    LDIR
    LD HL,(P32_LEFT+8)
    LD DE,(P32_OFFSET)
    OR A
    SBC HL,DE
    LD (P32_COUNT),HL
    LD HL,(P32_LEFT+10)
    LD DE,(P32_OFFSET+2)
    SBC HL,DE
    LD (P32_COUNT+2),HL
regex37_side_append:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL pv32_slice
    RET C
    LD (RX36_CAPTURE),HL
    LD (RX36_CAPTURE+2),DE
    CALL sv32_view
    RET C
    INC HL
    SET 7,(HL)
    LD HL,(RX36_CAPTURE)
    LD DE,(RX36_CAPTURE+2)
    CALL regex36_state_append
    RET C
    LD HL,RX36_CAPTURE
    JP sv32_clear_owner
