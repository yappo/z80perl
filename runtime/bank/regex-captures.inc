; Numbered capture variables are readonly scalar views of the current match.
; They own no subject: the shared match state owns an AV of immutable values.
; Save-stack kind 128 preserves that state across blocks, calls and eval.
; EE98..EECF is outside destructor scratch and remains shared with callbacks.
V32_CAPTURE EQU 13
RG36_STATE EQU 0xEE98
RG36_NUMBER EQU 0xEE9C
RG36_POS EQU 0xEEA0
RG36_LENGTH EQU 0xEEA4
RG36_DIGIT EQU 0xEEA8
RG36_OVERFLOW EQU 0xEEA9
RX36_NEW_STATE EQU 0xC5E4
RX36_CAPTURE EQU 0xC5E8

; Inspect a scalar slot key without creating it. Return A=1 only for $[1-9]\d*.
; gv.c only makes numeric names up to I32_MAX magical; larger names are ordinary.
regex36_number_key:
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_length
    RET C
    LD (RG36_LENGTH),HL
    LD (RG36_LENGTH+2),DE
    LD A,D
    OR E
    OR H
    JR NZ,regex36_number_start
    LD A,L
    CP 2
    JP C,regex36_not_number
regex36_number_start:
    LD HL,0
    LD (RG36_POS),HL
    LD (RG36_POS+2),HL
    LD (RG36_NUMBER),HL
    LD (RG36_NUMBER+2),HL
    XOR A
    LD (RG36_OVERFLOW),A
    CALL regex36_key_byte
    RET C
    CP 36
    JP NZ,regex36_not_number
    CALL regex36_key_byte
    RET C
    CALL regex37_scalar_key
    RET C
    OR A
    RET NZ
    LD A,(RG36_DIGIT)
    CP 49
    JP C,regex36_not_number
    CP 58
    JP NC,regex36_not_number
regex36_number_digit:
    SUB 48
    LD (RG36_DIGIT),A
    LD A,(RG36_OVERFLOW)
    OR A
    JR NZ,regex36_number_more
    ; result = result*10 + digit, with carry on all four bytes.
    LD HL,(RG36_NUMBER)
    LD DE,(RG36_NUMBER+2)
    PUSH DE
    PUSH HL
    ADD HL,HL
    RL E
    RL D
    JR C,regex36_number_overflow_pop
    ADD HL,HL
    RL E
    RL D
    JR C,regex36_number_overflow_pop
    POP BC
    ADD HL,BC
    POP BC
    EX DE,HL
    ADC HL,BC
    EX DE,HL
    JR C,regex36_number_overflow
    ADD HL,HL
    RL E
    RL D
    JR C,regex36_number_overflow
    LD A,(RG36_DIGIT)
    LD C,A
    LD B,0
    ADD HL,BC
    JR NC,regex36_number_store
    INC DE
    LD A,D
    OR E
    JR Z,regex36_number_overflow
regex36_number_store:
    LD (RG36_NUMBER),HL
    LD (RG36_NUMBER+2),DE
    JR regex36_number_more
regex36_number_overflow_pop:
    POP BC
    POP BC
regex36_number_overflow:
    LD HL,65535
    LD (RG36_NUMBER),HL
    LD (RG36_NUMBER+2),HL
    LD A,1
    LD (RG36_OVERFLOW),A
regex36_number_more:
    LD HL,(RG36_POS)
    LD DE,(RG36_LENGTH)
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,(RG36_POS+2)
    LD DE,(RG36_LENGTH+2)
    SBC HL,DE
    LD A,H
    OR L
    OR B
    OR C
    JR Z,regex36_number_yes
    CALL regex36_key_byte
    RET C
    CP 48
    JR C,regex36_not_number
    CP 58
    JR NC,regex36_not_number
    JP regex36_number_digit
regex36_number_yes:
    LD A,(RG36_NUMBER+3)
    BIT 7,A
    JR NZ,regex36_not_number
    LD A,1
    OR A
    RET
regex36_not_number:
    XOR A
    RET
regex36_key_byte:
    LD HL,RG36_POS
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_page
    RET C
    CALL byte32_map
    LD A,(HL)
    PUSH AF
    LD HL,RG36_POS
    CALL run32_inc_cell
    POP AF
    OR A
    RET
