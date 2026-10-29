; Runtime symbolic lookup uses the same canonical names as static bindings.
; Private CEB0..CEDB scratch is in the execution page, not compiler storage.
; All helper-owned allocations are cleared before returning, including errors.
SR32_NAME EQU 0xCEB0
SR32_KEY EQU 0xCEB4
SR32_RANGE EQU 0xCEB8
SR32_LENGTH EQU 0xCEC4
SR32_RESULT EQU 0xCEC8
SR32_SIGIL EQU 0xCECC
SR32_CREATE EQU 0xCECD
SR32_ERROR EQU 0xCECE
X32_CODE_ERROR_NAME EQU 0xCEDC

; Borrowed name DE:HL, A=sigil (0 CODE), B=create. NS32_PREFIX is borrowed.
; Return borrowed slot DE:HL. Missing read returns 0; it never creates a slot.
symbolref32_lookup:
    LD (SR32_SIGIL),A
    LD A,B
    LD (SR32_CREATE),A
    CALL scalar32_string
    RET C
    LD (SR32_NAME),HL
    LD (SR32_NAME+2),DE
    CALL stash32_runtime_symbol
    JP C,symbolref32_failed
symbolref32_normalize:
    LD A,128
    CALL namespace32_name
    JP C,symbolref32_failed
    PUSH DE
    PUSH HL
    LD HL,SR32_NAME
    CALL sv32_clear_owner
    POP HL
    POP DE
    LD (SR32_NAME),HL
    LD (SR32_NAME+2),DE
    JP C,symbolref32_failed
    CALL sv32_view
    JP C,symbolref32_failed
    LD DE,8
    ADD HL,DE
    LD DE,SR32_RANGE
    LD BC,12
    LDIR
    LD HL,SR32_RANGE+8
    LD DE,SR32_LENGTH
    LD BC,4
    LDIR
    LD A,(SR32_SIGIL)
    OR A
    JR Z,symbolref32_allocate_key
    LD HL,SR32_LENGTH
    CALL source32_increment
    JP C,symbolref32_failed
symbolref32_allocate_key:
    LD HL,(SR32_LENGTH)
    LD DE,(SR32_LENGTH+2)
    CALL buf_new
    JP C,symbolref32_failed
    LD (SR32_KEY),HL
    LD (SR32_KEY+2),DE
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    LD HL,0
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    LD A,(SR32_SIGIL)
    OR A
    JR Z,symbolref32_copy_key
    LD (BF_FILL),A
    LD HL,1
    LD (BF_COUNT),HL
    LD HL,0
    LD (BF_COUNT+2),HL
    CALL buf_fill
    JP C,symbolref32_failed
    LD HL,1
    LD (BF_DST_POS),HL
symbolref32_copy_key:
    LD HL,SR32_RANGE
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
    JP C,symbolref32_failed
    LD HL,SR32_KEY
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    LD A,(SR32_CREATE)
    OR A
    JR NZ,symbolref32_ensure
    CALL hv32_get
    JR symbolref32_found
symbolref32_ensure:
    LD A,(SR32_CREATE)
    CP 3
    JR NZ,symbolref32_regular_ensure
    CALL symbolref32_ensure_code
    JR symbolref32_found
symbolref32_regular_ensure:
    CP 2
    JR Z,symbolref32_local
    CALL hv32_ensure
    JR symbolref32_found
symbolref32_local:
    LD A,(SR32_SIGIL)
    LD B,0
    CP 64
    JR NZ,symbolref32_local_hash
    LD B,2
symbolref32_local_hash:
    CP 37
    JR NZ,symbolref32_local_bind
    LD B,4
symbolref32_local_bind:
    LD A,B
    LD (B32_CACHE+12),A
    CALL local32_bind
symbolref32_found:
    JP C,symbolref32_failed
    LD (SR32_RESULT),HL
    LD (SR32_RESULT+2),DE
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,symbolref32_clear_found
    LD A,(SR32_SIGIL)
    OR A
    JR NZ,symbolref32_clear_found
    LD HL,X32_CODE_ERROR_NAME
    CALL sv32_clear_owner
    JP C,symbolref32_failed
    LD HL,SR32_NAME
    LD DE,X32_CODE_ERROR_NAME
    LD BC,4
    LDIR
    LD HL,0
    LD (SR32_NAME),HL
    LD (SR32_NAME+2),HL
symbolref32_clear_found:
    CALL symbolref32_clear
    RET C
    LD HL,(SR32_RESULT)
    LD DE,(SR32_RESULT+2)
    XOR A
    RET
