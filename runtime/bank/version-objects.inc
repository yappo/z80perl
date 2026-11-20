; Core version objects use ordinary blessed HV/RV/AV ownership. Their
; visible fields follow vutil.c: version => AV ref, original => PV, qv => IV.
VO39_HV EQU 0xCEB0
VO39_AV EQU 0xCEB4
VO39_ORIGINAL EQU 0xCEB8
VO39_KEY EQU 0xCEBC
VO39_TEMP EQU 0xCEC0
VO39_RESULT EQU 0xCEC4
VO39_CLASS EQU 0xCEC8
VO39_TARGET EQU 0xCECC
VO39_ERROR EQU 0xCED0
VO39_QV EQU 0xCED1
VO39_KIND EQU 0xCED2
VO39_INPUT EQU 0xCED4
VO39_ALPHA EQU 0xCED8
VO39_WIDTH EQU 0xCED9

; S32_CACHE contains a captured RV. NZ iff its referent belongs to version.
version39_is_object:
    LD A,(S32_CACHE)
    CP V32_RV
    JR NZ,version39_not_object
    CALL object32_captured_class
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,version39_not_object
    PUSH DE
    PUSH HL
    CALL buf_length
    POP BC
    PUSH BC
    LD A,D
    OR E
    OR H
    JR NZ,version39_class_pop_no
    LD A,L
    CP 7
    JR NZ,version39_class_pop_no
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    POP HL
    POP DE
    CALL buf_page
    RET C
    CALL byte32_map
    LD DE,version39_class_name
    LD B,7
version39_class_byte:
    LD A,(DE)
    CP (HL)
    JR NZ,version39_not_object
    INC HL
    INC DE
    DJNZ version39_class_byte
    LD A,1
    OR A
    RET
version39_class_pop_no:
    POP HL
    POP DE
version39_not_object:
    XOR A
    RET
version39_class_name:
    DB "version"
version39_object_clear:
    LD HL,VO39_HV
    CALL sv32_clear_owner
    RET C
    LD HL,VO39_AV
    CALL sv32_clear_owner
    RET C
    LD HL,VO39_ORIGINAL
    CALL sv32_clear_owner
    RET C
    LD HL,VO39_KEY
    CALL sv32_clear_owner
    RET C
    LD HL,VO39_TEMP
    CALL sv32_clear_owner
    RET C
    LD HL,VO39_CLASS
    JP sv32_clear_owner
version39_object_failed:
    LD (VO39_ERROR),A
    CALL version39_object_clear
    LD HL,VO39_RESULT
    CALL sv32_clear_owner
    LD A,(VO39_ERROR)
    SCF
    RET
; Borrowed scalar -> owned version RV.
version39_new:
    PUSH DE
    PUSH HL
    LD HL,VO39_HV
    LD DE,VO39_HV+1
    LD BC,31
    LD (HL),0
    LDIR
    POP HL
    POP DE
    CALL scalar32_capture
    JP C,version39_object_failed
    LD A,(S32_CACHE)
    OR A
    JR NZ,version39_new_defined
    LD A,48
    LD (S32_BYTES),A
    LD HL,1
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    JR version39_new_text
version39_new_defined:
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL scalar32_string
version39_new_text:
    JP C,version39_object_failed
    LD (VO39_ORIGINAL),HL
    LD (VO39_ORIGINAL+2),DE
    CALL version39_parse
    JP C,version39_object_failed
    LD (VO39_AV),HL
    LD (VO39_AV+2),DE
    LD A,(VR39_QV)
    LD (VO39_QV),A
    LD A,(VR39_UNDER)
    LD (VO39_ALPHA),A
    LD A,(VR39_WIDTH)
    LD (VO39_WIDTH),A
    LD HL,(VO39_ORIGINAL)
    LD DE,(VO39_ORIGINAL+2)
    CALL sv32_view
    JP C,version39_object_failed
    INC HL
    INC HL
    INC HL
    BIT 2,(HL)
    LD HL,(VO39_ORIGINAL)
    LD DE,(VO39_ORIGINAL+2)
    JR NZ,version39_new_vstring
    CALL version39_original_text
    JR version39_new_spelling
version39_new_vstring:
    CALL version39_normal
version39_new_spelling:
    JP C,version39_object_failed
    PUSH DE
    PUSH HL
    LD HL,VO39_ORIGINAL
    CALL sv32_clear_owner
    POP HL
    POP DE
    JP C,version39_object_failed
    LD (VO39_ORIGINAL),HL
    LD (VO39_ORIGINAL+2),DE
