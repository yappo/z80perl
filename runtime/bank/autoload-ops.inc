; M35 lookup scratch. No owner survives dispatch into user Perl code.
AL35_CLASS EQU 0xCF60
AL35_METHOD EQU 0xCF64
AL35_NAME EQU 0xCF68
AL35_FOUND EQU 0xCF6C
AL35_CV EQU 0xCF70
AL35_MODE EQU 0xCF74
AL35_SKIP EQU 0xCF75
AL35_ERROR EQU 0xCF76

; Ordinary method lookup first, including import's normal missing handling.
autoload35_method:
    LD A,1
autoload35_method_mode:
    PUSH AF
    CALL autoload49_init
    POP AF
    LD (AL35_MODE),A
    LD HL,(OB32_NAME)
    LD DE,(OB32_NAME+2)
    CALL sv32_retain
    RET C
    LD (MR34_CLASS),HL
    LD (MR34_CLASS+2),DE
    LD HL,(OB32_TEXT)
    LD DE,(OB32_TEXT+2)
    CALL sv32_retain
    JP C,autoload35_failed
    LD (MR34_METHOD),HL
    LD (MR34_METHOD+2),DE
    CALL mro34_resolve
    JP C,autoload35_failed
    CALL autoload35_body
    JP C,autoload35_failed
    LD A,H
    OR L
    OR D
    OR E
    JR Z,autoload35_method_missing
    LD (AL35_FOUND),HL
    LD (AL35_FOUND+2),DE
    JP autoload35_dispatch

autoload35_method_missing:
    CALL mro34_clear
    RET C
    LD HL,OB32_NAME
    LD DE,MR34_CLASS
    LD BC,4
    LDIR
    LD HL,OB32_TEXT
    LD DE,MR34_METHOD
    LD BC,4
    LDIR
    LD HL,0
    LD (OB32_NAME),HL
    LD (OB32_NAME+2),HL
    LD (OB32_TEXT),HL
    LD (OB32_TEXT+2),HL
    JR autoload35_prepare

; A static missing call still has a borrowed function metadata record.
autoload35_named:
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
    JP autoload35_function

; Symbolic calls and stub CVs have populated the canonical diagnostic name.
autoload35_function:
    CALL autoload49_init
    CALL object32_main
    RET C
    LD (MR34_CLASS),HL
    LD (MR34_CLASS+2),DE
    LD HL,(X32_CODE_ERROR_NAME)
    LD DE,(X32_CODE_ERROR_NAME+2)
    CALL sv32_retain
    JP C,autoload35_failed
    LD (MR34_METHOD),HL
    LD (MR34_METHOD+2),DE
    XOR A
    LD (AL35_MODE),A

autoload35_prepare:
    CALL mro34_prepare
    JP C,autoload35_failed
    LD A,(MR34_SKIP)
    LD (AL35_SKIP),A
    LD HL,(MR34_CLASS)
    LD DE,(MR34_CLASS+2)
    CALL sv32_retain
    JP C,autoload35_failed
    LD (AL35_CLASS),HL
    LD (AL35_CLASS+2),DE
    LD HL,(MR34_METHOD)
    LD DE,(MR34_METHOD+2)
    CALL sv32_retain
    JP C,autoload35_failed
    LD (AL35_METHOD),HL
    LD (AL35_METHOD+2),DE
    ; Keep the requested name before replacing METHOD with AUTOLOAD.
    CALL autoload35_fullname
    JP C,autoload35_failed
    LD HL,(MR34_PART)
    LD DE,(MR34_PART+2)
    LD (AL35_NAME),HL
    LD (AL35_NAME+2),DE
    LD HL,0
    LD (MR34_PART),HL
    LD (MR34_PART+2),HL
    LD HL,MR34_METHOD
    CALL sv32_clear_owner
    JP C,autoload35_failed
    LD HL,autoload35_text
    LD DE,S32_BYTES
    LD BC,8
    LDIR
    LD HL,8
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    JP C,autoload35_failed
    LD (MR34_METHOD),HL
    LD (MR34_METHOD+2),DE
    LD (P32_OTHER),HL
    LD (P32_OTHER+2),DE
    LD HL,(AL35_METHOD)
    LD DE,(AL35_METHOD+2)
    CALL autoload35_equal
    JP C,autoload35_failed
    OR A
    JP Z,autoload35_absent
    CALL mro34_resolve_prepared
    JP C,autoload35_failed
    CALL autoload35_body
    JP C,autoload35_failed
    LD (AL35_FOUND),HL
    LD (AL35_FOUND+2),DE
    LD A,H
    OR L
    OR D
    OR E
    JP Z,autoload35_absent
    LD A,(AL35_MODE)
    OR A
    JR NZ,autoload35_bind
    LD HL,MR34_CURRENT
    LD DE,P32_OTHER
    LD BC,4
    LDIR
    LD HL,(AL35_CLASS)
    LD DE,(AL35_CLASS+2)
    CALL autoload35_equal
    JP C,autoload35_failed
    OR A
    JP NZ,autoload35_inherited_error

