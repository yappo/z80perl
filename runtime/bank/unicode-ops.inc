; Native utf8 functions are installed as ordinary CVs, never replacement PMs.
; Temporary PV owners use the existing MRO/native cleanup roots.
U51_CHARFLAGS EQU 0xE8B4
U51_TARGETSV EQU 0xE8B8
U51_RETURN_COUNT EQU 0xE8BC
U51_RETURN_BOOL EQU 0xE8C0

unicode51_native_count:
    LD A,D
    OR E
    OR H
    JP NZ,universal34_arguments
    LD A,L
    CP 1
    JP Z,universal34_read_args
    CP 2
    JP NZ,universal34_arguments
    LD A,(UN34_NATIVE)
    CP 14
    JP NZ,universal34_arguments
    JP universal34_read_args
unicode51_native:
    LD HL,(UN34_INVOCANT)
    LD DE,(UN34_INVOCANT+2)
    CALL scalar32_capture
    JP C,universal34_failed
    LD A,(UN34_NATIVE)
    CP 11
    JR Z,unicode51_is_utf8
    CP 17
    JP NC,unicode51_native_number
    LD A,(S32_CACHE)
    OR A
    JR NZ,unicode51_native_string
    LD A,(UN34_NATIVE)
    CP 13
    JP Z,universal34_undef
    CP 14
    JP Z,universal34_true
unicode51_native_string:
    LD HL,(UN34_INVOCANT)
    LD DE,(UN34_INVOCANT+2)
    CALL scalar32_string
    JP C,universal34_failed
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    LD A,(UN34_NATIVE)
    CP 12
    JR Z,unicode51_native_valid
    CP 16
    JP Z,unicode51_native_decode
    CP 14
    JR Z,unicode51_native_down
    CALL unicode51_upgrade
    JP C,universal34_failed
    LD (UN34_RESULT),HL
    LD (UN34_RESULT+2),DE
    CALL sv32_view
    LD DE,16
    ADD HL,DE
    LD DE,U51_RETURN_COUNT
    LD BC,4
    LDIR
    LD A,(UN34_NATIVE)
    CP 15
    JR NZ,unicode51_publish
    LD HL,(UN34_RESULT)
    LD DE,(UN34_RESULT+2)
    CALL unicode51_clear_utf8
    JR unicode51_publish
unicode51_is_utf8:
    LD A,(S32_CACHE)
    CP V32_PV
    JP NZ,universal34_false
    LD A,(S32_CACHE+3)
    AND V51_UTF8
    JP Z,universal34_false
    JP universal34_true
unicode51_native_valid:
    CALL sv32_view
    INC HL
    INC HL
    INC HL
    BIT 1,(HL)
    JP Z,universal34_true
    LD HL,(MR34_PART)
    LD DE,(MR34_PART+2)
    CALL unicode51_validate
    JP NC,universal34_true
    CP MM_E_UTF8
    JP NZ,universal34_failed
    JP universal34_false
unicode51_native_down:
    CALL unicode51_downgrade
    JR NC,unicode51_down_ready
    CP MM_E_UTF8
    JP NZ,universal34_failed
    LD HL,(UN34_ARG)
    LD DE,(UN34_ARG+2)
    CALL scalar32_truth
    JP C,universal34_failed
    OR A
    JP NZ,universal34_false
    JP unicode51_wide_error
unicode51_down_ready:
    LD (UN34_RESULT),HL
    LD (UN34_RESULT+2),DE
unicode51_publish:
    LD HL,(UN34_INVOCANT)
    LD DE,(UN34_INVOCANT+2)
    LD A,(UN34_NATIVE)
    CP 15
    LD A,5
    JR C,unicode51_resolve_publish
    LD A,1
unicode51_resolve_publish:
    CALL alias32_resolve
    JP C,universal34_failed
    PUSH DE
    PUSH HL
    LD HL,UN34_RESULT
    LD DE,V32_SOURCE_ID
    LD BC,4
    LDIR
    POP HL
    POP DE
    CALL unicode51_assign
    JP C,universal34_failed
    LD HL,UN34_RESULT
    CALL sv32_clear_owner
    JP C,universal34_failed
    LD A,(UN34_NATIVE)
    CP 13
    JR Z,unicode51_upgrade_count
    CP 15
    JP Z,universal34_undef
    CP 16
    JR Z,unicode51_decode_result
    JP universal34_true
unicode51_upgrade_count:
    LD HL,(U51_RETURN_COUNT)
    LD DE,(U51_RETURN_COUNT+2)
    CALL n39_from_u32
    CALL n39_make
    JP C,universal34_failed
    JP universal34_result
unicode51_native_number:
    LD HL,(UN34_INVOCANT)
    LD DE,(UN34_INVOCANT+2)
    CALL n39_integer
    JP C,universal34_failed
    LD A,1
    LD (N39_R+8),A
    CALL n39_make
    JP C,universal34_failed
    JP universal34_result
