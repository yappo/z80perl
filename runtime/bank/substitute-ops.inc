; A substitution has a transparent execution frame (kind 7). Its +44 owns
; an AV: target, frozen subject, compiled regex, output pieces, private state.
; Replacement OPs execute only after capture publication. Every continuation
; is represented by ordinary managed values; no host code evaluates Perl.
SB37_STATE EQU 0xC680
SB37_META EQU 0xC684
SB37_FLAGS EQU 0xC684
SB37_BODY EQU 0xC688
SB37_BEGIN EQU 0xC68C
SB37_FROM EQU 0xC690
SB37_COUNT EQU 0xC694
SB37_END EQU 0xC698
SB37_SKIP EQU 0xC69C
SB37_GPOS EQU 0xC6A0
SB37_PIECES EQU 0xC6A4
SB37_INDEX EQU 0xC6A8
SB37_LENGTH EQU 0xC6AC
substitute37_frame_kind:
    CP 137
    RET Z
    CP 105
    RET
substitute37_restore:
    LD A,(X32_CALL_CACHE+60)
    CP 7
    JR Z,substitute37_restore_state
    OR A
    RET
substitute37_restore_state:
    LD HL,X32_CALL_CACHE+44
    JP sv32_clear_owner
run37_substitute:
    CALL exception32_enter
    RET C
    LD HL,(X32_FLOOR)
    LD DE,(X32_FLOOR+2)
    CALL caller32_depth_decrement
    LD A,(X32_OP+2)
    BIT 0,A
    CALL Z,caller32_depth_decrement
    LD (X32_FLOOR),HL
    LD (X32_FLOOR+2),DE
    CALL run32_pop_right
    RET C
    CALL regex36_pattern
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    CALL regex36_reuse_empty
    RET C
    LD A,(X32_OP+2)
    BIT 0,A
    JR NZ,substitute37_default
    CALL run32_pop_left
    RET C
    JR substitute37_subject
substitute37_default:
    LD A,1
    CALL regex37_implicit_target
    RET C
    CALL sv32_retain
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
substitute37_subject:
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    RET C
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    LD A,(X32_OP+2)
    AND 16
    LD A,1
    JR Z,substitute37_target_mode
    INC A
substitute37_target_mode:
    CALL alias32_resolve
    RET C
    CALL sv32_retain
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    CALL scalar32_string
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    RET C
    LD HL,X32_RESULT
    LD DE,X32_LEFT
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),HL
    CALL av32_new
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD (SB37_STATE),HL
    LD (SB37_STATE+2),DE
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL substitute37_state_append
    RET C
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL substitute37_state_append
    RET C
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    CALL substitute37_state_append
    RET C
    CALL av32_new
    RET C
    CALL substitute37_append_fresh
    RET C
    LD HL,S32_BYTES
    LD DE,S32_BYTES+1
    LD BC,31
    LD (HL),0
    LDIR
    LD HL,32
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    CALL substitute37_append_fresh
    RET C
    CALL call32_top
    RET C
    LD HL,SB37_STATE
    LD DE,VC_ITEM+44
    LD BC,4
    LDIR
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    CALL vec_write
    RET C
    LD HL,0
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),HL
    CALL run32_cleanup_values
    RET C
    LD HL,SB37_META
    LD DE,SB37_META+1
    LD BC,31
    LD (HL),0
    LDIR
    LD A,(X32_OP+2)
    LD (SB37_FLAGS),A
    LD HL,X32_OP+24
    LD DE,SB37_BODY
    LD BC,4
    LDIR
    CALL substitute37_load_values
    RET C
    CALL pv32_capture
    RET C
    LD HL,P32_LEFT+8
    LD DE,SB37_END
    LD BC,4
    LDIR
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL regex37_subject_gpos
    RET C
    LD HL,R37_GPOS
    LD DE,SB37_GPOS
    LD BC,4
    LDIR
    JP substitute37_next
substitute37_state_append:
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,(SB37_STATE)
    LD DE,(SB37_STATE+2)
    CALL av32_length
    RET C
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    LD HL,(SB37_STATE)
    LD DE,(SB37_STATE+2)
    JP av32_set
