; Raw signed Unix milliseconds come from a simple byte-oriented real clock.
; Unit conversion and Perl numeric values are calculated on the Z80.
CK59_MS EQU 0xC100
CK59_SIGN EQU 0xC108
CK59_REM EQU 0xC10A
CK59_SECONDS EQU 0xC110
lexer59_time:
    CALL lexer32_text_value
    RET C
    LD A,TOK_TIME
    JP lexer32_emit
semantic32_59_time:
    CALL semantic32_first
    RET C
    LD HL,(CC32_SEM)
    LD DE,(CC32_SEM+2)
    CALL scalar32_capture
    RET C
    LD HL,(S32_CACHE+16)
    LD DE,4
    OR A
    SBC HL,DE
    JR NZ,semantic59_core_time
    LD HL,(CC32_SEM)
    LD DE,(CC32_SEM+2)
    XOR A
    CALL compiler32_function
    RET C
    CALL module32_visible_function
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,semantic59_core_time
    LD HL,(GS32_BORROWED_GV)
    LD DE,(GS32_BORROWED_GV+2)
    CALL sv32_view
    RET C
    LD DE,28
    ADD HL,DE
    BIT 3,(HL)
    JP NZ,semantic32_bare_call
semantic59_core_time:
    ; TIME-family token retains its spelling; inspect the builtin suffix.
    LD HL,(CC32_SEM)
    LD DE,(CC32_SEM+2)
    CALL scalar32_capture
    RET C
    CALL scalar32_pv_range
    RET C
    LD HL,(S32_LENGTH)
    LD DE,4
    OR A
    SBC HL,DE
    LD DE,(S32_POSITION)
    ADD HL,DE
    LD (BF_POS),HL
    LD HL,0
    LD (BF_POS+2),HL
    LD HL,(S32_BUFFER)
    LD DE,(S32_BUFFER+2)
    CALL buf_page
    RET C
    CALL byte32_map
    LD A,(HL)
    CP 119
    LD A,162
    JR NZ,semantic59_nullop
    LD A,171
semantic59_nullop:
    CALL semantic32_setup
    JP semantic32_leaf
clock59_capture:
    LD A,1
    OUT (0xB0),A
    LD HL,CK59_MS
    LD B,8
clock59_read:
    IN A,(0xB1)
    LD (HL),A
    INC HL
    DJNZ clock59_read
    RET
; Signed floor seconds, remainder 0..999 ms, including pre-epoch dates.
clock59_seconds:
    CALL clock59_split
    JP n39_make
clock59_split:
    LD HL,N39_A
    LD DE,CK59_MS
    CALL u64_copy
    LD A,(CK59_MS+7)
    AND 128
    LD (CK59_SIGN),A
    LD HL,N39_A
    CALL NZ,u64_negate
    LD HL,N39_B
    CALL u64_zero
    LD HL,1000
    LD (N39_B),HL
    CALL u64_divide
    LD HL,(N39_U)
    LD (CK59_REM),HL
    LD A,(CK59_SIGN)
    OR A
    JR Z,clock59_seconds_ready
    LD A,H
    OR L
    JR Z,clock59_seconds_negate
    LD HL,N39_R
    CALL u64_increment
    LD HL,1000
    LD DE,(CK59_REM)
    OR A
    SBC HL,DE
    LD (CK59_REM),HL
clock59_seconds_negate:
    LD HL,N39_R
    CALL u64_negate
clock59_seconds_ready:
    XOR A
    LD (N39_R+8),A
    RET
clock59_fraction:
    CALL clock59_split
    LD HL,CK59_SECONDS
    LD DE,N39_R
    CALL n39_copy_slot
    LD HL,(CK59_REM)
    CALL n39_from_i16
    LD HL,N39_A
    LD DE,N39_R
    CALL n39_copy_slot
    LD HL,1000
    CALL n39_from_i16
    LD HL,N39_B
    LD DE,N39_R
    CALL n39_copy_slot
    LD A,10
    CALL n39_operation
    RET C
    LD HL,N39_A
    LD DE,CK59_SECONDS
    CALL n39_copy_slot
    LD HL,N39_B
    LD DE,N39_R
    CALL n39_copy_slot
    LD A,7
    CALL n39_operation
    RET C
    JP n39_make
clock59_run:
    CALL clock59_capture
    CALL clock59_core_value
    RET C
    JP run32_push_owned
clock59_native:
    CP 37
    JR Z,clock59_bootstrap
    LD HL,(UN34_COUNT)
    LD DE,(UN34_COUNT+2)
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,module32_unsupported
    CALL clock59_capture
    LD A,(UN34_NATIVE)
    CP 38
    JR Z,clock59_core
    CP 36
    JR Z,clock59_gettimeofday
    CALL clock59_fraction
    JP C,universal34_failed
    JP universal34_result
clock59_core:
    CALL clock59_core_value
    JP C,universal34_failed
    JP universal34_result
clock59_gettimeofday:
    LD A,(UN34_WANT)
    CP 2
    JR Z,clock59_list
    CALL clock59_fraction
    JP C,universal34_failed
    JP universal34_result
clock59_list:
    CALL av32_new
    JP C,universal34_failed
    LD (UN34_RESULT),HL
    LD (UN34_RESULT+2),DE
    CALL clock59_seconds
    CALL NC,platform59_option_add
    JP C,universal34_failed
    LD HL,(CK59_REM)
    LD DE,0
    CALL n39_from_u32
    LD HL,N39_A
    LD DE,N39_R
    CALL n39_copy_slot
    LD HL,1000
    CALL n39_from_i16
    LD HL,N39_B
    LD DE,N39_R
    CALL n39_copy_slot
    LD A,9
    CALL n39_operation
    CALL NC,n39_make
    CALL NC,platform59_option_add
    JP C,universal34_failed
    LD HL,(UN34_RESULT)
    LD DE,(UN34_RESULT+2)
    JP universal34_result
clock59_push:
    LD A,(UN34_WANT)
    CP 2
    JP Z,io58_layers_push
    JP universal36_have_result
clock59_bootstrap:
    LD HL,clock59_exports
    LD (RF57_BOOT_PTR),HL
clock59_boot_next:
    LD HL,(RF57_BOOT_PTR)
    LD A,(HL)
    OR A
    JP Z,universal34_undef
    LD C,A
    LD B,0
    INC HL
    LD DE,S32_BYTES
    LD (S32_LOCAL_LENGTH),BC
    LDIR
    LD (RF57_BOOT_PTR),HL
    CALL reference59_boot_install
    RET C
    JR clock59_boot_next
clock59_exports:
    DB 17,"Time::HiRes::time"
    DB 25,"Time::HiRes::gettimeofday"
    DB 0
clock59_exports_end:

; Fixed Perl pp_time uses TARGu((UV)time(NULL)); gettimeofday uses newSViv.
; Keep the pre-epoch distinction instead of sharing the result's scalar type.
clock59_core_value:
    CALL clock59_split
    LD A,(CK59_SIGN)
    RLCA
    AND 1
    LD (N39_R+8),A
    JP n39_make
