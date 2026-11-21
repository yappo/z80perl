; Managed value storage shared by compiler and language execution.
; SV32: tag:u8 flags:u8 reserved:u16 refcount:u32 payload:u32 start:u32
; length:u32 aux:u32 class-or-release-link:u32 tag-specific:u32 (32 bytes).
; PV aux owns its optional numeric cache; +28 holds regex position state.
; IDs and owners are u32. Compact IV uses 2 bytes; IV64/UV64/NV use 8.
; retain/release preserve DE:HL, IX/IY; view maps window A and returns HL.
; Public views must not survive another value view or value destruction.

V32_NAMESPACE EQU 0xE140
V32_ARGUMENT EQU 0xE150
V32_PENDING EQU 0xE154
V32_ACTIVE EQU 0xE158
V32_DRAIN_ERROR EQU 0xE159
V32_DROPPING EQU 0xE15C
V32_TARGET EQU 0xE160
V32_NUMBER EQU 0xE164
V32_TEMP EQU 0xE168
V32_ERRNO EQU 0xE16C
V32_FRESH_VIEW EQU 0xE16E
V32_ZERO EQU 0xE180
V32_BYTES EQU 32
V32_IV64 EQU 15
V32_UV64 EQU 16
V32_NV EQU 17
V32_IV EQU 1
V32_PV EQU 2
V32_RV EQU 8
V32_SUBSTR EQU 9
V32_GV EQU 11

sv32_new:
    PUSH IX
    LD IX,V32_NAMESPACE
    CALL record_new
    JR C,sv32_new_done
    PUSH DE
    PUSH HL
    ; record_new just returned this live descriptor. No intervening call
    ; can allocate, free or remap it before initialization.
    LD HL,(RC_DESC)
    LD A,L
    OUT (0x94),A
    LD A,H
    OUT (0x95),A
    LD HL,(RC_DESC+2)
    LD DE,0xA000
    ADD HL,DE
    LD (V32_FRESH_VIEW),HL
    LD DE,4
    ADD HL,DE
    LD (HL),1
    POP HL
    POP DE
    XOR A
sv32_new_done:
    POP IX
    RET
sv32_raw_view:
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,sv32_raw_object
    LD HL,V32_ZERO
    LD BC,V32_BYTES
    XOR A
    RET
sv32_raw_object:
    LD B,H
    LD C,L
    LD A,L
    AND 63
    RRCA
    RRCA
    RRCA
    RRCA
    LD L,A
    AND 3
    ADD A,0xF1
    LD H,A
    LD A,L
    AND 0xF0
    LD L,A
    LD A,(HL)
    CP 0x40
    JR NZ,sv_lookup_normal
    INC L
    LD A,(HL)
    CP 0xE1
    JR NZ,sv_lookup_normal
    INC L
    LD A,(HL)
    CP C
    JR NZ,sv_lookup_normal
    INC L
    LD A,(HL)
    CP B
    JR NZ,sv_lookup_normal
    INC L
    LD A,(HL)
    CP E
    JR NZ,sv_lookup_normal
    INC L
    LD A,(HL)
    CP D
    JR NZ,sv_lookup_normal
    INC L
    LD A,(HL)
    OUT (0x94),A
    INC L
    LD A,(HL)
    OUT (0x95),A
    INC L
    LD A,(HL)
    INC L
    LD H,(HL)
    LD L,A
    LD BC,0xA000
    ADD HL,BC
    LD BC,V32_BYTES
    XOR A
    RET
sv_lookup_normal:
    LD H,B
    LD L,C
    PUSH IX
    LD IX,V32_NAMESPACE
    CALL record_view10
    POP IX
    RET
sv32_view:
    LD A,H
    OR L
    OR D
    OR E
    JR Z,sv32_raw_view
