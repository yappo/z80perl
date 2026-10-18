; UNIVERSAL native CVs share the ordinary GV/GP/RV ownership model.
; CV flag bit 6 marks Z80 entry dispatch, aux20 is a small native ordinal.
; Such a CV has no unit, captures, entry OP or seed pad.
UN34_TABLE EQU 0xCE40
UN34_NAME EQU 0xCE44
UN34_CV EQU 0xCE48
UN34_RV EQU 0xCE4C
UN34_KIND EQU 0xCE50
UN34_PTR EQU 0xCE52
UN34_ERROR EQU 0xCE54
UN34_ARGS EQU 0xCE58
UN34_INVOCANT EQU 0xCE5C
UN34_ARG EQU 0xCE60
UN34_RESULT EQU 0xCE64
UN34_NUMBER EQU 0xCE68
UN34_COUNT EQU 0xCE6C
UN34_NATIVE EQU 0xCE70
UN34_VERSION EQU 0xCE74
UN34_REQUIRED EQU 0xCE78
UN34_DECIMAL EQU 0xCE7C
UN34_DIGIT EQU 0xCE7E
UN34_WANT EQU 0xCE80
UN34_GOTO EQU 0xCE81
UN34_FLOOR EQU 0xCE84
UN34_STAGE EQU 0xCE88

universal34_install:
    LD (UN34_TABLE),HL
    LD (UN34_TABLE+2),DE
    LD HL,universal34_names
    LD (UN34_PTR),HL
    LD A,1
    LD (UN34_KIND),A
universal34_install_loop:
    LD HL,(UN34_PTR)
    LD C,(HL)
    INC HL
    LD B,0
    LD A,C
    OR A
    JR Z,universal34_install_done
    LD DE,S32_BYTES
    PUSH BC
    LDIR
    LD (UN34_PTR),HL
    POP HL
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    JP C,universal34_install_error
    LD (UN34_NAME),HL
    LD (UN34_NAME+2),DE
    CALL sv32_new
    JP C,universal34_install_error
    LD (UN34_CV),HL
    LD (UN34_CV+2),DE
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_CV
    INC HL
    SET 6,(HL)
    LD DE,19
    ADD HL,DE
    LD A,(UN34_KIND)
    LD (HL),A
    LD HL,(UN34_CV)
    LD DE,(UN34_CV+2)
    CALL sv32_make_rv
    JP C,universal34_install_error
    LD (UN34_RV),HL
    LD (UN34_RV+2),DE
    LD (H32_VALUE),HL
    LD (H32_VALUE+2),DE
    LD HL,(UN34_NAME)
    LD DE,(UN34_NAME+2)
    CALL sv32_view
    CALL NC,sv32_payload_id
    JP C,universal34_install_error
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD HL,(UN34_TABLE)
    LD DE,(UN34_TABLE+2)
    CALL hv32_set
    JP C,universal34_install_error
    CALL universal34_install_clear
    RET C
    LD A,(UN34_KIND)
    INC A
    LD (UN34_KIND),A
    JP universal34_install_loop
universal34_install_done:
    LD HL,(UN34_TABLE)
    LD DE,(UN34_TABLE+2)
    XOR A
    RET
universal34_install_clear:
    LD HL,UN34_NAME
    CALL sv32_clear_owner
    RET C
    LD HL,UN34_RV
    CALL sv32_clear_owner
    RET C
    LD HL,UN34_CV
    JP sv32_clear_owner
universal34_install_error:
    LD (UN34_ERROR),A
    CALL universal34_install_clear
    LD HL,(UN34_TABLE)
    LD DE,(UN34_TABLE+2)
    CALL sv32_release
    LD A,(UN34_ERROR)
    SCF
    RET
universal34_names:
    DB 14,"UNIVERSAL::isa",14,"UNIVERSAL::can",18,"UNIVERSAL::VERSION",15,"UNIVERSAL::DOES",15,"Regexp::DESTROY",0

; Native dispatch happens after run32_call_value has retained the CV in LEFT.
; The standard argument pack preserves lvalue aliases and &sub's shared @_.
universal34_call:
    CALL mro34_init
    LD DE,20
    ADD HL,DE
    LD A,(HL)
    LD (UN34_NATIVE),A
    CALL call32_context
    RET C
    LD (UN34_WANT),A
    XOR A
    LD (UN34_GOTO),A
    LD (UN35_RETURN),A
    LD HL,X32_LIST_BEGIN
    LD DE,X32_PACK_BEGIN
    LD BC,8
    LDIR
    LD HL,X32_MARK_INDEX
    LD DE,X32_CALL_MARK_COUNT
    LD BC,4
    LDIR
    CALL call32_pack_arguments
    RET C
    LD A,(X32_OP)
    CP 129
    JR NZ,universal34_tail_ready
    CALL universal34_tail
    RET C