substitute37_append_fresh:
    PUSH DE
    PUSH HL
    CALL substitute37_state_append
    POP HL
    POP DE
    PUSH AF
    CALL sv32_release
    POP AF
    RET
substitute37_get:
    LD L,A
    LD H,0
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    LD HL,(SB37_STATE)
    LD DE,(SB37_STATE+2)
    JP av32_get
substitute37_load_values:
    XOR A
    CALL substitute37_get
    RET C
    CALL sv32_retain
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    LD A,2
    CALL substitute37_get
    RET C
    CALL sv32_retain
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD A,3
    CALL substitute37_get
    RET C
    LD (SB37_PIECES),HL
    LD (SB37_PIECES+2),DE
    LD A,1
    CALL substitute37_get
    RET C
    CALL sv32_retain
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    RET
substitute37_map_meta:
    LD A,4
    CALL substitute37_get
    RET C
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    PUSH DE
    PUSH HL
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    POP HL
    POP DE
    CALL buf_page
    RET C
    CALL byte32_map
    XOR A
    RET
substitute37_save_meta:
    CALL substitute37_map_meta
    RET C
    EX DE,HL
    LD HL,SB37_META
    LD BC,32
    LDIR
    XOR A
    RET
substitute37_next:
    LD HL,SB37_FROM
    LD DE,R37_FROM
    LD BC,4
    LDIR
    LD HL,SB37_GPOS
    LD DE,R37_GPOS
    LD BC,4
    LDIR
    LD A,(SB37_SKIP)
    LD (R37_SKIP),A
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
    JP Z,substitute37_finish
    CALL substitute37_matched
    PUSH AF
    LD HL,(RX36_MATCH)
    LD DE,(RX36_MATCH+2)
    CALL vec_delete
    POP AF
    RET
substitute37_matched:
    CALL regex36_publish
    RET C
    ; Capture save entries belong to the enclosing scope, not this helper.
    LD HL,(X32_LOCALS)
    LD DE,(X32_LOCALS+2)
    CALL vec_length
    RET C
    PUSH DE
    PUSH HL
    CALL call32_top
    POP HL
    LD (VC_ITEM+56),HL
    POP HL
    LD (VC_ITEM+58),HL
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    CALL vec_write
    RET C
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
    LD HL,SB37_BEGIN
    LD DE,P32_OFFSET
    LD BC,4
    LDIR
    LD HL,(RX36_RANGE)
    LD DE,(SB37_BEGIN)
    OR A
    SBC HL,DE
    LD (P32_COUNT),HL
    LD HL,(RX36_RANGE+2)
    LD DE,(SB37_BEGIN+2)
    SBC HL,DE
    LD (P32_COUNT+2),HL
    CALL substitute37_slice_piece
    RET C
    LD HL,RX36_RANGE+4
    LD DE,SB37_BEGIN
    LD BC,4
    LDIR
    LD HL,SB37_BEGIN
    LD DE,SB37_FROM
    LD BC,4
    LDIR
    LD HL,SB37_BEGIN
    LD DE,SB37_GPOS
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
    JR NZ,substitute37_nonempty
    INC A
substitute37_nonempty:
    LD (SB37_SKIP),A
    LD HL,SB37_COUNT
    CALL run32_inc_cell
    RET C
    CALL substitute37_save_meta
    RET C
    LD HL,SB37_BODY
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    XOR A
    RET
substitute37_slice_piece:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL pv32_slice
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    CALL substitute37_piece
    RET C
    LD HL,X32_RESULT
    JP sv32_clear_owner
substitute37_piece:
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,(SB37_PIECES)
    LD DE,(SB37_PIECES+2)
    CALL av32_length
    RET C
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    LD HL,(SB37_PIECES)
    LD DE,(SB37_PIECES+2)
    JP av32_set
run37_substitute_continue:
    CALL call32_top
    RET C
    LD HL,VC_ITEM+44
    LD DE,SB37_STATE
    LD BC,4
    LDIR
    CALL substitute37_map_meta
    RET C
    LD DE,SB37_META
    LD BC,32
    LDIR
    CALL substitute37_load_values
    RET C
    CALL run32_pop
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    ; Freeze each result before the next match mutates the same lvalue.
    XOR A
    CALL alias32_resolve
    RET C
    CALL scalar32_string
    RET C
    PUSH DE
    PUSH HL
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    CALL substitute37_piece
    RET C
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
    LD A,(SB37_FLAGS)
    AND 8
    JP NZ,substitute37_next
