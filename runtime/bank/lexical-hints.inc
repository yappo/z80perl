; $^H is a magical scalar. It reads/writes the active compiler's u32 hints,
; not the hints on the currently executing OP. At runtime it uses its own
; resident fallback u32. +20 owns a replaceable read cache; no compiler is kept
; alive by a reference to $^H. C-window changes are synchronous and restored.
V32_HINT EQU 18
H40_RUNTIME_HINTS EQU 0xEF44
hints40_scalar_key:
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_length
    RET C
    LD A,D
    OR E
    OR H
    JR NZ,hints40_not_key
    LD A,L
    CP 2
    JR NZ,hints40_not_key
    LD HL,0
    LD (RG36_POS),HL
    LD (RG36_POS+2),HL
    CALL regex36_key_byte
    RET C
    CP 36
    JR NZ,hints40_not_key
    CALL regex36_key_byte
    RET C
    CP 8
    JR NZ,hints40_not_key
    LD A,1
    OR A
    RET
hints40_not_key:
    XOR A
    RET
hints40_new:
    CALL sv32_new
    RET C
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_HINT
    POP HL
    XOR A
    RET
hints40_release:
    LD DE,20
    ADD HL,DE
    JP sv32_clear_owner
hints40_resolve:
    LD A,(L32_MODE)
    OR A
    JR Z,hints40_read
    LD HL,(L32_CURRENT)
    LD DE,(L32_CURRENT+2)
    XOR A
    RET
hints40_read:
    LD HL,L32_CURRENT
    LD DE,PS37_ALIAS
    LD BC,4
    LDIR
    CALL exec32_mapping
    PUSH HL
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,hints40_runtime_read
    CALL compile32_view
    JR C,hints40_mapping_error
    LD HL,(CC32_HINTS)
    LD DE,(CC32_HINTS+2)
    JR hints40_read_restore
hints40_runtime_read:
    LD HL,(H40_RUNTIME_HINTS)
    LD DE,(H40_RUNTIME_HINTS+2)
hints40_read_restore:
    POP BC
    PUSH DE
    PUSH HL
    LD H,B
    LD L,C
    CALL exec32_map
    POP HL
    POP DE
    CALL n39_from_u32
    CALL n39_make
    RET C
    JP pos37_read_cache
hints40_mapping_error:
    PUSH AF
    POP BC
    POP HL
    CALL exec32_map
    PUSH BC
    POP AF
    RET
hints40_write:
    LD HL,(V32_SOURCE_ID)
    LD DE,(V32_SOURCE_ID+2)
    CALL n39_integer
    RET C
    CALL exec32_mapping
    PUSH HL
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,hints40_runtime_write
    CALL compile32_view
    JR C,hints40_mapping_error
    LD DE,CC32_HINTS
    JR hints40_write_value
hints40_runtime_write:
    LD DE,H40_RUNTIME_HINTS
hints40_write_value:
    LD HL,N39_R
    LD BC,4
    LDIR
    POP HL
    CALL exec32_map
    LD HL,(V32_DEST_ID)
    LD DE,(V32_DEST_ID+2)
    XOR A
    RET

; A completed root compilation leaves its hints as Perl's runtime $^H value.
; require/eval compilations have CC32_MODULE=1 and restore the outer value.
hints40_compile_finish:
    LD A,(CC32_MODULE)
    OR A
    RET NZ
    LD A,(CC32_HINTS+1)
    AND 1
    LD H,A
    LD L,0
    LD (H40_RUNTIME_HINTS),HL
    LD HL,0
    LD (H40_RUNTIME_HINTS+2),HL
    LD HL,W41_RUNTIME
    JP sv32_clear_owner