unicode51_native_decode:
    ; Perl first downgrades an already flagged Latin-1 string. On malformed
    ; bytes that downgrade is still visible, but a wide string is unchanged.
    CALL unicode51_downgrade
    JR NC,unicode51_decode_bytes
    CP MM_E_UTF8
    JP NZ,universal34_failed
    JP universal34_false
unicode51_decode_bytes:
    LD (UN34_RESULT),HL
    LD (UN34_RESULT+2),DE
    CALL unicode51_validate
    JR NC,unicode51_decode_good
    CP MM_E_UTF8
    JP NZ,universal34_failed
    XOR A
    LD (U51_RETURN_BOOL),A
    JP unicode51_publish
unicode51_decode_good:
    LD A,1
    LD (U51_RETURN_BOOL),A
    LD A,(U51_SEEN_HIGH)
    OR A
    JP Z,unicode51_publish
    LD HL,(UN34_RESULT)
    LD DE,(UN34_RESULT+2)
    CALL unicode51_set_utf8
    JP unicode51_publish
unicode51_decode_result:
    LD A,(U51_RETURN_BOOL)
    OR A
    JP Z,universal34_false
    JP universal34_true

; Per-operation bytes semantics come from the immutable lexical location.
; Returns A=0/8, preserving the borrowed DE:HL scalar.
unicode51_bytes:
    PUSH DE
    PUSH HL
    LD HL,(X32_OP+20)
    LD DE,(X32_OP+22)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,unicode51_bytes_done
    CALL location32_view
    JR C,unicode51_bytes_done
    LD DE,16
    ADD HL,DE
    LD A,(HL)
    AND 8
unicode51_bytes_done:
    POP HL
    POP DE
    RET
unicode51_runtime_length:
    CALL unicode51_bytes
    RET C
    OR A
    JP Z,unicode51_length
    CALL sv32_view
    RET C
    LD DE,16
    ADD HL,DE
    JP named32_read_id
unicode51_ord:
    CALL run32_pop_left
    RET C
    CALL scalar32_string
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    CALL unicode51_capture
    RET C
    CALL unicode51_bytes
    RET C
    OR A
    JR Z,unicode51_ord_next
    XOR A
    LD (U51_FLAGS),A
unicode51_ord_next:
    CALL unicode51_next
    RET C
    OR A
    JR NZ,unicode51_ord_value
    LD HL,U50_VALUE
    CALL u64_zero
unicode51_ord_value:
    LD HL,U50_VALUE
    LD DE,N39_R
    LD BC,8
    LDIR
    XOR A
    LD (N39_R+8),A
    CALL n39_make
    RET C
    JP run32_push_owned
unicode51_chr:
    CALL run32_pop_left
    RET C
    CALL n39_integer
    RET C
    CALL unicode51_bytes
    RET C
    OR A
    JR NZ,unicode51_chr_byte
    LD A,(N39_R+8)
    OR A
    JR NZ,unicode51_chr_nonnegative
    LD A,(N39_R+7)
    BIT 7,A
    JR Z,unicode51_chr_nonnegative
    LD HL,N39_R
    CALL u64_zero
    LD HL,65533
    LD (N39_R),HL
unicode51_chr_nonnegative:
    LD HL,N39_R+1
    LD B,7
    XOR A
unicode51_chr_high:
    OR (HL)
    INC HL
    DJNZ unicode51_chr_high
    JR Z,unicode51_chr_byte
    LD HL,N39_R
    LD DE,U50_VALUE
    LD BC,8
    LDIR
    XOR A
    LD (U50_MODE),A
    CALL u50_encode
    JR C,unicode51_chr_invalid
    LD B,0
    LD C,A
    LD (S32_LOCAL_LENGTH),BC
    LD HL,U50_ENCODED
    LD DE,S32_BYTES
    LDIR
    CALL scalar32_local_pv
    RET C
    CALL unicode51_set_utf8
    RET C
    JP run32_push_owned
unicode51_chr_byte:
    LD A,(N39_R)
    LD (S32_BYTES),A
    LD HL,1
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    JP run32_push_owned
unicode51_chr_invalid:
    LD A,MM_E_UTF8
    SCF
    RET

; upgrade/downgrade change representation, so Perl permits them on readonly
; scalars. encode/decode change the value and keep ordinary write checks.
U51_READONLY EQU 0xEA20
unicode51_assign_representation:
    LD (U51_TARGETSV),HL
    LD (U51_TARGETSV+2),DE
    CALL sv32_view
    RET C
    INC HL
    LD A,(HL)
    AND 192
    LD (U51_READONLY),A
    RES 7,(HL)
    LD HL,(U51_TARGETSV)
    LD DE,(U51_TARGETSV+2)
    CALL sv32_assign
    PUSH AF
    LD HL,(U51_TARGETSV)
    LD DE,(U51_TARGETSV+2)
    CALL sv32_view
    INC HL
    LD A,(U51_READONLY)
    OR (HL)
    LD (HL),A
    POP AF
    RET
unicode51_assign:
    LD A,(UN34_NATIVE)
    CP 13
    JP Z,unicode51_assign_representation
    CP 14
    JP Z,unicode51_assign_representation
    JP sv32_assign