; Internal callers already excluded the shared undef ID. The ordinary
; object lookup and live-owner validation below still run in full.
sv32_view_nonzero:
    CALL sv32_raw_object
    RET C
    PUSH HL
    LD DE,4
    ADD HL,DE
    LD A,(HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    POP HL
    JR NZ,sv32_status_ok
    LD A,MM_E_FREE
    SCF
    RET
sv32_status_ok:
    XOR A
    RET

sv32_retain:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    PUSH DE
    PUSH HL
    CALL sv32_view_nonzero
    JR C,sv32_owner_return
    LD A,(HL)
    CP V32_CV
    JR NZ,sv32_retain_count
    CALL code42_stub_retain
    JR C,sv32_owner_return
    INC HL
    BIT 4,(HL)
    DEC HL
    JR Z,sv32_retain_count
    CALL cv35_before_retain
    JR C,sv32_owner_return
sv32_retain_count:
    LD DE,4
    ADD HL,DE
    PUSH HL
    LD A,(HL)
    INC HL
    AND (HL)
    INC HL
    AND (HL)
    INC HL
    AND (HL)
    CP 255
    POP HL
    JR Z,sv32_owner_overflow
    INC (HL)
    JR NZ,sv32_owner_success
    INC HL
    INC (HL)
    JR NZ,sv32_owner_success
    INC HL
    INC (HL)
    JR NZ,sv32_owner_success
    INC HL
    INC (HL)
sv32_owner_success:
    XOR A
sv32_owner_return:
    POP HL
    POP DE
    RET
sv32_owner_overflow:
    LD A,MM_E_OVERFLOW
    SCF
    JR sv32_owner_return

sv32_release:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    PUSH DE
    PUSH HL
    LD (V32_ARGUMENT),HL
    LD (V32_ARGUMENT+2),DE
    CALL sv32_release_inner
    JR sv32_owner_return
sv32_release_inner:
    CALL sv32_view_nonzero
    RET C
    LD DE,4
    ADD HL,DE
    PUSH HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD A,B
    OR C
    DEC BC
    JR NZ,sv32_release_store
    DEC DE
sv32_release_store:
    POP HL
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    LD (HL),E
    INC HL
    LD (HL),D
    LD A,B
    OR C
    OR D
    OR E
    JP NZ,sv35_release_live
    PUSH HL
    LD DE,17
    ADD HL,DE
    LD A,(HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    POP HL
    JP NZ,destroy35_release_and_queue
sv32_queue:
    PUSH HL
    LD DE,-7
    ADD HL,DE
    LD A,(HL)
    POP HL
    CP V32_GV
    JP Z,io49_release_gv
sv49_queue_ready:
    ; Refcount is zero. Link this record into a pending queue, then drain
    ; iteratively. Child release only enqueues while V32_ACTIVE is set.
    LD DE,17
    ADD HL,DE
    EX DE,HL
    LD HL,V32_PENDING
    LD BC,4
    LDIR
    ; DE now points to byte 28 of the linked record in window A.
    LD HL,V32_ARGUMENT
    LD A,(V32_ACTIVE)
    OR A
    JR Z,sv32_drain_start
    LD DE,V32_PENDING
    LD BC,4
    LDIR
    XOR A
    RET
sv32_drain_start:
    ; The first record is still mapped. Its successor is already in
    ; V32_PENDING. Further queued records must be looked up after callbacks.
    LD (V32_DRAIN_ERROR),A
    INC A
    LD (V32_ACTIVE),A
    PUSH DE
    LD DE,V32_DROPPING
    LD BC,4
    LDIR
    POP HL
    LD DE,-28
    ADD HL,DE
    JR sv32_drain_payload
sv32_drain:
    LD HL,(V32_PENDING)
    LD DE,(V32_PENDING+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,sv32_drain_done
    LD (V32_DROPPING),HL
    LD (V32_DROPPING+2),DE
    CALL sv32_raw_view
    RET C
    PUSH HL
    LD DE,24
    ADD HL,DE
    LD DE,V32_PENDING
    LD BC,4
    LDIR
    POP HL
sv32_drain_payload:
    LD A,(WR57_HEAD)
    LD B,A
    LD A,(WR57_HEAD+1)
    OR B
    LD B,A
    LD A,(WR57_HEAD+2)
    OR B
    LD B,A
    LD A,(WR57_HEAD+3)
    OR B
    CALL NZ,weak57_before_drop
    RET C
    CALL sv32_release_payload
    RET C
    PUSH IX
    LD IX,V32_NAMESPACE
    LD HL,(V32_DROPPING)
    LD DE,(V32_DROPPING+2)
    CALL record_delete
    POP IX
    RET C
    JR sv32_drain
sv32_drain_done:
    XOR A
    LD (V32_ACTIVE),A
    LD A,(V32_DRAIN_ERROR)
    OR A
    RET Z
    SCF
    RET
sv32_release_payload:
    LD A,(HL)
    CP V32_CAPTURE
    RET Z
    OR A
    RET Z
    CP V32_IV
    RET Z
    CP V32_DBARG
    JP Z,hints40_release
    CP V32_IV64
    RET Z
    CP V32_UV64
    RET Z
    CP V32_NV
    RET Z
    CP V32_CV
    JP Z,sv32_release_cv
    CP V32_PAD
    JP Z,sv32_release_pad
    CP V32_HV
    JP Z,sv32_release_hv
    CP V32_AV
    JP Z,sv32_release_av
    CP V32_REGEX
    JP Z,regex36_release
    CP V32_GV
    JP Z,glob32_release_payload
    CP V32_IO
    JP Z,io46_release
    CP V32_PV
    JR Z,sv32_release_pv
    CP V32_RV
    JP Z,weak57_release_rv
    CP V32_ALIAS
    JR Z,sv32_release_rv
    CP V32_RS
    JP Z,hints40_release
    CP V32_GLOBAL_PHASE
    JP Z,hints40_release
    CP V32_STATUS
    JP Z,hints40_release
    CP V32_FLUSH
    JP Z,hints40_release
    CP V32_LINE
    JP Z,hints40_release
    CP V32_ERRSTATE
    JP Z,hints40_release
    CP V32_WARNING
    JP Z,hints40_release
    CP V32_HINT
    JP Z,hints40_release
    CP V32_ALAST
    JP Z,alast42_release
    CP V32_POS
    JP Z,sv32_release_substr
    CP V32_SUBSTR
    JP Z,sv32_release_substr
    CP V32_HELEM
    JP Z,sv32_release_halias
    CP V32_HALIAS
    JP Z,sv32_release_halias
    LD A,MM_E_CORRUPT
    SCF
    RET
sv32_release_pv:
    JP nc39_release_pv
sv32_release_rv:
    LD DE,8
    ADD HL,DE
    JP sv32_clear_owner
; HL=view -> DE:HL=payload.
sv32_payload_id:
    LD DE,8
    ADD HL,DE
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD H,B
    LD L,C
    RET

; BC=16-bit IV -> DE:HL=new mutable SV ID.
sv32_make_iv:
    LD (V32_NUMBER),BC
    CALL sv32_new
    RET C
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_IV
    LD DE,8
    ADD HL,DE
    LD BC,(V32_NUMBER)
    LD (HL),C
    INC HL
    LD (HL),B
    POP HL
    POP DE
    XOR A
    RET
; DE:HL=referent SV ID. Retain first and undo that owner if record creation fails.
sv32_make_rv:
    LD (V32_TARGET),HL
    LD (V32_TARGET+2),DE
    CALL sv32_retain
    RET C
    CALL sv32_new
    JR C,sv32_rv_failed
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_RV
    CALL sv32_write_target
    POP HL
    POP DE
    XOR A
    RET
sv32_rv_failed:
    LD (V32_ERRNO),A
    LD HL,(V32_TARGET)
    LD DE,(V32_TARGET+2)
    CALL sv32_release
    LD A,(V32_ERRNO)
    SCF
    RET
; DE:HL=buffer ID. Retain the buffer; SV stores its complete length.
sv32_make_pv:
    LD (V32_TARGET),HL
    LD (V32_TARGET+2),DE
    CALL buf_retain
    RET C
    CALL sv32_new
    JR C,sv32_pv_failed
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_PV
    PUSH HL
    CALL sv32_write_target
    POP HL
    LD DE,16
    ADD HL,DE
    EX DE,HL
    LD HL,BF_CACHE+4
    LD BC,4
    LDIR
    POP HL
    POP DE
    XOR A
    RET
sv32_pv_failed:
    LD (V32_ERRNO),A
    LD HL,(V32_TARGET)
    LD DE,(V32_TARGET+2)
    CALL buf_release
    LD A,(V32_ERRNO)
    SCF
    RET
sv32_write_target:
    LD DE,8
    ADD HL,DE
    EX DE,HL
    LD HL,V32_TARGET
    LD BC,4
    LDIR
    RET

; Clear a stored strong owner before releasing it. The cell view expires
; inside release; no mapped address is retained across that call.
sv32_clear_owner:
    LD C,(HL)
    LD (HL),0
    INC HL
    LD B,(HL)
    LD (HL),0
    INC HL
    LD E,(HL)
    LD (HL),0
    INC HL
    LD D,(HL)
    LD (HL),0
    LD H,B
    LD L,C
    JP sv32_release