autoload35_bind:
    ; The definition package belongs to the CV, even after GV aliasing.
    LD HL,(AL35_FOUND)
    LD DE,(AL35_FOUND+2)
    CALL globwarn32_cv
    CALL NC,cv32_follow
    CALL NC,sv32_view
    JP C,autoload35_failed
    INC HL
    BIT 6,(HL)
    DEC HL
    JR NZ,autoload35_native_package
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    CALL function32_read
    JP C,autoload35_failed
    LD HL,(FN32_CACHE+48)
    LD DE,(FN32_CACHE+50)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,autoload35_main_package
    CALL sv32_retain
    JR autoload35_package_ready

autoload35_native_package:
    LD HL,autoload35_universal
    LD DE,S32_BYTES
    LD BC,9
    LDIR
    LD HL,9
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    JR autoload35_package_ready

autoload35_main_package:
    CALL object32_main

autoload35_package_ready:
    JP C,autoload35_failed
    PUSH DE
    PUSH HL
    CALL mro34_clear
    POP HL
    POP DE
    JP C,autoload35_failed
    LD (MR34_CLASS),HL
    LD (MR34_CLASS+2),DE
    LD (MR34_CURRENT),HL
    LD (MR34_CURRENT+2),DE
    LD HL,autoload35_text
    LD DE,S32_BYTES
    LD BC,8
    LDIR
    LD HL,S32_BYTES
    LD BC,8
    CALL mro34_key_text
    JP C,autoload35_failed
    LD BC,0
    LD (NS32_PREFIX),BC
    LD (NS32_PREFIX+2),BC
    LD A,36
    LD B,1
    CALL symbolref32_lookup
    JP C,autoload35_failed
    PUSH DE
    PUSH HL
    LD HL,AL35_NAME
    LD DE,V32_SOURCE_ID
    LD BC,4
    LDIR
    POP HL
    POP DE
    CALL sv32_assign
    JP C,autoload35_failed

autoload35_dispatch:
    CALL autoload35_clear
    RET C
    LD HL,(AL35_FOUND)
    LD DE,(AL35_FOUND+2)
    CALL run32_call_value
    RET C
    LD A,1
    OR A
    RET

; Borrowed CODE RV -> same RV if it has a body, otherwise zero.
autoload35_body:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    PUSH DE
    PUSH HL
    CALL globwarn32_cv
    CALL NC,cv32_follow
    CALL NC,sv32_view
    JR C,autoload35_body_error
    INC HL
    LD A,(HL)
    AND 96
    JR Z,autoload35_body_yes
    AND 64
    JR NZ,autoload35_body_yes
    POP HL
    POP DE
    LD HL,0
    LD DE,0
    XOR A
    RET

autoload35_body_yes:
    POP HL
    POP DE
    OR A
    RET

autoload35_body_error:
    POP HL
    POP DE
    RET

; Construct the full visible name without removing main::.
autoload35_fullname:
    LD HL,MR34_PART
    CALL sv32_clear_owner
    RET C
    LD HL,(AL35_CLASS)
    LD DE,(AL35_CLASS+2)
    CALL sv32_retain
    RET C
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    LD A,(AL35_SKIP)
    OR A
    JR Z,autoload35_fullname_separator
    LD HL,autoload35_super
    LD BC,7
    CALL universal34_message_append
    RET C

