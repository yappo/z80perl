; Language numeric payloads. Existing small IVs remain compact; their width
; is a storage choice, never the arithmetic width. Wide payloads own no child.

; Borrowed DE:HL SV -> packed numeric R. Preserve the original PV bytes.
n39_load:
    CALL scalar32_capture
    RET C
n39_load_cache:
    XOR A
    LD (N39_R+8),A
    LD A,(S32_CACHE)
    OR A
    LD HL,N39_R
    JP Z,u64_zero
    CP V32_IV
    JR Z,n39_load_small
    CP V32_PV
    JR Z,n39_load_pv
    CP V32_RV
    JR Z,n39_load_reference
    SUB V32_IV64
    CP 3
    JP NC,av32_type_error
    LD (N39_R+8),A
    LD HL,N39_R
    LD DE,S32_CACHE+8
    CALL u64_copy
    XOR A
    RET
n39_load_small:
    LD HL,(S32_CACHE+8)
n39_from_i16:
    LD (N39_R),HL
    LD A,H
    ADD A,A
    SBC A,A
    LD HL,N39_R+2
    LD B,6
n39_extend_small:
    LD (HL),A
    INC HL
    DJNZ n39_extend_small
    XOR A
    LD (N39_R+8),A
    RET
n39_load_reference:
    CALL version39_is_object
    RET C
    JP NZ,version39_arithmetic_error
    LD HL,N39_R
    CALL u64_zero
    LD HL,S32_CACHE+8
    LD DE,N39_R
    LD BC,4
    LDIR
    XOR A
    RET
n39_load_pv:
    CALL scalar32_pv_range
    RET C
    CALL nc39_get
    RET C
    OR A
    JR NZ,n39_mark_numeric
    LD HL,S32_CACHE+8
    LD DE,N39_ORIGINAL_A
    LD BC,12
    LDIR
    XOR A
    LD (N39_PARSE_MODE),A
    CALL n39_parse
    RET C
    CALL nc39_put
    RET C
n39_mark_numeric:
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL sv32_view
    RET C
    INC HL
    SET 2,(HL)
    LD A,(S32_CACHE+1)
    OR 4
    LD (S32_CACHE+1),A
    XOR A
    RET

; Packed R -> new mutable numeric SV, compact where the exact value fits.
n39_make:
    CALL n39_small
    JR NZ,n39_make_wide
    LD BC,(N39_R)
    JP sv32_make_iv
n39_make_wide:
    CALL sv32_new
    RET C
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD A,(N39_R+8)
    ADD A,V32_IV64
    LD (HL),A
    LD DE,8
    ADD HL,DE
    LD DE,N39_R
    CALL u64_copy
    POP HL
    POP DE
    XOR A
    RET
; Z iff R is a signed16 integer; no mutation.
n39_small:
    LD A,(N39_R+8)
    OR A
    RET NZ
    LD A,(N39_R+1)
    ADD A,A
    SBC A,A
    LD HL,N39_R+2
    LD B,6
n39_small_byte:
    CP (HL)
    RET NZ
    INC HL
    DJNZ n39_small_byte
    RET

n39_local:
    CALL n39_load_cache
    RET C
    LD HL,N39_A
    LD DE,N39_R
    CALL n39_copy_slot
    CALL n39_format
    RET C
    LD A,(S32_CACHE+1)
    AND 2
    RET Z
    LD A,69
    CALL scalar32_byte
    LD A,48
    CALL scalar32_byte
    JP scalar32_local_done
n39_truth:
    LD A,(S32_CACHE)
    CP V32_NV
    JR NZ,n39_truth_integer
    ; Both signed zero encodings are false; NaN and infinity are true.
    LD A,(S32_CACHE+15)
    AND 127
    LD B,A
    LD HL,S32_CACHE+8
    LD C,7
n39_truth_float_byte:
    LD A,(HL)
    OR B
    LD B,A
    INC HL
    DEC C
    JR NZ,n39_truth_float_byte
    JR n39_truth_result
n39_truth_integer:
    LD HL,S32_CACHE+8
    CALL u64_iszero
n39_truth_result:
    JP Z,scalar32_false
    JP scalar32_true

; Runtime-only borrowed operand snapshot. CC04..CC1F is disjoint from
; the owned temporary at CC00 and compiler context work beginning at CC20.
N39_CAPTURE_RIGHT EQU 0xCC04
n39_save_right:
    LD HL,S32_ID
    LD DE,N39_CAPTURE_RIGHT
    LD BC,28
    LDIR
    RET
n39_capture_inputs:
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL scalar32_capture
    RET C
    CALL n39_save_right
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    JP scalar32_capture
; Preserve right-before-left coercion. The left snapshot is live on CPU SP
; while numeric conversion uses the shared S32 cache. No Perl callback runs.
n39_binary_captured:
    LD HL,-28
    ADD HL,SP
    LD SP,HL
    EX DE,HL
    LD HL,S32_ID
    LD BC,28
    LDIR
    LD HL,N39_CAPTURE_RIGHT
    LD DE,S32_ID
    LD BC,28
    LDIR
    CALL n39_load_cache
    PUSH AF
    JR C,n39_restore_left
    LD HL,N39_ORIGINAL_B
    LD DE,N39_R
    CALL n39_copy_slot
n39_restore_left:
    LD HL,2
    ADD HL,SP
    LD DE,S32_ID
    LD BC,28
    LDIR
    LD HL,30
    ADD HL,SP
    POP AF
    LD SP,HL
    RET C
    CALL n39_load_cache
    RET C
    JR n39_binary_ready