MM_E_STRICT_VARS EQU 50
MM_E_STRICT_SUBS EQU 51
CC40_ERROR_NAME EQU 0xCD74
CC40_ERROR_SIGIL EQU 0xCD78
CC56_STRICT_RECOVERY EQU 0xC9C5
; Only reached after visible lexical/our lookup failed.
hints40_check_vars:
    XOR A
    LD (CC56_STRICT_RECOVERY),A
    LD A,(CC32_HINTS+1)
    AND 4
    RET Z
    CALL namespace32_head
    RET C
    CALL namespace32_special
    RET Z
    ; sort's $a and $b are package scalars permitted by strict vars.
    LD A,(CC32_SYMBOL_SIGIL)
    OR A
    JR NZ,hints40_var_error
    LD HL,(NS32_RANGE+8)
    DEC HL
    LD A,H
    OR L
    JR NZ,hints40_var_error
    LD HL,(NS32_RANGE+10)
    LD A,H
    OR L
    JR NZ,hints40_var_error
    LD A,(NS32_HEAD)
    CP 97
    RET Z
    CP 98
    RET Z
hints40_var_error:
    CALL hints40_imported_variable
    RET C
    OR A
    RET NZ
    LD HL,NS32_SYMBOL_RAW
    LD DE,CC40_ERROR_NAME
    LD BC,4
    LDIR
    LD A,(CC32_SYMBOL_SIGIL)
    LD B,36
    OR A
    JR Z,hints40_var_sigil
    LD B,64
    CP 2
    JR Z,hints40_var_sigil
    LD B,37
hints40_var_sigil:
    LD A,B
    LD (CC40_ERROR_SIGIL),A
    LD A,(CC40_PRESENT)
    XOR 1
    LD (CC56_STRICT_RECOVERY),A
    LD A,MM_E_STRICT_VARS
    ; Continue building a non-executable unit so every undeclared name can
    ; be diagnosed. compiler32_step rejects the accumulated errors at accept.
    JP prototype42_record_error
hints40_bareword:
    LD A,(CC32_HINTS+1)
    AND 2
    JR NZ,hints40_bareword_error
    LD A,TOK_STRING
    JP lexer32_emit
hints40_bareword_error:
    LD HL,CC32_TOKEN_VALUE
    LD DE,CC40_ERROR_NAME
    LD BC,4
    LDIR
    LD A,MM_E_STRICT_SUBS
    SCF
    RET
; Capture borrowed unit-owned diagnostic name before the C window changes.
hints40_capture_error:
    LD A,(M32_ERROR)
    CP 57
    JR Z,prototype42_capture_name
    CP 58
    JR Z,prototype42_capture_name
    CP MM_E_STRICT_VARS
    JR Z,hints40_capture_name
    CP MM_E_STRICT_SUBS
    RET NZ
hints40_capture_name:
    LD HL,CC40_ERROR_NAME
    LD DE,M32_FUNCTION_NAME
    LD BC,4
    LDIR
    LD A,(CC40_PRESENT)
    LD (HH40_COPY_WATCH),A
    LD A,(CC40_ERROR_SIGIL)
    LD (M32_FUNCTION_QUALIFIED),A
    LD A,(CC32_MODULE)
    LD (M32_FLAGS),A
    RET

MM_E_STRICT_REFS EQU 52
; Runtime guard at actual symbolic dereference/call sites. Internal symbol
; lookup and explicit CODE-reference creation are not blanket-restricted.
hints40_check_refs:
    LD (SR32_SIGIL),A
    PUSH BC
    PUSH DE
    PUSH HL
    LD HL,(X32_OP+20)
    LD DE,(X32_OP+22)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,hints40_refs_allowed
    CALL location32_view
    JR C,hints40_refs_return
    LD DE,16
    ADD HL,DE
    BIT 1,(HL)
    JR Z,hints40_refs_allowed
    LD HL,X32_CODE_ERROR_NAME
    CALL sv32_clear_owner
    JR C,hints40_refs_return
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_retain
    JR C,hints40_refs_return
    LD (X32_CODE_ERROR_NAME),HL
    LD (X32_CODE_ERROR_NAME+2),DE
    LD A,MM_E_STRICT_REFS
    SCF
    JR hints40_refs_return
hints40_refs_allowed:
    XOR A
hints40_refs_return:
    POP HL
    POP DE
    POP BC
    RET
hints40_refs_deref:
    LD A,(X32_REF_TYPE)
    OR A
    LD A,36
    JP Z,hints40_check_refs
    LD A,(X32_REF_TYPE)
    CP V32_AV
    LD A,64
    JP Z,hints40_check_refs
    LD A,37
    JP hints40_check_refs