autoload35_fullname_separator:
    LD HL,autoload35_separator
    LD BC,2
    CALL universal34_message_append
    RET C
    LD HL,(AL35_METHOD)
    LD DE,(AL35_METHOD+2)
    JP universal34_message_value

autoload35_absent:
    LD A,(AL35_MODE)
    CP 2
    JR NZ,autoload35_regular_absent
    CALL autoload35_clear
    RET C
    XOR A
    RET
autoload35_regular_absent:
    OR A
    JR NZ,autoload35_missing_method
    CALL autoload35_clear
    RET C
    JP named32_undefined

autoload35_missing_method:
    LD A,(X32_OP+3)
    AND 1
    JR Z,autoload35_method_diagnostic
    CALL autoload35_clear
    RET C
    JP module32_missing_import

autoload35_method_diagnostic:
    CALL mro34_clear
    RET C
    LD HL,(AL35_CLASS)
    LD DE,(AL35_CLASS+2)
    CALL sv32_retain
    JP C,autoload35_failed
    LD (MR34_CLASS),HL
    LD (MR34_CLASS+2),DE
    CALL mro34_class_exists
    JP C,autoload35_failed
    LD A,H
    OR L
    OR D
    OR E
    LD (AL35_SKIP),A
    CALL autoload35_message_start
    JP C,autoload35_failed
    LD HL,autoload35_missing_prefix
    LD BC,autoload35_missing_prefix_end-autoload35_missing_prefix
    CALL universal34_message_append
    JP C,autoload35_failed
    LD HL,(AL35_METHOD)
    LD DE,(AL35_METHOD+2)
    CALL universal34_message_value
    JP C,autoload35_failed
    LD HL,autoload35_missing_middle
    LD BC,autoload35_missing_middle_end-autoload35_missing_middle
    CALL universal34_message_append
    JP C,autoload35_failed
    LD HL,(AL35_CLASS)
    LD DE,(AL35_CLASS+2)
    CALL universal34_message_value
    JP C,autoload35_failed
    LD HL,autoload35_quote
    LD BC,1
    CALL universal34_message_append
    JP C,autoload35_failed
    LD A,(AL35_SKIP)
    OR A
    JP NZ,autoload35_message_finish
    LD HL,autoload35_missing_hint
    LD BC,autoload35_missing_hint_end-autoload35_missing_hint
    CALL universal34_message_append
    JP C,autoload35_failed
    LD HL,(AL35_CLASS)
    LD DE,(AL35_CLASS+2)
    CALL universal34_message_value
    JP C,autoload35_failed
    LD HL,autoload35_missing_end
    LD BC,3
    CALL universal34_message_append
    JP C,autoload35_failed
    JP autoload35_message_finish

autoload35_inherited_error:
    CALL autoload35_message_start
    JP C,autoload35_failed
    LD HL,autoload35_inherited_prefix
    LD BC,autoload35_inherited_prefix_end-autoload35_inherited_prefix
    CALL universal34_message_append
    JP C,autoload35_failed
    LD HL,(AL35_NAME)
    LD DE,(AL35_NAME+2)
    CALL universal34_message_value
    JP C,autoload35_failed
    LD HL,autoload35_inherited_suffix
    LD BC,autoload35_inherited_suffix_end-autoload35_inherited_suffix
    CALL universal34_message_append
    JP C,autoload35_failed
autoload35_message_finish:
    LD HL,(MR34_PART)
    LD DE,(MR34_PART+2)
    CALL sv32_view
    CALL NC,sv32_payload_id
    CALL NC,symbolref32_error_buffer
    CP MM_E_UNDEFINED_SUB
    JP NZ,autoload35_failed
    LD A,47
    JP autoload35_failed

autoload35_failed:
    LD (AL35_ERROR),A
    CALL autoload35_clear
    LD A,(AL35_ERROR)
    SCF
    RET

autoload35_clear:
    CALL mro34_clear
    RET C
    LD HL,AL35_CLASS
    CALL sv32_clear_owner
    RET C
    LD HL,AL35_METHOD
    CALL sv32_clear_owner
    RET C
    LD HL,AL35_NAME
    CALL sv32_clear_owner
    RET C
    LD HL,OB32_NAME
    CALL sv32_clear_owner
    RET C
    LD HL,OB32_TEXT
    JP sv32_clear_owner

