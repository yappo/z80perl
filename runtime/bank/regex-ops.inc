V32_REGEX EQU 12
RX36_STRING_PATTERN EQU 0xC5EC
RX36_SOURCE EQU 0xC5C0
RX36_VALUE EQU 0xC5C4
RX36_PROGRAM EQU 0xC5C8
RX36_FLAGS EQU 0xC5CC
RX36_ERROR EQU 0xC5CD
RX36_MATCH EQU 0xC5D0
RX36_INDEX EQU 0xC5D4
RX36_LENGTH EQU 0xC5D8
RX36_RANGE EQU 0xC5DC
; Borrow a source PV. Return an owned RV to a REGEXP SV which owns the
; compiled graph and an immutable snapshot of the pattern bytes.
regex36_new:
    LD (RX36_SOURCE),HL
    LD (RX36_SOURCE+2),DE
    LD (RX36_FLAGS),A
    CALL regex36_compile
    RET C
    LD (RX36_PROGRAM),HL
    LD (RX36_PROGRAM+2),DE
    CALL sv32_new
    JR C,regex36_new_failed
    LD (RX36_VALUE),HL
    LD (RX36_VALUE+2),DE
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_REGEX
    LD DE,8
    ADD HL,DE
    EX DE,HL
    LD HL,RX36_PROGRAM
    LD BC,4
    LDIR
    LD HL,(RX36_SOURCE)
    LD DE,(RX36_SOURCE+2)
    CALL sv32_clone_readonly
    JR C,regex36_value_failed
    PUSH DE
    PUSH HL
    LD HL,(RX36_VALUE)
    LD DE,(RX36_VALUE+2)
    CALL sv32_view
    LD DE,12
    ADD HL,DE
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    LD A,(RX36_FLAGS)
    LD (HL),A
    LD HL,(RX36_VALUE)
    LD DE,(RX36_VALUE+2)
    CALL sv32_make_rv
    PUSH AF
    PUSH DE
    PUSH HL
    LD HL,(RX36_VALUE)
    LD DE,(RX36_VALUE+2)
    CALL sv32_release
    POP HL
    POP DE
    POP AF
    RET
regex36_value_failed:
    LD (RX36_ERROR),A
    LD HL,(RX36_VALUE)
    LD DE,(RX36_VALUE+2)
    CALL sv32_release
    JR regex36_new_error
regex36_new_failed:
    LD (RX36_ERROR),A
    LD HL,(RX36_PROGRAM)
    LD DE,(RX36_PROGRAM+2)
    CALL vec_delete
regex36_new_error:
    LD A,(RX36_ERROR)
    SCF
    RET
regex36_release:
    PUSH IX
    PUSH HL
    POP IX
    LD L,(IX+8)
    LD H,(IX+9)
    LD E,(IX+10)
    LD D,(IX+11)
    PUSH DE
    PUSH HL
    LD L,(IX+12)
    LD H,(IX+13)
    LD E,(IX+14)
    LD D,(IX+15)
    PUSH DE
    PUSH HL
    LD (IX+12),0
    LD (IX+13),0
    LD (IX+14),0
    LD (IX+15),0
    LD L,(IX+20)
    LD H,(IX+21)
    LD E,(IX+22)
    LD D,(IX+23)
    LD (IX+20),0
    LD (IX+21),0
    LD (IX+22),0
    LD (IX+23),0
    LD A,H
    OR L
    OR D
    OR E
    JR Z,regex36_release_program
    CALL sv32_release
    JR regex36_release_source
regex36_release_program:
    LD HL,4
    ADD HL,SP
    CALL named32_read_id
    CALL vec_delete
regex36_release_source:
    PUSH AF
    POP IX
    POP HL
    POP DE
    CALL sv32_release
    PUSH IX
    POP BC
    BIT 0,C
    JR Z,regex36_release_return
    LD A,B
    SCF
regex36_release_return:
    POP BC
    POP BC
    POP IX
    RET
run36_qr:
    CALL run32_pop_left
    RET C
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_RV
    JR NZ,run36_qr_text
    CALL regex36_is_reference
    RET C
    OR A
    JR Z,run36_qr_text
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL sv32_clone
    RET C
    JP run36_qr_ready
run36_qr_text:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL scalar32_string
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    LD A,(X32_OP+16)
    CALL regex36_new
    RET C
run36_qr_ready:
    LD A,(X32_OP+2)
    AND 1
    JP Z,run32_push_owned
    JP regex36_qr_object
; Turn a pattern into an owned regex RV. Existing regex values retain their
; flags; strings are parsed with the default flags.
regex36_pattern:
    XOR A
    LD (RX36_STRING_PATTERN),A
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_RV
    JR NZ,regex36_pattern_string
    LD HL,(S32_CACHE+8)
    LD DE,(S32_CACHE+10)
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_REGEX
    JR NZ,regex36_pattern_string
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    JP sv32_retain
regex36_pattern_string:
    LD A,1
    LD (RX36_STRING_PATTERN),A
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL scalar32_string
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    XOR A
    CALL regex36_new
    RET C
    PUSH DE
    PUSH HL
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET
run36_match:
    CALL run32_pop_right
    RET C
    CALL regex36_pattern
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    CALL regex36_reuse_empty
    RET C
    LD A,(X32_OP+2)
    AND 1
    JP NZ,run36_implicit
    CALL run32_pop_left
    RET C
    JP run36_subject
run36_implicit:
    LD A,(X32_OP+2)
    AND 8
    JR Z,run37_implicit_read
    LD A,1
    CALL regex37_implicit_target
    JR run37_implicit_ready
run37_implicit_read:
    XOR A
    CALL regex37_implicit_target
run37_implicit_ready:
    RET C
run36_subject:
    PUSH DE
    PUSH HL
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD A,2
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
    CALL regex37_prepare
    RET C
run37_match_next:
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
    JP Z,run36_no_match
    CALL regex37_advance
    JP C,run36_match_finish
    CALL regex36_publish
    JP C,run36_match_finish
    LD A,(X32_OP+2)
    AND 2
    JP NZ,run36_match_false
    CALL run32_list_context
    JP C,run36_match_finish
    JP Z,run36_match_true
    LD HL,(RX36_MATCH)
    LD DE,(RX36_MATCH+2)
    CALL vec_length
    JP C,run36_match_finish
    LD (RX36_LENGTH),HL
    LD (RX36_LENGTH+2),DE
    DEC HL
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,run37_capture_groups
    LD A,(X32_OP+2)
    AND 8
    JP Z,run36_match_true
    LD HL,0
    JP run37_capture_begin
run37_capture_groups:
    LD HL,1
run37_capture_begin:
    LD (RX36_INDEX),HL
    LD HL,0
    LD (RX36_INDEX+2),HL
run36_capture_loop:
    LD HL,RX36_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(RX36_MATCH)
    LD DE,(RX36_MATCH+2)
    CALL vec_get
    JP C,run36_match_finish
    LD DE,RX36_RANGE
    LD BC,8
    LDIR
    LD HL,(RX36_RANGE)
    LD DE,(RX36_RANGE+2)
    LD A,H
    AND L
    AND D
    AND E
    INC A
    JP Z,run36_capture_undef
    LD (P32_OFFSET),HL
    LD (P32_OFFSET+2),DE
    LD HL,(RX36_RANGE+4)
    LD DE,(RX36_RANGE)
    OR A
    SBC HL,DE
    LD (P32_COUNT),HL
    LD HL,(RX36_RANGE+6)
    LD DE,(RX36_RANGE+2)
    SBC HL,DE
    LD (P32_COUNT+2),HL
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL pv32_slice
    JP C,run36_match_finish
    CALL run32_push_owned
    JP run36_capture_next
run36_capture_undef:
    LD HL,0
    LD DE,0
    CALL run32_push_borrowed
run36_capture_next:
    JP C,run36_match_finish
    LD HL,RX36_INDEX
    CALL run32_inc_cell
    JP C,run36_match_finish
    LD HL,(RX36_INDEX)
    LD DE,(RX36_LENGTH)
    OR A
    SBC HL,DE
    LD HL,(RX36_INDEX+2)
    LD DE,(RX36_LENGTH+2)
    SBC HL,DE
    JP C,run36_capture_loop
    LD A,(X32_OP+2)
    AND 8
    JP Z,run36_match_empty
    LD HL,(RX36_MATCH)
    LD DE,(RX36_MATCH+2)
    CALL vec_delete
    RET C
    JP run37_match_next
run36_no_match:
    CALL regex37_failed
    JP C,run36_match_finish
    LD A,(X32_OP+2)
    AND 2
    JP NZ,run36_match_true
    CALL run32_list_context
    JP C,run36_match_finish
    JP NZ,run36_match_empty
run36_match_false:
    XOR A
    CALL run32_boolean
    JP run36_match_finish
run36_match_true:
    LD A,1
    CALL run32_boolean
    JP run36_match_finish
run36_match_empty:
    XOR A
run36_match_finish:
    PUSH AF
    LD HL,(RX36_MATCH)
    LD DE,(RX36_MATCH+2)
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,vec_delete
    POP AF
    RET
; Called only after scalar capture. NZ identifies an RV to a regex.
regex36_is_reference:
    LD HL,(S32_CACHE+8)
    LD DE,(S32_CACHE+10)
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_REGEX
    JR Z,regex36_is_reference_yes
    XOR A
    RET
regex36_is_reference_yes:
    LD A,1
    OR A
    RET
regex36_string:
    ; The original RV keeps this referent and pattern alive throughout.
    LD DE,12
    ADD HL,DE
    PUSH HL
    CALL named32_read_id
    LD (OB32_TARGET),HL
    LD (OB32_TARGET+2),DE
    POP HL
    LD DE,4
    ADD HL,DE
    LD A,(HL)
    LD (RX36_FLAGS),A
    LD HL,S32_BYTES
    LD (HL),40
    INC HL
    LD (HL),63
    INC HL
    LD (HL),94
    INC HL
    LD A,(RX36_FLAGS)
    BIT 1,A
    JR Z,regex36_string_s
    LD (HL),109
    INC HL
regex36_string_s:
    BIT 2,A
    JR Z,regex36_string_i
    LD (HL),115
    INC HL
regex36_string_i:
    BIT 0,A
    JR Z,regex36_string_x
    LD (HL),105
    INC HL
regex36_string_x:
    BIT 3,A
    JR Z,regex36_string_colon
    LD (HL),120
    INC HL
regex36_string_colon:
    LD (HL),58
    INC HL
    LD DE,S32_BYTES
    OR A
    SBC HL,DE
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (OB32_TEMP),HL
    LD (OB32_TEMP+2),DE
    LD BC,(OB32_TARGET)
    LD (P32_OTHER),BC
    LD BC,(OB32_TARGET+2)
    LD (P32_OTHER+2),BC
    CALL pv32_concat
    JP C,object32_failed
    LD (OB32_TEXT),HL
    LD (OB32_TEXT+2),DE
    LD A,41
    LD (S32_BYTES),A
    LD HL,1
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    JP C,object32_failed
    LD (OB32_NAME),HL
    LD (OB32_NAME+2),DE
    LD (P32_OTHER),HL
    LD (P32_OTHER+2),DE
    LD HL,(OB32_TEXT)
    LD DE,(OB32_TEXT+2)
    CALL pv32_concat
    JP C,object32_failed
    PUSH DE
    PUSH HL
    CALL object32_clear
    POP HL
    POP DE
    RET
regex36_print:
    CALL regex36_string
    RET C
    PUSH DE
    PUSH HL
    CALL scalar32_print
    POP HL
    POP DE
    PUSH AF
    CALL sv32_release
    POP AF
    RET

; A unit may own regex constants, which have no edge back to a unit. It
; must still reject arbitrary RVs/CVs to avoid unit->CV->unit cycles.
; Preserve the caller's window A and its view (or local copy) in HL.
regex36_constant_type:
    LD A,(HL)
    CP V32_IV64
    JR Z,regex36_constant_valid
    CP V32_UV64
    JR Z,regex36_constant_valid
    CP V32_NV
    JR Z,regex36_constant_valid
    CP 3
    JR C,regex36_constant_valid
    CP V32_RV
    JP NZ,av32_type_error
    PUSH HL
    IN A,(0x94)
    LD C,A
    IN A,(0x95)
    LD B,A
    PUSH BC
    CALL sv32_payload_id
    CALL sv32_view
    JR C,regex36_constant_restore
    LD A,(HL)
    CP V32_REGEX
    JR Z,regex36_constant_type_ok
    CALL av32_type_error
    JR regex36_constant_restore
regex36_constant_type_ok:
    XOR A
regex36_constant_restore:
    PUSH AF
    POP DE
    POP BC
    LD A,C
    OUT (0x94),A
    LD A,B
    OUT (0x95),A
    POP HL
    PUSH DE
    POP AF
    RET
regex36_constant_valid:
    XOR A
    RET