symbolref32_failed:
    LD (SR32_ERROR),A
    CALL symbolref32_clear
    LD A,(SR32_ERROR)
    SCF
    RET
symbolref32_clear:
    LD HL,SR32_NAME
    CALL sv32_clear_owner
    RET C
    LD HL,(SR32_KEY)
    LD DE,(SR32_KEY+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL buf_release
    RET C
    LD HL,0
    LD (SR32_KEY),HL
    LD (SR32_KEY+2),HL
    XOR A
    RET

symbolref32_deref:
    CALL hints40_refs_deref
    RET C
    LD HL,X32_OP+24
    LD DE,NS32_PREFIX
    LD BC,4
    LDIR
    LD A,(X32_OP+2)
    AND 1
    LD B,A
    LD A,(X32_OP+2)
    AND 16
    JR Z,symbolref32_deref_mode
    LD B,2
symbolref32_deref_mode:
    LD A,(X32_REF_TYPE)
    OR A
    LD A,36
    JR Z,symbolref32_deref_key
    LD A,(X32_REF_TYPE)
    CP V32_AV
    LD A,64
    JR Z,symbolref32_deref_key
    LD A,37
symbolref32_deref_key:
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL symbolref32_lookup
    RET C
symbolref32_deref_value:
    LD (X32_CONTAINER),HL
    LD (X32_CONTAINER+2),DE
    LD A,(X32_REF_TYPE)
    OR A
    JP Z,run32_avref_push
    LD (X32_CONTAINER_TYPE),A
    LD A,(X32_OP+2)
    AND 1
    LD (X32_CONTAINER_MODE),A
    CALL run32_array_value
    RET C
    LD A,(X32_OP+2)
    AND 1
    JP NZ,run32_avref_push
    ; Missing collection reads are empty; do not try to inspect SV ID zero
    ; as an actual AV/HV. Enumeration uses the already computed length.
    CALL run32_list_context
    RET C
    JP Z,run32_array_number
    LD HL,X32_VALUES
    LD DE,X32_ENUM_STACK
    LD BC,4
    LDIR
    LD A,(X32_REF_TYPE)
    CP V32_AV
    JP Z,run32_array_enumerate
    LD A,(X32_OP+16)
    LD (X32_HASH_MODE),A
    JP run32_hash_enumerate

symbolref32_coderef:
    CALL run32_pop_left
    RET C
    XOR A
    CALL alias32_resolve
    RET C
    LD (X32_TARGET),HL
    LD (X32_TARGET+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_RV
    JR Z,symbolref32_code_ready
    CP V32_GV
    JR Z,symbolref32_glob_code
    LD A,(X32_OP+2)
    AND 1
    JR Z,symbolref40_code_permitted
    XOR A
    CALL hints40_check_refs
    RET C
symbolref40_code_permitted:
    LD HL,X32_OP+24
    LD DE,NS32_PREFIX
    LD BC,4
    LDIR
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
symbolref32_lookup_code:
    LD B,3
    XOR A
    CALL symbolref32_lookup
    PUSH AF
    PUSH DE
    PUSH HL
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    POP HL
    POP DE
    POP AF
    RET C
    LD (X32_TARGET),HL
    LD (X32_TARGET+2),DE
    LD A,H
    OR L
    OR D
    OR E
    JP Z,named32_undefined
    CALL sv32_view
    RET C
symbolref32_code_ready:
    LD A,(HL)
    CP V32_RV
    JP NZ,av32_type_error
    CALL sv32_payload_id
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_CV
    JP NZ,av32_type_error
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_clone
    RET C
    JP run32_push_owned

symbolref32_ensure_code:
    CALL hv32_ensure
symbolref42_code_slot:
    RET C
    LD (SR32_RESULT),HL
    LD (SR32_RESULT+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_RV
    JR Z,symbolref32_ensured_code
    OR A
    JP NZ,av32_type_error
    LD HL,0
    LD (C32_ENTRY),HL
    LD (C32_ENTRY+2),HL
    LD (C32_FUNCTION),HL
    LD (C32_FUNCTION+2),HL
    LD HL,(X32_UNIT_ID)
    LD DE,(X32_UNIT_ID+2)
    CALL cv32_new
    RET C
    LD (X32_RECORD_TEMP),HL
    LD (X32_RECORD_TEMP+2),DE
    CALL sv32_view
    RET C
    INC HL
    SET 5,(HL)
    LD DE,19
    ADD HL,DE
    EX DE,HL
    LD HL,GS32_BORROWED_GV
    LD BC,4
    LDIR
    LD HL,(X32_RECORD_TEMP)
    LD DE,(X32_RECORD_TEMP+2)
    CALL sv32_make_rv
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD (V32_SOURCE_ID),HL
    LD (V32_SOURCE_ID+2),DE
    LD HL,(SR32_RESULT)
    LD DE,(SR32_RESULT+2)
    CALL sv32_assign
    RET C
symbolref32_ensured_code:
    LD HL,(SR32_RESULT)
    LD DE,(SR32_RESULT+2)
    XOR A
    RET

; A stub CV borrows its GV, like Perl's CvGV association. The global
; registry keeps GV identities alive throughout an execution environment.
; Calls through an old stub re-read that GV's CODE slot on EACH call. The
; CV still owns its original unit and empty captures vector for destruction.
cv32_follow:
    PUSH DE
    PUSH HL
    CALL sv32_view
    JR C,cv32_follow_error
    LD A,(HL)
    CP V32_CV
    JR NZ,cv32_follow_bad
    INC HL
    BIT 5,(HL)
    DEC HL
    JR NZ,cv32_follow_stub
cv32_follow_done:
    POP HL
    POP DE
    XOR A
    RET
cv32_follow_stub:
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    CALL globwarn32_code_slot
    JR C,cv32_follow_error
    LD A,H
    OR L
    OR D
    OR E
    JR Z,cv32_follow_done
    CALL globwarn32_cv
    JR C,cv32_follow_error
    OR A
    JR Z,cv32_follow_done
    POP BC
    PUSH BC
    OR A
    SBC HL,BC
    ADD HL,BC
    JR NZ,cv32_follow_next
    POP BC
    POP AF
    PUSH AF
    PUSH BC
    PUSH HL
    PUSH DE
    PUSH AF
    POP BC
    EX DE,HL
    OR A
    SBC HL,BC
    POP DE
    POP HL
    JR Z,cv32_follow_done
cv32_follow_next:
    POP BC
    POP BC
    JR cv32_follow
cv32_follow_bad:
    LD A,V32_E_TYPE
    SCF
cv32_follow_error:
    POP HL
    POP DE
    RET

symbolref32_defined_code:
    CALL run32_mark_pop
    RET C
    CALL run32_pop_left
    RET C
    XOR A
    CALL alias32_resolve
    RET C
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    CALL cv32_follow
    RET C
    CALL sv32_view
    RET C
    INC HL
    BIT 6,(HL)
    DEC HL
    LD A,1
    JP NZ,run32_boolean
    LD DE,16
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JP run32_boolean

MM_E_LOCAL_REFERENCE EQU 44
symbolref32_local_reference_error:
    LD A,MM_E_LOCAL_REFERENCE
    SCF
    RET

; Keep a canonical missing name until diagnostic formatting has finished.
; This execution-owned PV also survives a diagnostic hook or saved machine.
symbolref32_error_glob:
    CALL sv32_view
    RET C
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
symbolref32_error_buffer:
    CALL sv32_make_pv
    RET C
    PUSH DE
    PUSH HL
    LD HL,X32_CODE_ERROR_NAME
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (X32_CODE_ERROR_NAME),HL
    LD (X32_CODE_ERROR_NAME+2),DE
    JP named32_undefined

; Called while the stopped execution page is still mapped.
symbolref32_diagnostic_name:
    LD A,(X32_OP)
    CP 30
    JR Z,symbolref32_diagnostic_static
    CP 85
    JR NZ,symbolref32_diagnostic_dynamic
symbolref32_diagnostic_static:
    LD HL,(X32_OP+16)
    LD DE,(X32_OP+18)
    CALL function32_read
    RET C
    LD HL,(FN32_CACHE+4)
    LD DE,(FN32_CACHE+6)
    CALL symbolref32_error_buffer
    CP MM_E_UNDEFINED_SUB
    SCF
    RET NZ
symbolref32_diagnostic_dynamic:
    LD HL,(X32_CODE_ERROR_NAME)
    LD DE,(X32_CODE_ERROR_NAME+2)
    CALL namespace32_scan
    RET C
    LD A,(NS32_EXPLICIT)
    LD (M32_FUNCTION_QUALIFIED),A
    LD HL,(X32_CODE_ERROR_NAME)
    LD DE,(X32_CODE_ERROR_NAME+2)
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    LD (M32_FUNCTION_NAME),HL
    LD (M32_FUNCTION_NAME+2),DE
    XOR A
    RET

symbolref32_glob_code:
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    CALL sv32_make_pv
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD BC,0
    LD (NS32_PREFIX),BC
    LD (NS32_PREFIX+2),BC
    JP symbolref32_lookup_code