hints40_capture_ref_error:
    LD HL,X32_CODE_ERROR_NAME
    LD DE,M32_FUNCTION_NAME
    LD BC,4
    LDIR
    LD A,(SR32_SIGIL)
    LD (M32_FUNCTION_QUALIFIED),A
    RET

; use VERSION updates the active compiler only after the runtime check passed.
; require VERSION and no VERSION retain their existing check-only semantics.
CC40_VERSION EQU 0xC5E4
VR40_COMPONENTS EQU 0xCEA8
hints40_version_components:
    LD HL,0
    LD (VR39_INDEX),HL
    LD (A32_INDEX+2),HL
hints40_version_component_next:
    LD HL,(VR39_INDEX)
    LD (A32_INDEX),HL
    LD HL,(VR39_RIGHT)
    LD DE,(VR39_RIGHT+2)
    CALL av32_get
    RET C
    CALL n39_load
    RET C
    LD HL,(VR39_INDEX)
    ADD HL,HL
    LD DE,VR40_COMPONENTS
    ADD HL,DE
    LD DE,(N39_R)
    LD (HL),E
    INC HL
    LD (HL),D
    LD HL,(VR39_INDEX)
    INC HL
    LD (VR39_INDEX),HL
    LD A,L
    CP 3
    JR C,hints40_version_component_next
    XOR A
    RET
hints40_version_accepted:
    LD A,(X32_OP+2)
    AND 2
    JP Z,run32_true
    ; A successful use VERSION is always executed with a suspended compiler.
    LD A,(VR40_COMPONENTS+4)
    LD (HH40_COPY_WATCH),A
    LD HL,(VR40_COMPONENTS)
    LD A,L
    LD HL,(VR40_COMPONENTS+2)
    LD H,A
    PUSH HL
    CALL exec32_mapping
    POP BC
    PUSH HL
    PUSH BC
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    CALL compile32_view
    POP BC
    JP C,hints40_mapping_error
    LD HL,(CC40_VERSION)
    LD A,H
    CP 5
    JR C,hints40_version_permitted
    LD A,L
    CP 10
    JR C,hints40_version_permitted
    OR A
    SBC HL,BC
    JR Z,hints40_version_permitted
    LD A,B
    CP 5
    JR C,hints40_version_check_old
    LD A,C
    CP 39
    LD A,53
    JP NC,hints40_version_error
hints40_version_check_old:
    LD HL,(CC40_VERSION)
    LD A,L
    CP 39
    LD A,54
    JP NC,hints40_version_error
    LD A,L
    CP 11
    JR C,hints40_version_permitted
    LD A,B
    CP 5
    JR C,hints40_version_downgrade
    LD A,C
    CP 11
    JR NC,hints40_version_permitted
hints40_version_downgrade:
    LD A,55
    JP hints40_version_error
hints40_version_permitted:
    LD (CC40_VERSION),BC
    CALL warning41_version
    JP C,hints40_version_error
    ; B=major, C=minor. A boolean D selects default strict state.
    LD D,0
    LD A,B
    CP 5
    JR C,hints40_version_strict
    LD A,C
    CP 11
    JR C,hints40_version_strict
    INC D
hints40_version_strict:
    LD HL,CC32_HINTS
    BIT 5,(HL)
    JR NZ,hints40_version_subs
    RES 1,(HL)
    LD A,D
    OR A
    JR Z,hints40_version_subs
    SET 1,(HL)
hints40_version_subs:
    BIT 6,(HL)
    JR NZ,hints40_version_vars
    INC HL
    RES 1,(HL)
    LD A,D
    OR A
    JR Z,hints40_version_subs_done
    SET 1,(HL)
hints40_version_subs_done:
    DEC HL
hints40_version_vars:
    BIT 7,(HL)
    JR NZ,hints40_version_bundle
    INC HL
    RES 2,(HL)
    LD A,D
    OR A
    JR Z,hints40_version_vars_done
    SET 2,(HL)
hints40_version_vars_done:
    DEC HL
