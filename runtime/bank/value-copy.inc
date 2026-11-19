; Copying a scalar copies its payload attributes, never its owner count.
; clone(DE:HL source) returns a new mutable SV. clone_readonly returns a
; readonly scalar. assign(DE:HL destination, V32_SOURCE_ID) preserves the
; destination's identity/refcount and refuses readonly before any mutation.
; AV/HV/container copying is a separate operation; these are scalar helpers.
V32_SOURCE_ID EQU 0xE2B0
V32_DEST_ID EQU 0xE2B4
V32_COPY_CACHE EQU 0xE2C0
V32_COPY_ERRNO EQU 0xE2D8
V32_COPY_FLAGS EQU 0xE2D9
V32_OLD_CACHE EQU 0xE2E0

sv32_clone:
    XOR A
    JR sv32_clone_mode
sv32_clone_readonly:
    LD A,128
sv32_clone_mode:
    LD (V32_COPY_FLAGS),A
    CALL sv32_capture
    RET C
; Private continuation: V32_COPY_CACHE and V32_COPY_FLAGS are already set
; from a validated scalar. No owner has been retained for this copy yet.
sv55_clone_captured:
    CALL sv32_copy_retain
    RET C
    CALL sv32_new
    JR C,sv32_clone_rollback
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    CALL sv32_copy_into
    POP HL
    POP DE
    XOR A
    RET
sv32_clone_rollback:
    LD (V32_COPY_ERRNO),A
    LD HL,V32_COPY_CACHE
    CALL sv32_release_payload
    LD A,(V32_COPY_ERRNO)
    SCF
    RET
sv32_capture:
    CALL sv32_view
    RET C
    CALL sv32_scalar_tag
    RET C
    LD DE,V32_COPY_CACHE
    LD BC,24
    LDIR
    XOR A
    RET
sv32_scalar_tag:
    LD A,(HL)
    OR A
    RET Z
    CP V32_IV
    RET Z
    CP V32_IV64
    RET Z
    CP V32_UV64
    RET Z
    CP V32_NV
    RET Z
    CP V32_PV
    RET Z
    CP V32_GV
    RET Z
    CP V32_RV
    RET Z
    JP av32_type_error
sv32_copy_retain:
    LD A,(V32_COPY_CACHE)
    CP V32_GV
    JP Z,glob32_copy_retain
    CP V32_PV
    JR Z,sv32_copy_retain_pv
    CP V32_RV
    JR Z,sv32_copy_retain_rv
    XOR A
    RET
sv32_copy_retain_pv:
    LD HL,(V32_COPY_CACHE+8)
    LD DE,(V32_COPY_CACHE+10)
    CALL buf_retain
    RET C
    LD HL,(V32_COPY_CACHE+20)
    LD DE,(V32_COPY_CACHE+22)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL buf_retain
    RET NC
    PUSH AF
    LD HL,(V32_COPY_CACHE+8)
    LD DE,(V32_COPY_CACHE+10)
    CALL buf_release
    POP AF
    RET
sv32_copy_retain_rv:
    ; Copying a weak reference creates a strong reference, not a list member.
    XOR A
    LD (V32_COPY_CACHE+3),A
    LD HL,V32_COPY_CACHE+12
    LD B,12
weak57_clone_clear:
    LD (HL),A
    INC HL
    DJNZ weak57_clone_clear
    LD HL,(V32_COPY_CACHE+8)
    LD DE,(V32_COPY_CACHE+10)
    JP sv32_retain
; HL=destination view. Child owner was already retained. Copy only fields
; 0..3 and 8..23; refcount at 4 and class at 24 remain unchanged.
sv32_copy_into:
    PUSH HL
    EX DE,HL
    LD HL,V32_COPY_CACHE
    LD BC,4
    LDIR
    EX DE,HL
    LD DE,-3
    ADD HL,DE
    LD A,(HL)
    AND 15
    LD B,A
    LD A,(V32_COPY_FLAGS)
    OR B
    LD (HL),A
    LD DE,7
    ADD HL,DE
    EX DE,HL
    LD HL,V32_COPY_CACHE+8
    LD BC,16
    LDIR
    POP HL
    PUSH HL
    LD A,(HL)
    CP V32_PV
    LD A,0
    JR NZ,sv51_copy_attributes
    LD A,(V32_COPY_CACHE+3)
    AND 6
sv51_copy_attributes:
    INC HL
    INC HL
    INC HL
    LD (HL),A
    POP HL
    RET
sv32_assign:
    LD (V32_DEST_ID),HL
    LD (V32_DEST_ID+2),DE
    CALL sv32_view
    RET C
    INC HL
    BIT 7,(HL)
    DEC HL
    JR NZ,sv32_assign_readonly
    CALL inheritance34_mutating
    LD A,(HL)
    CP V32_GV
    JP Z,stash42_assign_glob
    CP V32_HALIAS
    JP Z,tie59_store
    CP V32_HELEM
    JP Z,hints40_element_write
    CP V32_RS
    JP Z,io47_rs_write
    CP V32_GLOBAL_PHASE
    JP Z,phase59_write
    CP V32_STATUS
    JP Z,status59_write
    CP V32_FLUSH
    JP Z,io58_flush_write
    CP V32_LINE
    JP Z,io47_line_write
    CP V32_ERRSTATE
    JP Z,errno42_write
    CP V32_WARNING
    JP Z,warning41_write
    CP V32_HINT
    JP Z,hints40_write
    CP V32_ALAST
    JP Z,alast42_write
    CP V32_POS
    JP Z,pos37_write
    CP V32_SUBSTR
    JP Z,substr32_write
    CALL sv32_scalar_tag
    RET C
    PUSH HL
    LD HL,(V32_DEST_ID)
    LD DE,(V32_SOURCE_ID)
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,(V32_DEST_ID+2)
    LD DE,(V32_SOURCE_ID+2)
    SBC HL,DE
    LD A,H
    OR L
    OR B
    OR C
    POP HL
    JP Z,sv37_self_assign
    LD DE,V32_OLD_CACHE
    LD BC,24
    LDIR
    LD HL,(V32_SOURCE_ID)
    LD DE,(V32_SOURCE_ID+2)
    CALL sv32_capture
    RET C
    CALL sv32_copy_retain
    RET C
    LD HL,(V32_DEST_ID)
    LD DE,(V32_DEST_ID+2)
    CALL sv32_view
    RET C
    CALL weak57_before_assign
    RET C
    LD A,(V32_OLD_CACHE+1)
    AND 48
    LD (V32_COPY_FLAGS),A
    CALL sv32_copy_into
    LD HL,V32_OLD_CACHE
    CALL sv32_release_payload
    RET C
    LD HL,(V32_DEST_ID)
    LD DE,(V32_DEST_ID+2)
    XOR A
    RET
sv32_assign_readonly:
    LD A,V32_E_READONLY
    SCF
    RET

sv37_self_assign:
    LD HL,(V32_DEST_ID)
    LD DE,(V32_DEST_ID+2)
    XOR A
    RET
