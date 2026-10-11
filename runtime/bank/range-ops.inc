; Range scratch is borrowed and needed only during one handler. Calls in an
; endpoint may overwrite it: every handler reloads its RANGE and CV state.
; The CV captures vector reserves key 0 for an owned state pad, whose keys
; are OP IDs (a separate namespace from bindings). Main code uses unit+56.
; State SV: IV count at +8, active byte +10. Capturing closures use distinct
; pads; recursion shares its CV pad. Non-capturing anonymous prototypes share
; the unit table, matching Perl's reuse of CVs which do not require cloning.
RF32_ID EQU 0xCE00
RF32_OP EQU 0xCE04
RF32_STATE EQU 0xCE24
RF32_TABLE EQU 0xCE28
RF32_TEST EQU 0xCE2C
RF32_FINAL EQU 0xCE2D
RF32_COUNT EQU 0xCE2E
RF32_KEY EQU 0xCE30
RF32_SAVED_FLAGS EQU 0xCE34

flip32_load:
    LD HL,(X32_CURRENT)
    LD DE,(X32_CURRENT+2)
    LD A,(X32_OP)
    CP 112
    JR Z,flip32_load_id
    LD HL,(X32_OP+16)
    LD DE,(X32_OP+18)
flip32_load_id:
    LD (RF32_ID),HL
    LD (RF32_ID+2),DE
    CALL op32_view
    RET C
    LD DE,RF32_OP
    LD BC,32
    LDIR
    ; Reuse context resolution without changing the executing OP's identity.
    LD A,(X32_OP+2)
    LD (RF32_SAVED_FLAGS),A
    LD A,(RF32_OP+2)
    LD (X32_OP+2),A
    CALL run32_list_context
    PUSH AF
    LD A,(RF32_SAVED_FLAGS)
    LD (X32_OP+2),A
    POP AF
    RET
flip32_range:
    CALL flip32_load
    RET C
    RET NZ
    CALL flip32_state
    RET C
    LD DE,10
    ADD HL,DE
    LD A,(HL)
    OR A
    RET Z
    LD HL,RF32_OP+16
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    XOR A
    RET
flip32_left:
    CALL flip32_load
    RET C
    RET NZ
    CALL flip32_test
    RET C
    OR A
    JR NZ,flip32_start
    CALL flip32_exit
    RET C
    LD BC,0
    CALL sv32_make_iv
    RET C
    PUSH DE
    PUSH HL
    CALL sv32_view
    INC HL
    SET 0,(HL)
    POP HL
    POP DE
    JP run32_push_owned
flip32_start:
    CALL flip32_state
    RET C
    LD DE,8
    ADD HL,DE
    LD (HL),0
    INC HL
    LD (HL),0
    INC HL
    LD (HL),1
    LD A,(RF32_OP+2)
    AND 1
    RET Z
    DEC HL
    DEC HL
    LD (HL),1
    CALL flip32_exit
    RET C
    LD HL,1
    JP run32_number
flip32_right:
    CALL flip32_load
    RET C
    JR NZ,flip32_list
    CALL flip32_test
    RET C
    LD (RF32_FINAL),A
    CALL flip32_state
    RET C
    LD DE,8
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC DE
    LD (HL),D
    DEC HL
    LD (HL),E
    LD (RF32_COUNT),DE
    INC HL
    INC HL
    LD A,(RF32_FINAL)
    OR A
    JR Z,flip32_result
    LD (HL),0
flip32_result:
    LD BC,(RF32_COUNT)
    CALL sv32_make_iv
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD A,(RF32_FINAL)
    OR A
    JR Z,flip32_publish
    CALL sv32_view
    RET C
    INC HL
    SET 1,(HL)
flip32_publish:
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    CALL run32_push_borrowed
    RET
flip32_list:
    LD A,(RF32_OP+2)
    LD (X32_OP+2),A
    JP range32_run
flip32_exit:
    LD HL,(RF32_OP+24)
    LD DE,(RF32_OP+26)
    CALL op32_view
    RET C
    LD DE,4
    ADD HL,DE
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    XOR A
    RET

; An endpoint which compiled to a constant compares with $.; other endpoints
; use ordinary scalar truth. The key PV is owned by this compiled unit.
flip32_test:
    CALL run32_pop_left
    RET C
    LD HL,(X32_OP+24)
    LD DE,(X32_OP+26)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,flip32_line_test
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    JP scalar32_truth
flip32_line_test:
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    CALL hv32_get
    RET C
    CALL scalar32_number
    RET C
    LD (RF32_COUNT),HL
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL scalar32_number
    RET C
    LD DE,(RF32_COUNT)
    OR A
    SBC HL,DE
    JR Z,flip32_line_equal
    XOR A
    RET
flip32_line_equal:
    LD A,1
    OR A
    RET

; Returns a borrowed state view. New owners are published transactionally;
; X32_EXTRA holds an unpublished table so ordinary handler cleanup covers
; every allocation failure. pad32_ensure provides its own rollback.
flip32_state:
    LD HL,(X32_CODE)
    LD DE,(X32_CODE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,flip32_main_state
    ; Perl reuses non-capturing anonymous prototypes. This runtime creates
    ; RV/CV wrappers separately, so share their state through the unit's OP
    ; table instead. Capturing closures and named CVs retain per-CV state.
    LD HL,(X32_FUNCTION)
    LD DE,(X32_FUNCTION+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,flip32_cv_state
    CALL function32_read
    RET C
    LD A,(FN32_CACHE+24)
    AND 1
    JR Z,flip32_cv_state
    LD HL,(FN32_CACHE+20)
    LD DE,(FN32_CACHE+22)
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,flip32_main_state
flip32_cv_state:
    LD HL,(X32_CODE)
    LD DE,(X32_CODE+2)
    LD BC,0
    LD (C32_BINDING),BC
    LD (C32_BINDING+2),BC
    CALL cv32_capture_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,flip32_table_ready
    CALL pad32_new
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    ; pad creation changes capture scratch; re-resolve the CV before append.
    LD HL,0
    LD (C32_BINDING),HL
    LD (C32_BINDING+2),HL
    LD HL,(X32_CODE)
    LD DE,(X32_CODE+2)
    CALL cv32_find
    RET C
    LD HL,X32_EXTRA
    LD DE,C32_VALUE
    LD BC,4
    LDIR
    CALL cv32_capture_append_internal
    RET C
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    JR flip32_table_ready
flip32_main_state:
    CALL flip32_unit_field
    RET C
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,flip32_table_ready
    CALL pad32_new
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    CALL flip32_unit_field
    RET C
    EX DE,HL
    LD HL,X32_EXTRA
    LD BC,4
    LDIR
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    LD BC,0
    LD (X32_EXTRA),BC
    LD (X32_EXTRA+2),BC
flip32_table_ready:
    LD (RF32_TABLE),HL
    LD (RF32_TABLE+2),DE
    LD HL,RF32_ID
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    LD HL,(RF32_TABLE)
    LD DE,(RF32_TABLE+2)
    CALL pad32_ensure
    RET C
    LD (RF32_STATE),HL
    LD (RF32_STATE+2),DE
    CALL sv32_view
    RET C
    LD (HL),V32_IV
    XOR A
    RET
flip32_unit_field:
    LD HL,(X32_UNIT_ID)
    LD DE,(X32_UNIT_ID+2)
    CALL unit32_view
    RET C
    LD DE,56
    ADD HL,DE
    XOR A
    RET