regex36_global_mode:
    LD A,(GS32_MODE)
    OR A
    RET NZ
    CALL errno42_key
    RET C
    OR A
    JR NZ,quote37_global_magic
    CALL phase59_key
    RET C
    OR A
    JP NZ,quote37_global_magic
    CALL warning41_key
    RET C
    OR A
    JR NZ,quote37_global_magic
    CALL hints40_hash_key
    RET C
    OR A
    JR NZ,quote37_global_magic
    CALL hints40_scalar_key
    RET C
    OR A
    JR NZ,quote37_global_magic
    CALL regex36_number_key
    RET C
    OR A
    JR NZ,quote37_global_magic
    CALL quote37_separator_key
    RET C
    OR A
    JR NZ,quote37_global_magic
    CALL regex37_array_key
    RET C
    OR A
    RET Z
quote37_global_magic:
    LD A,2
    LD (GS32_MODE),A
    XOR A
    RET
regex36_capture_new:
    CALL sv32_new
    RET C
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_CAPTURE
    INC HL
    LD (HL),128
    LD DE,7
    ADD HL,DE
    EX DE,HL
    LD HL,RG36_NUMBER
    LD BC,4
    LDIR
    POP HL
    POP DE
    XOR A
    RET
regex36_capture_read:
    ; A readonly reference can be made without resolving its current value.
    LD A,(L32_MODE)
    BIT 2,A
    JR Z,regex36_capture_value
    LD HL,(L32_CURRENT)
    LD DE,(L32_CURRENT+2)
    XOR A
    RET
regex36_capture_value:
    LD HL,(L32_VIEW)
    CALL sv32_payload_id
    ; Ordinary capture n is slot 6+n; negative selectors name metadata.
    LD A,D
    AND E
    AND H
    INC A
    JR NZ,regex37_capture_number
    LD A,L
    CP 255
    LD HL,4
    JR Z,regex37_capture_meta
    CP 254
    LD HL,5
    JR Z,regex37_capture_meta
    JP alias32_read_absent
regex37_capture_number:
    LD BC,6
    ADD HL,BC
    JR NC,regex36_capture_get
    INC DE
    JR regex36_capture_get
regex37_capture_meta:
    LD DE,0