version39_new_hv:
    CALL hv32_new
    JP C,version39_object_failed
    LD (VO39_HV),HL
    LD (VO39_HV+2),DE
    LD HL,(VO39_AV)
    LD DE,(VO39_AV+2)
    CALL sv32_make_rv
    JP C,version39_object_failed
    LD (VO39_TEMP),HL
    LD (VO39_TEMP+2),DE
    LD (H32_VALUE),HL
    LD (H32_VALUE+2),DE
    LD HL,version39_class_name
    LD BC,7
    CALL version39_set_field
    JP C,version39_object_failed
    LD HL,VO39_TEMP
    CALL sv32_clear_owner
    JP C,version39_object_failed
    LD HL,VO39_ORIGINAL
    LD DE,H32_VALUE
    LD BC,4
    LDIR
    LD HL,version39_original_name
    LD BC,8
    CALL version39_set_field
    JP C,version39_object_failed
    LD A,(VO39_QV)
    OR A
    JR Z,version39_alpha
    LD BC,1
    CALL sv32_make_iv
    JP C,version39_object_failed
    LD (VO39_TEMP),HL
    LD (VO39_TEMP+2),DE
    LD (H32_VALUE),HL
    LD (H32_VALUE+2),DE
    LD HL,version39_qv_name
    LD BC,2
    CALL version39_set_field
    JP C,version39_object_failed
version39_alpha:
    LD HL,VO39_TEMP
    CALL sv32_clear_owner
    JP C,version39_object_failed
    LD A,(VO39_ALPHA)
    OR A
    JR Z,version39_bless
    LD BC,1
    CALL sv32_make_iv
    JP C,version39_object_failed
    LD (VO39_TEMP),HL
    LD (VO39_TEMP+2),DE
    LD (H32_VALUE),HL
    LD (H32_VALUE+2),DE
    LD HL,version39_alpha_name
    LD BC,5
    CALL version39_set_field
    JP C,version39_object_failed
    LD HL,VO39_TEMP
    CALL sv32_clear_owner
    JP C,version39_object_failed
    LD A,(VO39_WIDTH)
    OR A
    JR Z,version39_bless
    CP 3
    JR NC,version39_bless
    LD C,A
    LD B,0
    CALL sv32_make_iv
    JP C,version39_object_failed
    LD (VO39_TEMP),HL
    LD (VO39_TEMP+2),DE
    LD (H32_VALUE),HL
    LD (H32_VALUE+2),DE
    LD HL,version39_width_name
    LD BC,5
    CALL version39_set_field
    JP C,version39_object_failed
version39_bless:
    LD A,1
    LD (DG35_NEEDED),A
    LD HL,version39_class_name
    LD DE,S32_BYTES
    LD BC,7
    LDIR
    LD HL,7
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    JP C,version39_object_failed
    LD (VO39_CLASS),HL
    LD (VO39_CLASS+2),DE
    CALL sv32_view
    CALL NC,sv32_payload_id
    JP C,version39_object_failed
    LD (VO39_TARGET),HL
    LD (VO39_TARGET+2),DE
    CALL buf_retain
    JP C,version39_object_failed
    LD HL,(VO39_HV)
    LD DE,(VO39_HV+2)
    CALL sv32_view
    LD DE,24
    ADD HL,DE
    EX DE,HL
    LD HL,VO39_TARGET
    LD BC,4
    LDIR
    LD HL,(VO39_HV)
    LD DE,(VO39_HV+2)
    CALL sv32_make_rv
    JP C,version39_object_failed
    LD (VO39_RESULT),HL
    LD (VO39_RESULT+2),DE
    CALL version39_object_clear
    JP C,version39_object_failed
    LD HL,(VO39_RESULT)
    LD DE,(VO39_RESULT+2)
    LD BC,0
    LD (VO39_RESULT),BC
    LD (VO39_RESULT+2),BC
    XOR A
    RET
version39_set_field:
    CALL version39_field_key
    RET C
    LD HL,(VO39_HV)
    LD DE,(VO39_HV+2)
    CALL hv32_set
    PUSH AF
    LD HL,VO39_KEY
    CALL sv32_clear_owner
    POP AF
    RET
version39_field_key:
    LD (S32_LOCAL_LENGTH),BC
    LD DE,S32_BYTES
    LDIR
    CALL scalar32_local_pv
    RET C
    LD (VO39_KEY),HL
    LD (VO39_KEY+2),DE
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    XOR A
    RET
version39_original_name:
    DB "original"
version39_qv_name:
    DB "qv"
version39_alpha_name:
    DB "alpha"
version39_width_name:
    DB "width"
; Captured RV -> borrowed field. The original RV retains its HV throughout.
version39_get_field:
    PUSH BC
    PUSH HL
    LD HL,(S32_CACHE+8)
    LD DE,(S32_CACHE+10)
    LD (VO39_TARGET),HL
    LD (VO39_TARGET+2),DE
    POP HL
    POP BC
    CALL version39_field_key
    RET C
    LD HL,(VO39_TARGET)
    LD DE,(VO39_TARGET+2)
    CALL hv32_get
    PUSH AF
    PUSH DE
    PUSH HL
    LD HL,VO39_KEY
    CALL sv32_clear_owner
    POP HL
    POP DE
    POP AF
    RET
version39_object_parts:
    LD HL,version39_class_name
    LD BC,7
    CALL version39_get_field
    RET C
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_RV
    JP NZ,av32_type_error
    CALL sv32_payload_id
    CALL sv32_retain
    RET C
    PUSH DE
    PUSH HL
    CALL av32_length
    POP HL
    POP DE
    RET NC
    PUSH AF
    CALL sv32_release
    POP AF
    RET