n39_compare_inputs:
    CALL n39_capture_inputs
    RET C
    LD A,(S32_CACHE)
    CP V32_RV
    JR Z,n39_compare_reference
    LD A,(N39_CAPTURE_RIGHT+4)
    CP V32_RV
    JP NZ,n39_binary_captured
n39_compare_reference:
    CALL version39_compare_possible
    RET C
    OR A
    RET NZ
    JP n39_binary_inputs

; LEFT/RIGHT owners keep the input SVs alive while conversion allocates.
n39_binary_inputs:
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL n39_load
    RET C
    LD HL,N39_ORIGINAL_B
    LD DE,N39_R
    CALL n39_copy_slot
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL n39_load
    RET C
n39_binary_ready:
    LD HL,N39_A
    LD DE,N39_R
    CALL n39_copy_slot
    LD HL,N39_B
    LD DE,N39_ORIGINAL_B
    CALL n39_copy_slot
    XOR A
    RET
run39_number:
    ; Result owners may already hold a container (e.g. my @a in scalar
    ; context). Release them before publishing the new number. Reuse the
    ; existing small-IV temporary when the result fits its storage format.
    CALL n39_small
    JR NZ,run39_number_wide
    LD HL,(N39_R)
    JP run32_number
run39_number_wide:
    ; A cleanup can invoke DESTROY. Keep the completed value on the CPU
    ; stack while the callback uses numeric scratch of its own.
    LD HL,-16
    ADD HL,SP
    LD SP,HL
    EX DE,HL
    LD HL,N39_R
    LD BC,16
    LDIR
    CALL run32_cleanup
    PUSH AF
    LD HL,2
    ADD HL,SP
    LD DE,N39_R
    LD BC,16
    LDIR
    LD HL,18
    ADD HL,SP
    POP AF
    LD SP,HL
    RET C
    CALL n39_temporary_view
    RET C
    JR NZ,run39_temporary_new
    LD A,(N39_R+8)
    ADD A,V32_IV64
    LD (HL),A
    LD DE,8
    ADD HL,DE
    LD DE,N39_R
    CALL u64_copy
    JP run32_integer_ready
run39_temporary_new:
    CALL n39_make
    RET C
    JP run32_integer_install

; Z and HL=view only for an unblessed, mutable numeric SV with one owner.
n39_temporary_view:
    LD HL,(X32_IV_TEMP)
    LD DE,(X32_IV_TEMP+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,n39_temporary_unavailable
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_IV
    JR Z,n39_temporary_attributes
    CP V32_IV64
    JR C,n39_temporary_unavailable
    CP V32_NV+1
    JR NC,n39_temporary_unavailable
n39_temporary_attributes:
    PUSH HL
    INC HL
    LD A,(HL)
    OR A
    JR NZ,n39_temporary_tested
    LD DE,3
    ADD HL,DE
    LD A,(HL)
    CP 1
    JR NZ,n39_temporary_reject
    INC HL
    LD A,(HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    JR NZ,n39_temporary_tested
    LD DE,17
    ADD HL,DE
    LD B,4
n39_temporary_class:
    OR (HL)
    INC HL
    DJNZ n39_temporary_class
n39_temporary_tested:
    POP HL
    OR A
    RET
n39_temporary_reject:
    POP HL
n39_temporary_unavailable:
    LD A,1
    OR A
    RET
run39_unary:
    CALL run32_pop_left
    RET C
    LD A,(X32_OP)
    CP 12
    JR NZ,run39_unary_numeric
    CALL n39_string_negate
    RET C
    OR A
    JR Z,run39_unary_numeric
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    JP run32_push_owned
run39_unary_numeric:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL n39_load
    RET C
    LD A,(X32_OP)
    CP 11
    JP Z,run39_number
    LD A,(N39_R+8)
    CP 2
    JR Z,run39_negate_float
    LD HL,N39_B
    LD DE,N39_R
    CALL n39_copy_slot
    LD HL,N39_A
    CALL u64_zero
    XOR A
    LD (N39_A+8),A
    LD A,8
    CALL n39_operation
    RET C
    JP run39_number
run39_negate_float:
    LD A,(N39_R+7)
    XOR 128
    LD (N39_R+7),A
    JP run39_number
run39_arithmetic:
    CALL run32_pop_right
    RET C
    CALL run32_pop_left
    RET C
    CALL n39_binary_inputs
    RET C
    LD A,(X32_OP)
    CALL n39_operation
    RET C
    JP run39_number

; The inline compiler optimization uses exactly the runtime arithmetic.
n39_fold_inputs:
    LD HL,(CC32_FOLD_IV_RIGHT)
    CALL n39_from_i16
    LD HL,N39_B
    LD DE,N39_R
    CALL n39_copy_slot
    LD HL,(CC32_FOLD_IV_LEFT)
    CALL n39_from_i16
    LD A,(CC32_FOLD_KIND)
    CP 11
    RET Z
    CP 12
    JR Z,n39_fold_negative
    LD HL,N39_A
    LD DE,N39_R
    CALL n39_copy_slot
    LD A,(CC32_FOLD_KIND)
    JP n39_operation
n39_fold_negative:
    LD HL,N39_B
    LD DE,N39_R
    CALL n39_copy_slot
    LD HL,N39_A
    CALL u64_zero
    XOR A
    LD (N39_A+8),A
    LD A,8
    JP n39_operation
