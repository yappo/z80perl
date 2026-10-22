; Numeric require and compile-time use/no VERSION share the version parser.
version39_current:
    LD HL,version39_current_text
    LD DE,S32_BYTES
    LD BC,7
    LDIR
    LD HL,7
    LD (S32_LOCAL_LENGTH),HL
    JP scalar32_local_pv
version39_current_text:
    DB "v5.44.0"
run39_require_version:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL version39_parse
    RET C
    LD (VR39_RIGHT),HL
    LD (VR39_RIGHT+2),DE
    CALL hints40_version_components
    JR C,version39_require_failed
    CALL version39_current
    JR C,version39_require_failed
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    CALL version39_parse
    JR C,version39_require_failed
    LD (VR39_LEFT),HL
    LD (VR39_LEFT+2),DE
    CALL version39_compare
    RET C
    LD A,(X32_OP+2)
    AND 4
    JR NZ,version39_no_check
    LD A,C
    CP 1
    JP NZ,hints40_version_accepted
    JR version39_require_error
version39_no_check:
    LD A,C
    CP 1
    JP Z,run32_true
version39_require_error:
    ; Build diagnostics in managed PVs, then use the existing catchable
    ; VERSION error path. The ordinary formatter appends file and line.
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL version39_normal
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD HL,version39_required_prefix
    LD BC,5
    LD A,(X32_OP+2)
    AND 4
    JR Z,version39_prefix_ready
    LD HL,version39_modern_prefix
    LD BC,12
version39_prefix_ready:
    LD (S32_LOCAL_LENGTH),BC
    LD DE,S32_BYTES
    LDIR
    CALL scalar32_local_pv
    RET C
    LD (VR39_OUTPUT),HL
    LD (VR39_OUTPUT+2),DE
    LD HL,X32_RESULT
    LD DE,P32_OTHER
    LD BC,4
    LDIR
    LD HL,(VR39_OUTPUT)
    LD DE,(VR39_OUTPUT+2)
    CALL pv32_concat
    JR C,version39_message_failed
    PUSH DE
    PUSH HL
    LD HL,VR39_OUTPUT
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (VR39_OUTPUT),HL
    LD (VR39_OUTPUT+2),DE
    LD A,(X32_OP+2)
    AND 4
    LD HL,version39_required_suffix
    LD BC,24
    JR Z,version39_suffix_ready
    LD HL,version39_modern_suffix
    LD BC,21
version39_suffix_ready:
    LD (S32_LOCAL_LENGTH),BC
    LD DE,S32_BYTES
    LDIR
    CALL version39_append_local
    JR C,version39_message_failed
    LD HL,version39_stopped
    LD DE,S32_BYTES
    LD BC,16
    LDIR
    LD HL,16
    LD (S32_LOCAL_LENGTH),HL
    CALL version39_append_local
    JR C,version39_message_failed
    LD HL,(VR39_OUTPUT)
    LD DE,(VR39_OUTPUT+2)
    CALL sv32_view
    CALL NC,sv32_payload_id
    CALL NC,symbolref32_error_buffer
    PUSH AF
    LD HL,VR39_OUTPUT
    CALL sv32_clear_owner
    POP AF
    CP MM_E_UNDEFINED_SUB
    RET NZ
    LD A,47
    SCF
    RET
version39_message_failed:
    PUSH AF
    LD HL,VR39_OUTPUT
    CALL sv32_clear_owner
    POP AF
    RET
version39_require_failed:
    PUSH AF
    CALL version39_compare_clear
    POP AF
    RET
version39_required_prefix:
    DB "Perl "
version39_modern_prefix:
    DB "Perls since "
version39_required_suffix:
    DB " required--this is only "
version39_modern_suffix:
    DB " too modern--this is "
version39_stopped:
    DB "v5.44.0, stopped"

semantic32_39_use_version:
semantic39_use_version:
    CALL semantic32_first
    RET C
    LD HL,CC32_SEM+16
    LD DE,CC32_USE_LOCATION
    LD BC,4
    LDIR
    CALL semantic32_second
    RET C
    LD A,1
    CALL semantic32_const_setup
    RET C
    LD A,100
    CALL semantic32_setup
    LD A,2
    LD (CC32_NODE+2),A
    CALL semantic32_append
    RET C
    CALL semantic32_discard_one
    RET C
    JP semantic32_use_save
semantic32_39_no_version:
semantic39_no_version:
    CALL semantic39_use_version
    RET C
    ; The version expression was just saved as a compile-time request.
    ; Locate its REQUIRE through CONST.next and mark the upper-bound check.
    LD HL,(CC32_REQUEST)
    LD DE,(CC32_REQUEST+2)
    CALL op32_view
    RET C
    LD DE,4
    ADD HL,DE
    CALL named32_read_id
    CALL op32_view
    RET C
    INC HL
    INC HL
    SET 2,(HL)
    XOR A
    RET