; File operations reuse CF00..CF7F synchronously. Neither MRO nor AUTOLOAD
; fields contain owners at a fresh lookup entry.
autoload49_init:
    CALL mro34_init
    PUSH HL
    LD HL,AL35_CLASS
    LD DE,AL35_CLASS+1
    LD BC,23
    LD (HL),0
    LDIR
    POP HL
    RET

autoload35_text:
    DB "AUTOLOAD"
autoload35_universal:
    DB "UNIVERSAL"
autoload35_super:
    DB "::SUPER"
autoload35_separator:
    DB "::"
autoload35_inherited_prefix:
    DB "Use of inherited AUTOLOAD for non-method "
autoload35_inherited_prefix_end:
autoload35_inherited_suffix:
    DB "() is no longer allowed"
autoload35_inherited_suffix_end:

; Compare PVs without borrowing their owners beyond this synchronous helper.
autoload35_equal:
    PUSH IX
    PUSH IY
    LD IX,(MR34_METHOD)
    LD IY,(MR34_METHOD+2)
    PUSH DE
    PUSH HL
    LD HL,P32_OTHER
    LD DE,MR34_METHOD
    LD BC,4
    LDIR
    POP HL
    POP DE
    CALL universal34_equal
    LD (MR34_METHOD),IX
    LD (MR34_METHOD+2),IY
    POP IY
    POP IX
    RET C
    XOR 1
    RET

autoload35_stub:
    CALL symbolref32_error_glob
    CP MM_E_UNDEFINED_SUB
    SCF
    RET NZ
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    RET C
    JP autoload35_function

autoload35_message_start:
    LD HL,MR34_PART
    CALL sv32_clear_owner
    RET C
    LD HL,0
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    RET

autoload35_missing_prefix:
    DB 'Can',39,'t locate object method "'
autoload35_missing_prefix_end:
autoload35_missing_middle:
    DB '" via package "'
autoload35_missing_middle_end:
autoload35_quote:
    DB 34
autoload35_missing_hint:
    DB ' (perhaps you forgot to load "'
autoload35_missing_hint_end:
autoload35_missing_end:
    DB '"?)'

autoload35_bad_undefined:
    LD A,1
    JR autoload35_bad_invocant
autoload35_bad_empty:
    LD A,2
    JR autoload35_bad_invocant
autoload35_bad_reference:
    LD A,3
autoload35_bad_invocant:
    LD (AL35_SKIP),A
    CALL mro34_init
    CALL autoload35_message_start
    JP C,autoload35_failed
    LD HL,autoload35_bad_prefix
    LD BC,autoload35_bad_prefix_end-autoload35_bad_prefix
    CALL universal34_message_append
    JP C,autoload35_failed
    LD HL,(OB32_TEXT)
    LD DE,(OB32_TEXT+2)
    CALL universal34_message_value
    JP C,autoload35_failed
    LD A,(AL35_SKIP)
    LD HL,autoload35_bad_undef_text
    LD BC,autoload35_bad_undef_end-autoload35_bad_undef_text
    CP 1
    JR Z,autoload35_bad_suffix
    LD HL,autoload35_bad_empty_text
    LD BC,autoload35_bad_empty_end-autoload35_bad_empty_text
    CP 2
    JR Z,autoload35_bad_suffix
    LD HL,autoload35_bad_ref_text
    LD BC,autoload35_bad_ref_end-autoload35_bad_ref_text
autoload35_bad_suffix:
    CALL universal34_message_append
    JP C,autoload35_failed
    JP autoload35_message_finish
autoload35_bad_prefix:
    DB 'Can',39,'t call method "'
autoload35_bad_prefix_end:
autoload35_bad_undef_text:
    DB '" on an undefined value'
autoload35_bad_undef_end:
autoload35_bad_empty_text:
    DB '" without a package or object reference'
autoload35_bad_empty_end:
autoload35_bad_ref_text:
    DB '" on unblessed reference'
autoload35_bad_ref_end:
