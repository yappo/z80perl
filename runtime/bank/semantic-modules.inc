; Module compilation state occupies the eight bytes after POD lookahead state.
CC32_MODULE EQU 0xC8FC
CC32_USE_HEAD EQU 0xC8FD
semantic32_require:
    CALL semantic32_second
    RET C
    XOR A
    CALL context32_sem
    RET C
    LD A,100
    CALL semantic32_setup
    JR semantic32_require_package
semantic32_require_name:
    CALL semantic32_second
    RET C
    CALL semantic32_module_filename
    RET C
    LD A,1
    CALL semantic32_const_setup
    RET C
    LD A,100
    CALL semantic32_setup
    LD A,1
    LD (CC32_NODE+2),A
semantic32_require_package:
    LD HL,NS32_PACKAGE
    LD DE,CC32_NODE+24
    LD BC,4
    LDIR
    JP semantic32_append

; A bare module name is a compile-time string: :: becomes /, then .pm.
; The lexer builder supports paged names; no fixed filename buffer is used.
semantic32_module_filename:
    LD HL,(CC32_SEM)
    LD DE,(CC32_SEM+2)
    CALL namespace32_scan
    RET C
    CALL lexer32_clear
    RET C
    LD HL,NS32_RANGE+4
    LD DE,NS32_SCAN_POS
    LD BC,8
    LDIR
    XOR A
    LD (NS32_MODE),A
semantic32_module_filename_next:
    LD HL,(NS32_REMAIN)
    LD DE,(NS32_REMAIN+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,semantic32_module_filename_suffix
    LD A,H
    OR L
    DEC HL
    JR NZ,semantic32_module_filename_low
    DEC DE
semantic32_module_filename_low:
    LD (NS32_REMAIN),HL
    LD (NS32_REMAIN+2),DE
    LD HL,NS32_SCAN_POS
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(NS32_RANGE)
    LD DE,(NS32_RANGE+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    LD B,(HL)
    LD HL,(NS32_SCAN_POS)
    INC HL
    LD (NS32_SCAN_POS),HL
    LD A,H
    OR L
    JR NZ,semantic32_module_filename_byte
    LD HL,(NS32_SCAN_POS+2)
    INC HL
    LD (NS32_SCAN_POS+2),HL
semantic32_module_filename_byte:
    LD A,(NS32_MODE)
    OR A
    JR Z,semantic32_module_filename_keep
    XOR A
    LD (NS32_MODE),A
    JR semantic32_module_filename_next
semantic32_module_filename_keep:
    LD A,B
    CP 58
    JR NZ,semantic32_module_filename_append
    LD A,1
    LD (NS32_MODE),A
    LD A,47
semantic32_module_filename_append:
    CALL lexer32_append
    RET C
    JR semantic32_module_filename_next
semantic32_module_filename_suffix:
    LD A,46
    CALL lexer32_append
    RET C
    LD A,112
    CALL lexer32_append
    RET C
    LD A,109
    CALL lexer32_append
    RET C
    CALL lexer32_text_value
    RET C
    LD (CC32_SEM),HL
    LD (CC32_SEM+2),DE
    XOR A
    RET

CC32_REQUEST EQU 0xC8F8
CC32_USE_LOCATION EQU 0xC6BC
CC32_USE_CLASS EQU 0xC6C0
CC32_USE_ARGS EQU 0xC6C4
CC32_USE_BODY EQU 0xC6E0
CC32_NO_MODE EQU 0xC8FE
CC39_USE_VERSION EQU 0xC570
CC39_CHECK_VERSION EQU 0xC574
semantic32_no:
    LD A,1
    JR semantic32_use_mode
semantic32_use:
    XOR A
semantic32_use_mode:
    LD (CC32_NO_MODE),A
    XOR A
    LD (CC39_CHECK_VERSION),A
    LD HL,0
    LD (CC39_USE_VERSION),HL
    LD (CC39_USE_VERSION+2),HL
    LD A,(CC32_RULE_LENGTH)
    CP 4
    JR NZ,semantic39_use_header
    LD HL,2
    CALL semantic32_rhs
    RET C
    LD HL,CC32_SEM
    LD DE,CC39_USE_VERSION
    LD BC,4
    LDIR
semantic39_use_header:
    CALL semantic32_first
    RET C
    LD HL,CC32_SEM+16
    LD DE,CC32_USE_LOCATION
    LD BC,4
    LDIR
    LD HL,1
    CALL semantic32_rhs
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_USE_CLASS
    LD BC,4
    LDIR
    LD HL,(CC32_RULE_LENGTH)
    DEC HL
    CALL semantic32_rhs
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_USE_ARGS
    LD BC,28
    LDIR
    CALL semantic32_require_name
    RET C
    CALL semantic32_discard_one
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_USE_BODY
    LD BC,28
    LDIR
    LD HL,(CC39_USE_VERSION)
    LD DE,(CC39_USE_VERSION+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,semantic39_use_import_check
    LD A,1
    LD (CC39_CHECK_VERSION),A
    JR semantic32_use_import
semantic39_use_import_check:
    ; An explicit empty list skips import; absent arguments call import.
    LD HL,(CC32_USE_ARGS+8)
    LD DE,(CC32_USE_ARGS+10)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,semantic32_use_import
    CALL op32_view
    RET C
    LD A,(HL)
    CP 54
    JR NZ,semantic32_use_import
    LD DE,8
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JP Z,semantic32_use_ready
semantic32_use_import:
    LD A,(CC39_CHECK_VERSION)
    OR A
    LD HL,semantic39_version_text
    LD BC,7
    JR NZ,semantic32_use_method
    LD A,(CC32_NO_MODE)
    OR A
    LD HL,semantic32_import_text
    LD BC,6
    JR Z,semantic32_use_method
    LD HL,semantic32_unimport_text
    LD BC,8
semantic32_use_method:
    LD (S32_LOCAL_LENGTH),BC
    LD DE,S32_BYTES
    LDIR
    CALL scalar32_local_pv
    RET C
    CALL lexer32_constant
    RET C
    CALL semantic32_clear
    LD HL,(CC32_TOKEN_VALUE)
    LD DE,(CC32_TOKEN_VALUE+2)
    LD (CC32_SEM),HL
    LD (CC32_SEM+2),DE
    CALL semantic32_use_location
    LD A,1
    CALL semantic32_const_setup
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_CALLEE_SEM
    LD BC,28
    LDIR
    CALL semantic32_clear
    LD HL,CC32_USE_CLASS
    LD DE,CC32_SEM
    LD BC,4
    LDIR
    CALL semantic32_use_location
    LD A,1
    CALL semantic32_const_setup
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_RIGHT
    LD BC,28
    LDIR
    LD HL,CC32_CALLEE_SEM
    LD DE,CC32_SEM
    LD BC,28
    LDIR
    CALL semantic32_combine_list
    RET C
    LD A,(CC39_CHECK_VERSION)
    OR A
    JR Z,semantic39_import_args
    LD HL,CC32_SEM
    LD DE,CC32_CALLEE_SEM
    LD BC,28
    LDIR
    CALL semantic32_clear
    LD HL,CC39_USE_VERSION
    LD DE,CC32_SEM
    LD BC,4
    LDIR
    CALL semantic32_use_location
    LD A,1
    CALL semantic32_const_setup
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_RIGHT
    LD BC,28
    LDIR
    LD HL,CC32_CALLEE_SEM
    LD DE,CC32_SEM
    LD BC,28
    LDIR
    CALL semantic32_combine_list
    RET C
    JR semantic32_use_arguments
semantic39_import_args:
    LD HL,(CC32_USE_ARGS+8)
    LD DE,(CC32_USE_ARGS+10)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,semantic32_use_arguments
    LD HL,CC32_USE_ARGS
    LD DE,CC32_RIGHT
    LD BC,28
    LDIR
    CALL semantic32_combine_list
    RET C
semantic32_use_arguments:
    CALL semantic32_arguments
    RET C
    LD HL,CC32_USE_LOCATION
    LD DE,CC32_SEM+16
    LD BC,4
    LDIR
    LD A,98
    CALL semantic32_setup
    LD A,1
    LD (CC32_NODE+2),A
    LD A,(CC39_CHECK_VERSION)
    XOR 1
    LD (CC32_NODE+3),A
    CALL semantic32_append
    RET C
    CALL semantic32_discard_one
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_RIGHT
    LD BC,28
    LDIR
    LD HL,CC32_USE_BODY
    LD DE,CC32_SEM
    LD BC,28
    LDIR
    CALL semantic32_combine
    RET C
    LD A,(CC39_CHECK_VERSION)
    OR A
    JR Z,semantic32_use_save
    XOR A
    LD (CC39_CHECK_VERSION),A
    LD HL,CC32_SEM
    LD DE,CC32_USE_BODY
    LD BC,28
    LDIR
    JP semantic39_use_import_check
semantic32_use_ready:
    LD HL,CC32_USE_BODY
    LD DE,CC32_SEM
    LD BC,28
    LDIR
semantic32_use_save:
    XOR A
    LD (CC32_PHASE_EVENT),A
    LD HL,CC32_SEM
    LD DE,CC32_REQUEST
    LD BC,4
    LDIR
    JP semantic32_clear
semantic39_version_text:
    DB "VERSION"
semantic32_import_text:
    DB "import"
semantic32_unimport_text:
    DB "unimport"

; Generated import/class constants and their LIST/MARK wrappers belong to
; the use keyword. Reuse its borrowed T32 ID before constructing those OPs;
; explicit argument expressions keep their own locations.
semantic32_use_location:
    LD HL,CC32_USE_LOCATION
    LD DE,CC32_SEM+16
    LD BC,4
    LDIR
    RET

; A published CV from another unit supplies its prototype and constant body.
; The local forward metadata remains the operand of ordinary runtime calls.
module32_visible_function:
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    PUSH DE
    PUSH HL
    LD HL,CC32_FN_NAME
    LD DE,H32_KEY
    LD BC,4
    LDIR
    POP HL
    POP DE
    LD A,5
    CALL global32_access
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_RV
    JR NZ,module32_no_visible
    CALL sv32_payload_id
    LD (ST42_VALUE),HL
    LD (ST42_VALUE+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_CV
    JP NZ,stash42_constant_metadata
    INC HL
    BIT 2,(HL)
    DEC HL
    JP NZ,stash42_cv_metadata
    INC HL
    BIT 6,(HL)
    JR NZ,module59_visible_native
    LD A,(HL)
    AND 96
    DEC HL
    JR NZ,module32_no_visible
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    PUSH DE
    PUSH HL
    CALL function32_read
    POP HL
    POP DE
    RET
module59_visible_native:
    ; Populate the name/unit fields from this compile unit's placeholder.
    ; Native prototype metadata replaces only the flags and bounds below.
    LD HL,(CC32_FN_ID)
    LD DE,(CC32_FN_ID+2)
    CALL function32_read
    RET C
    LD HL,(ST42_VALUE)
    LD DE,(ST42_VALUE+2)
    CALL sv32_view
    RET C
    CALL globwarn32_stub_flags
    RET C
    LD A,(FN32_CACHE+24)
    OR 8
    LD (FN32_CACHE+24),A
    LD HL,(CC32_FN_ID)
    LD DE,(CC32_FN_ID+2)
    OR A
    RET
module32_no_visible:
    LD HL,0
    LD DE,0
    XOR A
    RET
module32_external_literal:
    LD A,(FN32_CACHE+25)
    BIT 1,A
    JP NZ,code42_shared_literal
    LD HL,(FN32_CACHE)
    LD DE,(FN32_CACHE+2)
    LD BC,(CC32_UNIT_ID)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(CC32_UNIT_ID+2)
    SBC HL,BC
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,(FN32_CACHE+32)
    LD DE,(FN32_CACHE+34)
    CALL sv32_clone_readonly
    RET C
    CALL lexer32_constant
    RET C
    LD (FN32_CACHE+32),HL
    LD (FN32_CACHE+34),DE
    CALL sv32_view
    RET C
    INC HL
    SET 6,(HL)
    XOR A
    RET

; Before executing a compile-time fragment, materialize private inline IVs.
; Do not sweep the unit: the suspended parser still owns incomplete graphs.
CC32_USE_OPS EQU 0xC6FC
CC32_USE_INDEX EQU 0xC9DC
CC32_USE_COUNT EQU 0xC9E0
CC32_PREPARED_OPS EQU 0xC9E4
module32_prepare_fragment:
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_view
    RET C
    LD DE,4
    ADD HL,DE
    CALL named32_read_id
    LD (CC32_USE_OPS),HL
    LD (CC32_USE_OPS+2),DE
    CALL vec_length
    RET C
    LD (CC32_USE_COUNT),HL
    LD (CC32_USE_COUNT+2),DE
    LD BC,(CC32_PREPARED_OPS)
    OR A
    SBC HL,BC
    LD (CC32_USE_COUNT),HL
    EX DE,HL
    LD BC,(CC32_PREPARED_OPS+2)
    SBC HL,BC
    RET C
    LD (CC32_USE_COUNT+2),HL
    LD HL,CC32_PREPARED_OPS
    LD DE,CC32_USE_INDEX
    LD BC,4
    LDIR
module32_prepare_next:
    LD HL,(CC32_USE_COUNT)
    LD DE,(CC32_USE_COUNT+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD A,H
    OR L
    DEC HL
    JR NZ,module32_prepare_count
    DEC DE
module32_prepare_count:
    LD (CC32_USE_COUNT),HL
    LD (CC32_USE_COUNT+2),DE
    LD HL,CC32_USE_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(CC32_USE_OPS)
    LD DE,(CC32_USE_OPS+2)
    CALL vec_read
    RET C
    LD HL,(VC_ITEM)
    LD DE,(VC_ITEM+2)
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,draft32_view
    RET C
    LD HL,(CC32_USE_INDEX)
    INC HL
    LD (CC32_USE_INDEX),HL
    LD A,H
    OR L
    JR NZ,module32_prepare_advance
    LD HL,(CC32_USE_INDEX+2)
    INC HL
    LD (CC32_USE_INDEX+2),HL
module32_prepare_advance:
    LD HL,CC32_USE_INDEX
    LD DE,CC32_PREPARED_OPS
    LD BC,4
    LDIR
    JR module32_prepare_next