substitute37_finish:
    LD HL,SB37_BEGIN
    LD DE,P32_OFFSET
    LD BC,4
    LDIR
    LD HL,(SB37_END)
    LD DE,(SB37_BEGIN)
    OR A
    SBC HL,DE
    LD (P32_COUNT),HL
    LD HL,(SB37_END+2)
    LD DE,(SB37_BEGIN+2)
    SBC HL,DE
    LD (P32_COUNT+2),HL
    CALL substitute37_slice_piece
    RET C
    CALL substitute37_save_meta
    RET C
    CALL run32_cleanup_values
    RET C
    ; Feed the existing interpolation OP a list of frozen slices, measured
    ; once and copied once into the final buffer.
    LD HL,(SB37_PIECES)
    LD DE,(SB37_PIECES+2)
    CALL av32_length
    RET C
    LD (SB37_LENGTH),HL
    LD (SB37_LENGTH+2),DE
    LD HL,0
    LD (SB37_INDEX),HL
    LD (SB37_INDEX+2),HL
substitute37_join_push:
    LD HL,SB37_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(SB37_PIECES)
    LD DE,(SB37_PIECES+2)
    CALL av32_get
    RET C
    CALL run32_push_borrowed
    RET C
    LD HL,SB37_INDEX
    CALL run32_inc_cell
    RET C
    LD HL,(SB37_INDEX)
    LD DE,(SB37_LENGTH)
    OR A
    SBC HL,DE
    LD HL,(SB37_INDEX+2)
    LD DE,(SB37_LENGTH+2)
    SBC HL,DE
    JR C,substitute37_join_push
    LD HL,SB37_LENGTH
    LD DE,X32_OP+16
    LD BC,4
    LDIR
    CALL run32_interpolate_pieces
    RET C
    CALL run32_cleanup_values
    RET C
    CALL run32_pop_left
    RET C
    LD A,(SB37_FLAGS)
    AND 16
    JR NZ,substitute37_return_string
    LD A,(SB37_FLAGS)
    AND 2
    LD B,A
    LD HL,(SB37_COUNT)
    LD DE,(SB37_COUNT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,substitute37_no_change
    XOR A
    CALL substitute37_get
    RET C
    PUSH DE
    PUSH HL
    LD HL,X32_LEFT
    LD DE,V32_SOURCE_ID
    LD BC,4
    LDIR
    POP HL
    POP DE
    CALL sv32_assign
    RET C
substitute37_no_change:
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    RET C
    LD A,(SB37_FLAGS)
    AND 2
    JR NZ,substitute37_negated
    LD HL,(SB37_COUNT)
    LD DE,(SB37_COUNT+2)
    CALL substitute39_count_value
    RET C
    JR substitute37_return_value
substitute37_negated:
    LD HL,(SB37_COUNT)
    LD DE,(SB37_COUNT+2)
    LD A,H
    OR L
    OR D
    OR E
    LD HL,0
    JR NZ,substitute37_negated_value
    INC HL
substitute37_negated_value:
    LD B,H
    LD C,L
    CALL substitute37_count_value
    RET C
    JR substitute37_return_value
substitute37_return_string:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    PUSH DE
    PUSH HL
    LD HL,0
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),HL
    POP HL
    POP DE
substitute37_return_value:
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    CALL call32_restore
    RET C
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    JP run32_push_owned

substitute37_count_value:
    LD H,B
    LD L,C
    LD DE,0
substitute39_count_value:
    LD A,H
    OR L
    OR D
    OR E
    PUSH AF
    CALL n39_from_u32
    CALL n39_make
    POP BC
    RET C
    BIT 6,C
    RET Z
    PUSH DE
    PUSH HL
    CALL sv32_view
    INC HL
    SET 0,(HL)
    POP HL
    POP DE
    XOR A
    RET