universal34_tail_ready:
    LD HL,X32_RIGHT
    LD DE,UN34_ARGS
    LD BC,4
    LDIR
    LD HL,(UN34_ARGS)
    LD DE,(UN34_ARGS+2)
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,av32_length
    RET C
    LD (UN34_COUNT),HL
    LD (UN34_COUNT+2),DE
    LD A,(UN34_NATIVE)
    CP 5
    JP Z,universal34_undef
    CP 3
    JR Z,universal34_version_count
    LD A,D
    OR E
    OR H
    JP NZ,universal34_arguments
    LD A,L
    CP 2
    JP NZ,universal34_arguments
    JR universal34_read_args
universal34_version_count:
    LD A,D
    OR E
    OR H
    OR L
    JP Z,universal34_arguments
    LD A,D
    OR E
    OR H
    JR NZ,universal34_version_many
    LD A,L
    CP 1
    JR Z,universal34_read_args
universal34_version_many:
    LD HL,2
    LD (UN34_COUNT),HL
universal34_read_args:
    LD HL,0
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),HL
    LD HL,(UN34_ARGS)
    LD DE,(UN34_ARGS+2)
    CALL av32_get
    RET C
    LD (UN34_INVOCANT),HL
    LD (UN34_INVOCANT+2),DE
    LD HL,1
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    LD HL,(UN34_ARGS)
    LD DE,(UN34_ARGS+2)
    CALL av32_get
    RET C
    LD (UN34_ARG),HL
    LD (UN34_ARG+2),DE
    LD A,(UN34_NATIVE)
    CP 3
    JP Z,universal34_version
    CP 4
    JP Z,does35_start
    LD HL,(UN34_INVOCANT)
    LD DE,(UN34_INVOCANT+2)
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    OR A
    JP Z,universal34_undef
    CP V32_PV
    JR NZ,universal34_invocant_nonempty
    LD HL,(S32_CACHE+16)
    LD DE,(S32_CACHE+18)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,universal34_undef
universal34_invocant_nonempty:
    CALL universal34_class
    JP C,universal34_failed
    LD A,(UN34_NATIVE)
    CP 2
    JP Z,universal34_can
    JP universal34_isa
; Borrowed invocant -> owned CLASS. Unblessed references have no class.
universal34_class:
    LD HL,(UN34_INVOCANT)
    LD DE,(UN34_INVOCANT+2)
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_RV
    JR Z,universal34_reference_class
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL scalar32_key
    RET C
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    CALL mro34_class_name
    RET C
    LD (MR34_CLASS),HL
    LD (MR34_CLASS+2),DE
    LD HL,MR34_PART
    JP sv32_clear_owner
universal34_reference_class:
    CALL object32_captured_class
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL sv32_make_pv
    RET C
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    CALL mro34_class_name
    RET C
    LD (MR34_CLASS),HL
    LD (MR34_CLASS+2),DE
    LD HL,MR34_PART
    JP sv32_clear_owner