regex36_capture_get:
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    LD HL,(RG36_STATE)
    LD DE,(RG36_STATE+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,alias32_read_absent
    CALL av32_get
    RET C
    JP alias32_resolve_next

; Return owned PV (or ID0 for an unmatched group) from RX36_MATCH/INDEX.
regex36_capture_slice:
    LD HL,RX36_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(RX36_MATCH)
    LD DE,(RX36_MATCH+2)
    CALL vec_get
    RET C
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
    JR NZ,regex36_slice_present
    LD HL,0
    LD DE,0
    XOR A
    RET
regex36_slice_present:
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
    RET C
    PUSH DE
    PUSH HL
    CALL sv32_view
    INC HL
    SET 7,(HL)
    POP HL
    POP DE
    XOR A
    RET
regex36_state_append:
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,(RX36_NEW_STATE)
    LD DE,(RX36_NEW_STATE+2)
    CALL av32_length
    RET C
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    LD HL,(RX36_NEW_STATE)
    LD DE,(RX36_NEW_STATE+2)
    JP av32_set
regex36_publish:
    CALL av32_new
    RET C
    LD (RX36_NEW_STATE),HL
    LD (RX36_NEW_STATE+2),DE
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    CALL regex36_state_append
    JP C,regex36_publish_error
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL regex36_state_append
    JP C,regex36_publish_error
    CALL regex37_metadata
    JP C,regex36_publish_error
    LD HL,(RX36_MATCH)
    LD DE,(RX36_MATCH+2)
    CALL vec_length
    JP C,regex36_publish_error
    LD (RX36_LENGTH),HL
    LD (RX36_LENGTH+2),DE
    LD HL,0
    LD (RX36_INDEX),HL
    LD (RX36_INDEX+2),HL
regex36_publish_next:
    CALL regex36_capture_slice
    JP C,regex36_publish_error
    LD (RX36_CAPTURE),HL
    LD (RX36_CAPTURE+2),DE
    CALL regex36_state_append
    JP C,regex36_publish_error
    LD HL,RX36_CAPTURE
    CALL sv32_clear_owner
    JP C,regex36_publish_error
    LD HL,RX36_INDEX
    CALL run32_inc_cell
    JP C,regex36_publish_error
    LD HL,(RX36_INDEX)
    LD DE,(RX36_LENGTH)
    OR A
    SBC HL,DE
    LD HL,(RX36_INDEX+2)
    LD DE,(RX36_LENGTH+2)
    SBC HL,DE
    JR C,regex36_publish_next
    CALL regex37_repeated_publish
    JP NZ,regex37_replace_state
    ; Transfer the previous shared state into the save stack atomically
    ; with respect to resource failure. The old state is intact on failure.
    LD HL,(X32_LOCALS)
    LD DE,(X32_LOCALS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,regex36_publish_save
    LD BC,32
    CALL vec_new
    JP C,regex36_publish_error
    LD (X32_LOCALS),HL
    LD (X32_LOCALS+2),DE
regex36_publish_save:
    LD HL,VC_ITEM
    LD DE,VC_ITEM+1
    LD BC,31
    LD (HL),0
    LDIR
    LD HL,RG36_STATE
    LD DE,VC_ITEM+4
    LD BC,4
    LDIR
    LD A,128
    LD (VC_ITEM+20),A
    LD HL,(X32_LOCALS)
    LD DE,(X32_LOCALS+2)
    CALL vec_append
    JP C,regex36_publish_error
regex37_transfer_state:
    LD HL,RX36_NEW_STATE
    LD DE,RG36_STATE
    LD BC,4
    LDIR
    LD HL,0
    LD (RX36_NEW_STATE),HL
    LD (RX36_NEW_STATE+2),HL
    XOR A
    RET
regex36_publish_error:
    PUSH AF
    LD HL,RX36_CAPTURE
    CALL sv32_clear_owner
    LD HL,RX36_NEW_STATE
    CALL sv32_clear_owner
    POP AF
    SCF
    RET
regex36_restore:
    LD HL,(H32_VALUE)
    LD DE,(H32_VALUE+2)
    CALL sv32_retain
    RET C
    PUSH DE
    PUSH HL
    LD HL,(RG36_STATE)
    LD DE,(RG36_STATE+2)
    POP BC
    LD (RG36_STATE),BC
    POP BC
    LD (RG36_STATE+2),BC
    CALL sv32_release
    RET C
    JP local32_restored
regex36_state_cleanup:
    LD HL,RG36_STATE
    JP sv32_clear_owner

; An empty match pattern uses the last successful pattern in dynamic scope.
; qr itself remains an ordinary immutable empty compiled value.
regex36_reuse_empty:
    LD A,(X32_OP+2)
    AND 4
    JR NZ,regex36_reuse_check
    LD A,(RX36_STRING_PATTERN)
    OR A
    RET Z
regex36_reuse_check:
    LD HL,(RG36_STATE)
    LD DE,(RG36_STATE+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    CALL sv32_view
    RET C
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    CALL pv32_capture
    RET C
    LD HL,(P32_LEFT+8)
    LD DE,(P32_LEFT+10)
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),HL
    LD HL,(RG36_STATE)
    LD DE,(RG36_STATE+2)
    CALL av32_get
    RET C
    CALL sv32_retain
    RET C
    PUSH DE
    PUSH HL
    LD HL,X32_EXTRA
    CALL sv32_clear_owner
    POP HL
    POP DE
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    RET

; local $1 does not hide the current capture, and assignment still fails.
regex36_local:
    LD HL,H32_KEY
    LD DE,GS32_INPUT_KEY
    LD BC,4
    LDIR
    CALL regex36_number_key
    RET C
    OR A
    JP Z,local32_bind
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    JP hv32_ensure
regex36_lexical_name:
    LD A,(CC32_SYMBOL_MODE)
    CP 1
    JR NZ,regex36_name_allowed
    CALL namespace32_head
    RET C
    LD A,(NS32_HEAD)
    CP 48
    JR C,regex36_name_allowed
    CP 58
    JP C,lexer32_unsupported
regex36_name_allowed:
    XOR A
    RET

; pp_qr returns a distinct object for each evaluation. Share immutable
; compiled nodes by retaining their unblessed prototype, not by sharing
; the mutable class attribute of the returned object.
RX36_QR_INPUT EQU 0xC5F0
RX36_QR_OBJECT EQU 0xC5F4
regex36_qr_object:
    LD (RX36_QR_INPUT),HL
    LD (RX36_QR_INPUT+2),DE
    CALL sv32_view
    CALL sv32_payload_id
    CALL sv32_view
    LD DE,8
    ADD HL,DE
    LD DE,OB32_FRAME
    LD BC,16
    LDIR
    LD HL,(OB32_FRAME+12)
    LD DE,(OB32_FRAME+14)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,regex36_qr_prototype
    LD HL,(RX36_QR_INPUT)
    LD DE,(RX36_QR_INPUT+2)
    CALL sv32_view
    CALL sv32_payload_id
regex36_qr_prototype:
    CALL sv32_retain
    JP C,regex36_qr_failed
    LD (OB32_FRAME+12),HL
    LD (OB32_FRAME+14),DE
    CALL sv32_new
    JR NC,regex36_qr_allocated
    PUSH AF
    LD HL,(OB32_FRAME+12)
    LD DE,(OB32_FRAME+14)
    CALL sv32_release
    POP AF
    JP regex36_qr_failed
regex36_qr_allocated:
    LD (RX36_QR_OBJECT),HL
    LD (RX36_QR_OBJECT+2),DE
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_REGEX
    LD DE,8
    ADD HL,DE
    EX DE,HL
    LD HL,OB32_FRAME
    LD BC,16
    LDIR
    LD HL,(V32_FRESH_VIEW)
    LD DE,12
    ADD HL,DE
    XOR A
    LD (HL),A
    INC HL
    LD (HL),A
    INC HL
    LD (HL),A
    INC HL
    LD (HL),A
    ; The prototype owner has transferred, but source still needs an owner.
    LD HL,(OB32_FRAME+4)
    LD DE,(OB32_FRAME+6)
    CALL sv32_retain
    JP C,regex36_qr_failed
    PUSH DE
    PUSH HL
    LD HL,(RX36_QR_OBJECT)
    LD DE,(RX36_QR_OBJECT+2)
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
    LD HL,regex36_class_name
    LD DE,S32_BYTES
    LD BC,6
    LDIR
    LD HL,6
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    JP C,regex36_qr_failed
    LD (OB32_TEMP),HL
    LD (OB32_TEMP+2),DE
    CALL stash32_runtime_class
    JP C,regex36_qr_failed
    LD (OB32_NAME),HL
    LD (OB32_NAME+2),DE
    CALL sv32_view
    CALL sv32_payload_id
    PUSH DE
    PUSH HL
    CALL buf_retain
    POP HL
    POP DE
    JP C,regex36_qr_failed
    PUSH DE
    PUSH HL
    LD HL,(RX36_QR_OBJECT)
    LD DE,(RX36_QR_OBJECT+2)
    CALL sv32_view
    LD DE,24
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
    LD A,1
    LD (DG35_NEEDED),A
    CALL object32_clear
    JP C,regex36_qr_failed
    LD HL,(RX36_QR_OBJECT)
    LD DE,(RX36_QR_OBJECT+2)
    CALL sv32_make_rv
    JP C,regex36_qr_failed
    PUSH DE
    PUSH HL
    CALL regex36_qr_cleanup
    POP HL
    POP DE
    RET C
    JP run32_push_owned
regex36_qr_failed:
    PUSH AF
    CALL object32_clear
    CALL regex36_qr_cleanup
    POP AF
    SCF
    RET
regex36_qr_cleanup:
    LD HL,RX36_QR_OBJECT
    CALL sv32_clear_owner
    RET C
    LD HL,RX36_QR_INPUT
    JP sv32_clear_owner
regex36_class_name:
    DB "Regexp"

; Native CVs have no source function record. A first source definition must
; still compare its prototype with the current GV/CODE slot (Regexp::DESTROY
; has an empty prototype). Later source definitions use the publication chain.
fold36_native_definition:
    LD HL,(CC32_SUB_ID)
    LD DE,(CC32_SUB_ID+2)
    CALL function32_read
    RET C
    LD HL,FN32_CACHE+4
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL hv32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL globwarn32_cv
    RET C
    OR A
    JR Z,fold36_no_native
    CALL sv32_view
    RET C
    INC HL
    BIT 2,(HL)
    JR Z,fold42_native_flags
    DEC HL
    CALL stash42_cv_metadata
    JR fold42_definition_ready
fold42_native_flags:
    BIT 6,(HL)
    JR Z,fold36_no_native
    DEC HL
    CALL globwarn32_stub_flags
    LD A,(FN32_CACHE+24)
    OR 8
    LD (FN32_CACHE+24),A
fold42_definition_ready:
    LD HL,1
    LD DE,0
    OR A
    RET
fold36_no_native:
    LD HL,0
    LD DE,0
    XOR A
    RET
fold36_print_prototype_name:
    LD HL,(CC32_SUB_NAME)
    LD DE,(CC32_SUB_NAME+2)
    CALL caller32_named_name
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

; An internal /g loop needs one enclosing-scope save, not one save per match.
; The flag is in the execution copy of MATCH, never in the immutable OP.
regex37_repeated_publish:
    LD A,(X32_OP)
    CP 138
    JR Z,regex37_publish_repeat
    CP 133
    JR NZ,regex37_publish_first
    LD HL,X32_OP+2
    BIT 7,(HL)
    JR NZ,regex37_publish_repeat
    SET 7,(HL)
regex37_publish_first:
    XOR A
    RET
regex37_publish_repeat:
    LD A,1
    OR A
    RET
regex37_replace_state:
    LD HL,RG36_STATE
    CALL sv32_clear_owner
    JP C,regex36_publish_error
    JP regex37_transfer_state
