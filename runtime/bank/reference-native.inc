; Native reference APIs share ordinary argument aliases and CV ownership.
RF57_BOOT_PTR EQU 0xEBD0
reference57_native:
    CP 31
    JP Z,reference57_bootstrap
    LD A,D
    OR E
    OR H
    JP NZ,reference57_usage
    LD A,L
    CP 1
    JP NZ,reference57_usage
    LD HL,0
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),HL
    LD HL,(UN34_ARGS)
    LD DE,(UN34_ARGS+2)
    CALL av32_get
    CALL NC,scalar32_capture
    JP C,universal34_failed
    LD A,(UN34_NATIVE)
    CP 30
    JR Z,reference57_isweak
    LD A,(S32_CACHE)
    CP V32_RV
    JR Z,reference57_reference
    LD A,(UN34_NATIVE)
    CP 28
    JP C,universal34_undef
    LD A,(S32_CACHE)
    OR A
    JP Z,universal34_undef
    JP reference57_nonreference
reference57_isweak:
    LD A,(S32_CACHE)
    CP V32_RV
    JP NZ,universal34_false
    LD A,(S32_CACHE+3)
    AND 16
    JP Z,universal34_false
    JP universal34_true
reference57_reference:
    LD A,(UN34_NATIVE)
    CP 25
    JR Z,reference57_blessed
    CP 26
    JR Z,reference57_address
    CP 27
    JR Z,reference57_type
    CP 28
    JP Z,reference57_weaken
    JP reference57_unweaken
reference57_blessed:
    CALL object32_captured_class
    JP C,universal34_failed
    LD A,H
    OR L
    OR D
    OR E
    JP Z,universal34_undef
    CALL unicode51_key_pv
    JP C,universal34_failed
    JP universal34_result
reference57_address:
    LD HL,(S32_CACHE+8)
    LD DE,(S32_CACHE+10)
    CALL n39_from_u32
    CALL n39_make
    JP C,universal34_failed
    JP universal34_result
reference57_type:
    LD HL,(S32_CACHE+8)
    LD DE,(S32_CACHE+10)
    CALL sv32_view
    JP C,universal34_failed
    LD A,(HL)
    CP V32_REGEX
    JR Z,reference57_regexp
    CP V32_IO
    JR Z,reference57_io
    CALL universal34_type_name
    JP C,universal34_failed
    JP universal34_result
reference57_regexp:
    LD HL,reference57_regexp_text
    LD BC,6
    JR reference57_type_text
reference57_io:
    LD HL,reference57_io_text
    LD BC,2
reference57_type_text:
    LD (S32_LOCAL_LENGTH),BC
    LD DE,S32_BYTES
    LDIR
    CALL scalar32_local_pv
    JP C,universal34_failed
    JP universal34_result
reference57_regexp_text:
    DB "REGEXP"
reference57_io_text:
    DB "IO"