universal34_can:
    LD HL,(MR34_CLASS)
    LD DE,(MR34_CLASS+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,universal34_undef
    LD HL,(UN34_ARG)
    LD DE,(UN34_ARG+2)
    CALL scalar32_key
    JP C,universal34_failed
    LD (MR34_METHOD),HL
    LD (MR34_METHOD+2),DE
    CALL mro34_resolve
    JP C,universal34_failed
    LD A,H
    OR L
    OR D
    OR E
    JP Z,universal34_undef
    CALL sv32_clone
    JP C,universal34_failed
    JP universal34_result
universal34_isa:
    XOR A
    LD (UN34_STAGE),A
    ; Native referent types match even for blessed references.
    LD HL,(UN34_ARG)
    LD DE,(UN34_ARG+2)
    CALL scalar32_key
    JP C,universal34_failed
    LD (MR34_METHOD),HL
    LD (MR34_METHOD+2),DE
    LD HL,(UN34_INVOCANT)
    LD DE,(UN34_INVOCANT+2)
    CALL scalar32_capture
    JP C,universal34_failed
    LD A,(S32_CACHE)
    CP V32_IV
    JP Z,universal34_undef
    CP V32_RV
    JR NZ,universal34_isa_class
    CALL universal34_type_name
    JP C,universal34_failed
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    CALL universal34_equal
    JP C,universal34_failed
    OR A
    JP NZ,universal34_true
    LD HL,MR34_PART
    CALL sv32_clear_owner
    JP C,universal34_failed
universal34_isa_class:
    LD HL,(MR34_CLASS)
    LD DE,(MR34_CLASS+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,universal34_false
    LD HL,(MR34_METHOD)
    LD DE,(MR34_METHOD+2)
    CALL mro34_class_name
    JP C,universal34_failed
    PUSH DE
    PUSH HL
    LD HL,MR34_METHOD
    CALL sv32_clear_owner
    POP HL
    POP DE
    JP C,universal34_failed
    LD (MR34_METHOD),HL
    LD (MR34_METHOD+2),DE
    CALL mro34_class_exists
    JP C,universal34_failed
    LD A,H
    OR L
    OR D
    OR E
    JP Z,universal34_isa_universal
    CALL mro34_build
    JP C,universal34_failed
    LD HL,0
    LD (MR34_INDEX),HL
    LD (MR34_INDEX+2),HL
universal34_isa_loop:
    LD HL,(MR34_ORDER)
    LD DE,(MR34_ORDER+2)
    CALL av32_length
    JP C,universal34_failed
    LD BC,(MR34_INDEX)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(MR34_INDEX+2)
    SBC HL,BC
    OR E
    OR D
    OR H
    OR L
    JR Z,universal34_isa_universal
    LD HL,MR34_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(MR34_ORDER)
    LD DE,(MR34_ORDER+2)
    CALL av32_get
    JP C,universal34_failed
    CALL universal34_equal
    JP C,universal34_failed
    OR A
    JP NZ,universal34_true
    LD HL,MR34_INDEX
    CALL source32_increment
    JP C,universal34_failed
    JR universal34_isa_loop
universal34_isa_universal:
    LD A,(UN34_STAGE)
    OR A
    JP NZ,universal34_false
    INC A
    LD (UN34_STAGE),A
    CALL mro34_universal_order
    JP C,universal34_failed
    LD HL,0
    LD (MR34_INDEX),HL
    LD (MR34_INDEX+2),HL
    JP universal34_isa_loop
; Compare a borrowed PV to METHOD via the existing byte comparison.
universal34_equal:
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,X32_STRING_LEFT
    LD BC,12
    LDIR
    LD HL,(MR34_METHOD)
    LD DE,(MR34_METHOD+2)
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,X32_STRING_RIGHT
    LD BC,12
    LDIR
    CALL run32_string_length_order
    OR A
    JR NZ,universal34_not_equal
    LD HL,X32_STRING_LEFT
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD DE,BF_SRC_POS
    LD BC,4
    LDIR
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    LD HL,X32_STRING_RIGHT
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD DE,BF_DST_POS
    LD BC,4
    LDIR
    CALL buf_compare
    RET C
    OR A
    JR NZ,universal34_not_equal
    LD A,1
    OR A
    RET
universal34_not_equal:
    XOR A
    RET
universal34_type_name:
    LD HL,(S32_CACHE+8)
    LD DE,(S32_CACHE+10)
    CALL sv32_view
    RET C
    LD A,(HL)
    LD HL,universal34_scalar
    CP V32_REGEX
    JR NZ,universal34_type_regular
    LD HL,universal36_regexp
    JR universal34_type_selected
universal34_type_regular:
    CP V32_CV
    JR Z,universal34_type_code
    CP V32_AV
    JR Z,universal34_type_array
    CP V32_HV
    JR Z,universal34_type_hash
    CP V32_RV
    JR Z,universal34_type_ref
    CP V32_GV
    JR Z,universal34_type_glob
    CP V32_SUBSTR
    JR NZ,universal34_type_selected
    LD HL,universal34_lvalue
    JR universal34_type_selected
universal34_type_code:
    LD HL,universal34_code
    JR universal34_type_selected
universal34_type_array:
    LD HL,universal34_array
    JR universal34_type_selected
universal34_type_hash:
    LD HL,universal34_hash
    JR universal34_type_selected
universal34_type_ref:
    LD HL,universal34_ref
    JR universal34_type_selected
universal34_type_glob:
    LD HL,universal34_glob
universal34_type_selected:
    LD DE,S32_BYTES
    LD BC,0
universal34_type_copy:
    LD A,(HL)
    CP 40
    JR Z,universal34_type_ready
    LD (DE),A
    INC HL
    INC DE
    INC BC
    JR universal34_type_copy
universal34_type_ready:
    LD (S32_LOCAL_LENGTH),BC
    JP scalar32_local_pv
universal34_true:
    LD BC,1
    LD A,128
    JR universal34_boolean
universal34_false:
    LD BC,0
    LD A,129
universal34_boolean:
    PUSH AF
    CALL sv32_make_iv
    POP BC
    JP C,universal34_failed
    PUSH DE
    PUSH HL
    PUSH BC
    CALL sv32_view
    POP BC
    INC HL
    LD (HL),B
    POP HL
    POP DE
    JP universal34_result
universal34_undef:
    CALL sv32_new
    JP C,universal34_failed
universal34_result:
    CALL does35_native_result
    JP C,universal34_failed
    CALL mro34_clear
    JP C,universal34_failed
    LD A,(UN34_GOTO)
    OR A
    JR NZ,universal34_push_result
    LD HL,X32_CALL_BEGIN
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    JP C,universal34_failed
    LD HL,X32_CALL_MARK_COUNT
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(X32_MARKS)
    LD DE,(X32_MARKS+2)
    CALL vec_resize
    JP C,universal34_failed
universal34_push_result:
    LD A,(UN34_NATIVE)
    CP 5
    JR NZ,universal36_have_result
    LD A,(UN34_WANT)
    CP 2
    JR NZ,universal36_have_result
    LD HL,UN34_RESULT
    JP sv32_clear_owner
universal36_have_result:
    LD HL,(UN34_RESULT)
    LD DE,(UN34_RESULT+2)
    LD BC,0
    LD (UN34_RESULT),BC
    LD (UN34_RESULT+2),BC
    LD A,(UN34_WANT)
    OR A
    JP NZ,run32_push_owned
    CALL sv32_release
    RET C
    LD HL,0
    LD DE,0
    JP run32_push_borrowed
universal34_failed:
    LD (UN34_ERROR),A
    CALL mro34_clear
    LD HL,UN34_RESULT
    CALL sv32_clear_owner
    LD A,(UN34_ERROR)
    SCF
    RET
universal34_arguments:
    LD HL,0
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    JP C,universal34_failed
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    LD A,(UN34_NATIVE)
    LD HL,universal34_isa_usage
    LD BC,universal34_isa_usage_end-universal34_isa_usage
    CP 1
    JR Z,universal34_usage
    LD HL,universal34_can_usage
    LD BC,universal34_can_usage_end-universal34_can_usage
    CP 2
    JR Z,universal34_usage
    LD HL,universal35_does_usage
    LD BC,universal35_does_usage_end-universal35_does_usage
    CP 4
    JR Z,universal34_usage
    LD HL,universal34_version_usage
    LD BC,universal34_version_usage_end-universal34_version_usage
universal34_usage:
    CALL universal34_message_append
    JP C,universal34_failed
    JP universal34_message_error
universal34_isa_usage:
    DB "Usage: UNIVERSAL::isa(reference, kind)"
universal34_isa_usage_end:
universal34_can_usage:
    DB "Usage: UNIVERSAL::can(object-ref, method)"
universal34_can_usage_end:
universal34_version_usage:
    DB "Usage: UNIVERSAL::VERSION(sv, ...)"
universal34_version_usage_end:
universal34_version:
    CALL universal34_class
    JP C,universal34_failed
    LD HL,MR34_CLASS
    LD DE,MR34_CURRENT
    LD BC,4
    LDIR
    LD HL,universal34_version_name
    LD DE,S32_BYTES
    LD BC,7
    LDIR
    LD HL,7
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    JP C,universal34_failed
    LD (MR34_KEY),HL
    LD (MR34_KEY+2),DE
    CALL mro34_key_join
    JP C,universal34_failed
    LD A,36
    CALL mro34_sigil_key
    JP C,universal34_failed
    CALL mro34_lookup_key
    JP C,universal34_failed
    LD (UN34_VERSION),HL
    LD (UN34_VERSION+2),DE
    CALL scalar32_capture
    JP C,universal34_failed
    LD A,(S32_CACHE)
    OR A
    JR Z,universal34_no_version
    LD HL,(UN34_VERSION)
    LD DE,(UN34_VERSION+2)
    CALL universal34_integer_version
    JP C,universal34_failed
    LD (UN34_NUMBER),HL
    LD A,(UN34_COUNT)
    CP 1
    JR Z,universal34_version_ok
    LD HL,(UN34_ARG)
    LD DE,(UN34_ARG+2)
    CALL universal34_integer_version
    JP C,universal34_failed
    LD (UN34_REQUIRED),HL
    LD DE,(UN34_NUMBER)
    EX DE,HL
    OR A
    SBC HL,DE
    JR C,universal34_version_low
universal34_version_ok:
    LD HL,(UN34_VERSION)
    LD DE,(UN34_VERSION+2)
    CALL sv32_clone
    JP C,universal34_failed
    JP universal34_result
universal34_no_version:
    LD A,(UN34_COUNT)
    CP 1
    JP Z,universal34_undef
    CALL mro34_class_exists
    JP C,universal34_failed
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,universal34_version_undefined
    CALL universal34_error_start
    JP C,universal34_failed
    LD HL,universal34_version_absent_text
    LD BC,58
    CALL universal34_message_append
    JP C,universal34_failed
    JP universal34_message_error
universal34_version_undefined:
    CALL universal34_error_start
    JP C,universal34_failed
    LD HL,universal34_no_version_prefix
    LD BC,18
    CALL universal34_message_append
    JP C,universal34_failed
    LD HL,(MR34_CLASS)
    LD DE,(MR34_CLASS+2)
    CALL universal34_message_value
    JP C,universal34_failed
    LD HL,universal34_no_version_suffix
    LD BC,31
    CALL universal34_message_append
    JP C,universal34_failed
    JP universal34_message_error
universal34_version_low:
    CALL universal34_error_start
    JP C,universal34_failed
    LD HL,universal34_version_text
    LD BC,9
    CALL universal34_message_append
    JP C,universal34_failed
    LD HL,(UN34_ARG)
    LD DE,(UN34_ARG+2)
    CALL universal34_message_value
    JP C,universal34_failed
    LD HL,universal34_version_low_text
    LD BC,32
    CALL universal34_message_append
    JP C,universal34_failed
    LD HL,(UN34_VERSION)
    LD DE,(UN34_VERSION+2)
    CALL universal34_message_value
    JP C,universal34_failed
    JP universal34_message_error
; Version conversion is explicit here only. Decimal fractions and version
; objects remain M39 work; no general string-to-number coercion is added.
universal34_integer_version:
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_IV
    JR Z,universal34_integer_iv
    CP V32_PV
    JP NZ,universal34_version_unsupported
    LD HL,(S32_CACHE+18)
    LD A,H
    OR L
    JP NZ,universal34_version_unsupported
    LD HL,(S32_CACHE+16)
    LD A,H
    OR A
    JP NZ,universal34_version_unsupported
    LD A,L
    OR A
    JP Z,universal34_version_unsupported
    CP 6
    JP NC,universal34_version_unsupported
    LD (UN34_DIGIT+1),A
    LD HL,S32_CACHE+8
    LD DE,G32_RANGE
    LD BC,12
    LDIR
    LD HL,0
    LD (UN34_DECIMAL),HL
universal34_integer_digit:
    CALL glob32_read_byte
    RET C
    SUB 48
    JP C,universal34_version_unsupported
    CP 10
    JP NC,universal34_version_unsupported
    LD (UN34_DIGIT),A
    LD HL,(UN34_DECIMAL)
    ADD HL,HL
    JP C,universal34_version_unsupported
    LD D,H
    LD E,L
    ADD HL,HL
    JP C,universal34_version_unsupported
    ADD HL,HL
    JP C,universal34_version_unsupported
    ADD HL,DE
    JP C,universal34_version_unsupported
    LD A,(UN34_DIGIT)
    LD E,A
    LD D,0
    ADD HL,DE
    JP C,universal34_version_unsupported
    BIT 7,H
    JP NZ,universal34_version_unsupported
    LD (UN34_DECIMAL),HL
    LD A,(UN34_DIGIT+1)
    DEC A
    LD (UN34_DIGIT+1),A
    JR NZ,universal34_integer_digit
    OR A
    RET
universal34_integer_iv:
    LD HL,(S32_CACHE+8)
    BIT 7,H
    RET Z
universal34_version_unsupported:
    LD A,MM_E_UNSUPPORTED
    SCF
    RET
universal34_error_start:
    LD HL,(MR34_CLASS)
    LD DE,(MR34_CLASS+2)
    CALL sv32_clone
    RET C
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    RET
universal34_message_value:
    CALL scalar32_string
    RET C
    LD (MR34_KEY),HL
    LD (MR34_KEY+2),DE
    JP universal34_message_join
universal34_message_number:
    CALL sv32_make_iv
    RET C
    LD (MR34_TEMP),HL
    LD (MR34_TEMP+2),DE
    CALL scalar32_string
    RET C
    LD (MR34_KEY),HL
    LD (MR34_KEY+2),DE
    LD HL,MR34_TEMP
    CALL sv32_clear_owner
    RET C
    JP universal34_message_join
universal34_message_append:
    ; Texts here are at most 64 B, so build a buffer through the existing
    ; fixed text helper, which is not limited to S32_BYTES' 24-byte storage.
    LD (S32_LOCAL_LENGTH),BC
    ; Use a managed buffer and copy ROM bytes through its mapped page.
    PUSH HL
    LD H,B
    LD L,C
    LD DE,0
    CALL buf_new
    POP BC
    RET C
    LD (MR34_FOUND),HL
    LD (MR34_FOUND+2),DE
    PUSH BC
    CALL sv32_make_pv
    POP BC
    JR NC,universal34_message_pv
    PUSH AF
    LD HL,(MR34_FOUND)
    LD DE,(MR34_FOUND+2)
    CALL buf_release
    POP AF
    RET
universal34_message_pv:
    LD (MR34_KEY),HL
    LD (MR34_KEY+2),DE
    PUSH BC
    LD HL,(MR34_FOUND)
    LD DE,(MR34_FOUND+2)
    CALL buf_release
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    LD HL,(MR34_FOUND)
    LD DE,(MR34_FOUND+2)
    CALL buf_page
    POP BC
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    EX DE,HL
    LD H,B
    LD L,C
    LD BC,(S32_LOCAL_LENGTH)
    LDIR
universal34_message_join:
    LD HL,MR34_KEY
    LD DE,P32_OTHER
    LD BC,4
    LDIR
    LD HL,(MR34_PART)
    LD DE,(MR34_PART+2)
    CALL pv32_concat
    RET C
    PUSH DE
    PUSH HL
    LD HL,MR34_PART
    CALL sv32_clear_owner
    LD HL,MR34_KEY
    CALL NC,sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    RET
universal34_message_error:
    LD HL,(MR34_PART)
    LD DE,(MR34_PART+2)
    CALL sv32_view
    CALL NC,sv32_payload_id
    CALL NC,symbolref32_error_buffer
    CP MM_E_UNDEFINED_SUB
    JP NZ,universal34_failed
    LD A,47
    JP universal34_failed
universal34_version_name:
    DB "VERSION"
universal34_version_text:
    DB " version "
universal34_version_low_text:
    DB " required--this is only version "
universal34_version_absent_text:
    DB " defines neither package nor VERSION--version check failed"


universal34_universal_text:
    DB "UNIVERSAL"

universal34_scalar:
    DB "SCALAR("
universal34_code:
    DB "CODE("
universal34_array:
    DB "ARRAY("
universal34_hash:
    DB "HASH("
universal34_ref:
    DB "REF("
universal34_glob:
    DB "GLOB("
universal34_lvalue:
    DB "LVALUE("

; A native tail call removes the current sub before executing the builtin.
; RIGHT owns the outgoing @_ while local/pad state is restored.
universal34_tail:
    LD A,1
    LD (UN34_GOTO),A
    LD HL,X32_FLOOR
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
universal34_tail_frame:
    CALL call32_top
    RET C
    LD A,(VC_ITEM+60)
    CP 6
    JR NZ,universal34_tail_sub
    CALL call32_restore
    RET C
    JR universal34_tail_frame
universal34_tail_sub:
    LD A,(VC_ITEM+35)
    LD (UN35_RETURN),A
    LD A,(VC_ITEM+61)
    LD (UN34_WANT),A
    CALL loop32_return_loops
    RET C
    JP call32_restore

universal34_no_version_prefix:
    DB " does not define $"
universal34_no_version_suffix:
    DB "::VERSION--version check failed"

universal35_does_usage:
    DB "Usage: invocant->DOES(kind)"
universal35_does_usage_end:

universal36_regexp:
    DB "Regexp(",0