version39_string:
    LD HL,version39_original_name
    LD BC,8
    CALL version39_get_field
    RET C
    JP sv32_clone
version39_print:
    CALL version39_string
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

version39_native_count:
    LD A,D
    OR E
    OR H
    OR L
    JP Z,universal34_arguments
    JP universal34_read_args
version39_native:
    LD A,(UN34_NATIVE)
    CP 9
    JR NC,version39_native_new
    LD HL,(UN34_INVOCANT)
    LD DE,(UN34_INVOCANT+2)
    CALL scalar32_capture
    JP C,universal34_failed
    CALL version39_is_object
    JP C,universal34_failed
    OR A
    JP Z,universal34_arguments
    LD A,(UN34_NATIVE)
    CP 8
    JR Z,version39_native_string
    CALL version39_object_parts
    JP C,universal34_failed
    LD A,(UN34_NATIVE)
    SUB 6
    CALL version39_render
    JP C,universal34_failed
    JP universal34_result
version39_native_string:
    CALL version39_string
    JP C,universal34_failed
    JP universal34_result
version39_native_new:
    LD HL,(UN34_ARG)
    LD DE,(UN34_ARG+2)
    CALL version39_new
    JP C,universal34_failed
    JP universal34_result

version39_globals:
    ; Module globals are already installed; all values use ordinary GV slots.
    LD HL,version39_old_value
    LD DE,S32_BYTES
    LD BC,8
    LDIR
    LD HL,8
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (VO39_TEMP),HL
    LD (VO39_TEMP+2),DE
    CALL version39_readonly
    LD HL,version39_old_key
    LD BC,2
    CALL version39_global_set
    JP C,version39_object_failed
    LD HL,VO39_TEMP
    CALL sv32_clear_owner
    RET C
    CALL version39_current
    RET C
    LD (VO39_INPUT),HL
    LD (VO39_INPUT+2),DE
    CALL version39_new
    JR C,version39_global_new_failed
    LD (VO39_TEMP),HL
    LD (VO39_TEMP+2),DE
    CALL version39_readonly
    LD HL,VO39_INPUT
    CALL sv32_clear_owner
    JP C,version39_object_failed
    LD HL,version39_new_key
    LD BC,2
    CALL version39_global_set
    JP C,version39_object_failed
    LD HL,VO39_TEMP
    JP sv32_clear_owner
version39_global_new_failed:
    PUSH AF
    LD HL,VO39_INPUT
    CALL sv32_clear_owner
    POP AF
    JP version39_object_failed
version39_old_value:
    DB "5.044000"
version39_old_key:
    DB 36,93
version39_new_key:
    DB 36,22
version39_readonly:
    PUSH DE
    PUSH HL
    CALL sv32_view
    INC HL
    SET 7,(HL)
    POP HL
    POP DE
    RET
version39_global_set:
    CALL version39_field_key
    RET C
    LD HL,VO39_TEMP
    LD DE,H32_VALUE
    LD BC,4
    LDIR
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    CALL hv32_set
    JR C,version39_global_set_done
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    CALL hv32_get
    CALL NC,version39_readonly
version39_global_set_done:
    PUSH AF
    LD HL,VO39_KEY
    CALL sv32_clear_owner
    POP AF
    RET

; Compare version objects through their component arrays. Ordinary scalar
; comparisons return A=0 so the common numeric/string handler continues.
version39_compare_possible:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL scalar32_capture
    RET C
    CALL version39_is_object
    RET C
    OR A
    JR NZ,version39_compare_values
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL scalar32_capture
    RET C
    CALL version39_is_object
    RET C
    OR A
    RET Z
version39_compare_values:
    LD HL,0
    LD (VR39_LEFT),HL
    LD (VR39_LEFT+2),HL
    LD (VR39_RIGHT),HL
    LD (VR39_RIGHT+2),HL
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL version39_parse
    RET C
    LD (VR39_LEFT),HL
    LD (VR39_LEFT+2),DE
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL version39_parse
    JR C,version39_compare_values_fail
    LD (VR39_RIGHT),HL
    LD (VR39_RIGHT+2),DE
    CALL version39_compare
    RET C
    LD A,1
    OR A
    RET
version39_compare_values_fail:
    PUSH AF
    CALL version39_compare_clear
    POP AF
    RET
version39_arithmetic_error:
    LD HL,0
    LD (VR39_OUTPUT),HL
    LD (VR39_OUTPUT+2),HL
    LD (VR39_TEMP),HL
    LD (VR39_TEMP+2),HL
    LD HL,version39_arithmetic_text
    LD DE,S32_BYTES
    LD BC,24
    LDIR
    LD HL,24
    LD (S32_LOCAL_LENGTH),HL
    CALL version39_append_local
    JP C,version39_message_failed
    LD HL,version39_arithmetic_text+24
    LD DE,S32_BYTES
    LD BC,19
    LDIR
    LD HL,19
    LD (S32_LOCAL_LENGTH),HL
    CALL version39_append_local
    JP C,version39_message_failed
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
version39_arithmetic_text:
    DB "operation not supported with version object"