reference57_weaken:
    LD A,(S32_CACHE+3)
    AND 16
    LD A,0
    JP NZ,reference57_notice
    CALL reference57_writable
    JP C,universal34_failed
    ; Register before releasing the strong owner: release may destroy target.
    LD HL,(WR57_HEAD)
    LD DE,(WR57_HEAD+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,reference57_link_head
    CALL sv32_raw_view
    JP C,universal34_failed
    LD DE,16
    ADD HL,DE
    EX DE,HL
    LD HL,S32_ID
    LD BC,4
    LDIR
reference57_link_head:
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL sv32_view
    JP C,universal34_failed
    LD DE,3
    ADD HL,DE
    SET 4,(HL)
    LD DE,9
    ADD HL,DE
    EX DE,HL
    LD HL,WR57_HEAD
    LD BC,4
    LDIR
    LD HL,S32_ID
    LD DE,WR57_HEAD
    LD BC,4
    LDIR
    LD HL,(S32_CACHE+8)
    LD DE,(S32_CACHE+10)
    CALL sv32_release
    JP C,universal34_failed
    JP universal34_undef
reference57_unweaken:
    LD A,(S32_CACHE+3)
    AND 16
    LD A,1
    JP Z,reference57_notice
    CALL reference57_writable
    JP C,universal34_failed
    LD HL,(S32_CACHE+8)
    LD DE,(S32_CACHE+10)
    CALL sv32_retain
    JP C,universal34_failed
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL sv32_view
    CALL NC,weak57_unlink
    JP C,universal34_failed
    LD DE,3
    ADD HL,DE
    RES 4,(HL)
    LD DE,9
    ADD HL,DE
    LD B,12
reference57_unlink_zero:
    LD (HL),0
    INC HL
    DJNZ reference57_unlink_zero
    JP universal34_undef
reference57_writable:
    LD A,(S32_CACHE+1)
    BIT 7,A
    JP NZ,sv32_assign_readonly
    XOR A
    RET
reference57_nonreference:
    LD A,(UN34_NATIVE)
    CP 28
    LD HL,reference57_weaken_error
    LD BC,reference57_weaken_error_end-reference57_weaken_error
    JR Z,reference57_error
    LD HL,reference57_unweaken_error
    LD BC,reference57_unweaken_error_end-reference57_unweaken_error
    JR reference57_error
reference57_usage:
    LD A,(UN34_NATIVE)
    SUB 25
    LD B,A
    LD HL,reference57_usage_table
reference57_usage_next:
    LD A,B
    OR A
    JR Z,reference57_usage_found
    LD E,(HL)
    LD D,0
    INC HL
    ADD HL,DE
    DJNZ reference57_usage_next
reference57_usage_found:
    LD C,(HL)
    LD B,0
    INC HL
reference57_error:
    PUSH BC
    LD DE,U51_DIAG_BUFFER
    LDIR
    LD HL,0
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    POP BC
    JP C,universal34_failed
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    LD HL,U51_DIAG_BUFFER
    CALL universal34_message_append
    JP C,universal34_failed
    JP universal34_message_error
reference57_weaken_error:
    DB "Can't weaken a nonreference"
reference57_weaken_error_end:
reference57_unweaken_error:
    DB "Can't unweaken a nonreference"
reference57_unweaken_error_end:
reference57_usage_table:
    DB 28,"Usage: builtin::blessed(arg)"
    DB 28,"Usage: builtin::refaddr(arg)"
    DB 28,"Usage: builtin::reftype(arg)"
    DB 27,"Usage: builtin::weaken(arg)"
    DB 29,"Usage: builtin::unweaken(arg)"
    DB 28,"Usage: builtin::is_weak(arg)"


; Return is already installed before a notice calls Perl code. Kind13 has
; no additional owners and resumes after CALL without publishing a second value.
reference57_notice:
    PUSH AF
    CALL universal34_undef
    JR C,reference57_notice_cleanup_done
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    JR C,reference57_notice_cleanup_done
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
reference57_notice_cleanup_done:
    POP BC
    RET C
    PUSH BC
    LD A,24
    CALL warning41_enabled
    POP BC
    RET C
    OR A
    RET Z
    DEC A
    LD (X32_DIAG_FATAL),A
    PUSH BC
    CALL io46_message_begin
    POP BC
    RET C
    LD A,B
    OR A
    LD HL,reference57_already
    JR Z,reference57_notice_text
    LD HL,reference57_not_weak
reference57_notice_text:
    LD A,(HL)
    OR A
    JR Z,reference57_notice_suffix
    CALL exception32_emit_byte
    INC HL
    JR reference57_notice_text
reference57_notice_suffix:
    CALL diagnostic32_suffix_only
    RET C
    LD A,(EX32_CAPTURE)
    OR A
    CALL NZ,exception32_end_message
    RET C
    CALL hook32_start
    RET C
    OR A
    JR NZ,reference57_suspend
    LD A,(X32_DIAG_FATAL)
    OR A
    RET Z
    CALL exception32_uncaught_die
    RET C
    LD A,MM_E_DIE
    SCF
    RET
reference57_suspend:
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_length
    RET C
    CALL caller32_depth_decrement
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_read
    RET C
    LD A,13
    LD (VC_ITEM+11),A
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_write
    RET C
    LD A,1
    OR A
    RET
reference57_notice_resume:
    LD HL,HK32_VALUE
    CALL sv32_clear_owner
    RET C
    LD HL,X32_OP+4
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    LD A,1
    OR A
    RET
reference57_already:
    DB "Reference is already weak",0
reference57_not_weak:
    DB "Reference is not weak",0

; XSLoader's original static-link path invokes this native bootstrap.
; Publish supported APIs through normal GV lookup; ordinary definitions win.
reference57_bootstrap:
    LD HL,reference57_exports
    LD (RF57_BOOT_PTR),HL
reference57_boot_next:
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
    CALL scalar32_local_pv
    JP C,universal34_failed
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    CALL sv32_view
    CALL NC,sv32_payload_id
    JP C,universal34_failed
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    LD A,2
    CALL global32_access
    JP C,universal34_failed
    LD HL,MR34_PART
    CALL sv32_clear_owner
    JP C,universal34_failed
    JR reference57_boot_next
reference57_exports:
    DB 16,"builtin::blessed"
    DB 16,"builtin::refaddr"
    DB 16,"builtin::reftype"
    DB 15,"builtin::weaken"
    DB 17,"builtin::unweaken"
    DB 16,"builtin::is_weak"
    DB 21,"Scalar::Util::blessed"
    DB 21,"Scalar::Util::refaddr"
    DB 21,"Scalar::Util::reftype"
    DB 20,"Scalar::Util::weaken"
    DB 22,"Scalar::Util::unweaken"
    DB 20,"Scalar::Util::isweak"
    DB 0