hints40_version_bundle:
    LD D,0
    LD A,B
    CP 5
    JR C,hints40_bundle_ready
    LD A,C
    CP 9
    JR C,hints40_bundle_ready
    JR NZ,hints40_bundle_one
    LD A,(HH40_COPY_WATCH)
    CP 5
    JR C,hints40_bundle_ready
hints40_bundle_one:
    INC D
    LD A,C
    CP 11
    JR C,hints40_bundle_ready
    INC D
    CP 15
    JR C,hints40_bundle_ready
    INC D
    CP 23
    JR C,hints40_bundle_ready
    INC D
    CP 27
    JR C,hints40_bundle_ready
    INC D
    CP 35
    JR C,hints40_bundle_ready
    INC D
    CP 37
    JR C,hints40_bundle_ready
    INC D
    CP 39
    JR C,hints40_bundle_ready
    INC D
    CP 41
    JR C,hints40_bundle_ready
    INC D
hints40_bundle_ready:
    LD A,D
    ADD A,A
    ADD A,A
    LD E,A
    LD A,(CC32_HINTS+3)
    AND 195
    OR E
    LD (CC32_HINTS+3),A
    LD HL,CC32_HINTS+1
    RES 3,(HL)
    LD A,D
    CP 2
    JR C,hints40_bundle_encoding
    SET 3,(HL)
hints40_bundle_encoding:
    DEC HL
    RES 4,(HL)
    LD A,D
    CP 9
    JR C,hints40_version_done
    SET 4,(HL)
hints40_version_done:
    POP HL
    CALL exec32_map
    JP run32_true
hints40_version_error:
    SCF
    JP hints40_mapping_error

; A live imported GV permits an unqualified package variable under strict.
; Canonical names are unit literals; this lookup does not create a GV.
CC40_PRESENT EQU 0xCD79
hints40_imported_variable:
    XOR A
    LD (CC40_PRESENT),A
    LD HL,(NS32_SYMBOL_RAW)
    LD DE,(NS32_SYMBOL_RAW+2)
    LD A,1
    CALL namespace32_name
    RET C
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD HL,0
    LD (GS32_BORROWED_GV),HL
    LD (GS32_BORROWED_GV+2),HL
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL hv32_get
    RET C
    LD HL,(GS32_BORROWED_GV)
    LD DE,(GS32_BORROWED_GV+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,hints40_not_imported
    LD A,1
    LD (CC40_PRESENT),A
    CALL sv32_view
    RET C
    LD DE,28
    ADD HL,DE
    LD A,(CC32_SYMBOL_SIGIL)
    SRL A
    LD B,A
    LD A,1
    INC B
hints40_import_mask:
    DEC B
    JR Z,hints40_import_mask_ready
    ADD A,A
    JR hints40_import_mask
hints40_import_mask_ready:
    AND (HL)
    RET NZ
    CALL hints56_synthetic_global
    RET C
    OR A
    JR Z,hints40_no_declaration
    XOR A
    LD (CC40_PRESENT),A
    RET
hints40_not_imported:
    ; A declared global can already exist in the compiler before runtime.
    LD HL,(CC32_SYMBOL_GLOBAL)
    LD DE,(CC32_SYMBOL_GLOBAL+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,hints40_no_declaration
    CALL binding32_view
    RET C
    LD DE,25
    ADD HL,DE
    LD A,(HL)
    OR A
    JR NZ,hints40_no_declaration
    LD A,1
    LD (CC40_PRESENT),A
hints40_no_declaration:
    XOR A
    RET

hints56_synthetic_global:
    ; Unqualified lexical lookup does not find the canonical global name.
    ; Resolve it explicitly (mode 2 bypasses strict checking) before reading
    ; its compiler-only recovery mark. This path is already an error path.
    CALL symbol32_qualified
    RET C
    CALL binding32_view
    RET C
    LD DE,25
    ADD HL,DE
    LD A,(HL)
    OR A
    RET

prototype42_capture_name:
    LD HL,CC32_FN_NAME
    LD DE,M32_FUNCTION_NAME
    LD BC,4
    LDIR
    LD A,(CC32_MODULE)
    LD (M32_FLAGS),A
    RET
