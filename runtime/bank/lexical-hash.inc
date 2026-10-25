; %^H's global HV is a facade (flags bit 6). Its own vector is the runtime
; fallback; during compilation hash access selects CC40_HASH. Element SVs
; use dedicated magical scalars so retained references update saved hints.
CC40_HASH EQU 0xC5D0
CC40_SNAPSHOT EQU 0xC5D4
CC40_OLD EQU 0xC5DC
HH40_SOURCE EQU 0xEF48
HH40_DEST EQU 0xEF4C
HH40_VECTOR EQU 0xEF50
HH40_INDEX EQU 0xEF54
HH40_COUNT EQU 0xEF58
HH40_VALUE EQU 0xEF5C
hints40_hash_key:
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_length
    RET C
    LD A,D
    OR E
    OR H
    JP NZ,hints40_not_key
    LD A,L
    CP 2
    JP NZ,hints40_not_key
    LD HL,0
    LD (RG36_POS),HL
    LD (RG36_POS+2),HL
    CALL regex36_key_byte
    RET C
    CP 37
    JP NZ,hints40_not_key
    CALL regex36_key_byte
    RET C
    CP 8
    JP NZ,hints40_not_key
    LD A,1
    OR A
    RET
hints40_hash_new:
    CALL hints40_hash_key
    RET C
    PUSH AF
    CALL hv32_new
    POP BC
    RET C
    BIT 6,C
    RET NZ
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    INC HL
    SET 6,(HL)
    POP HL
    XOR A
    RET
; Borrowed current HV, or the facade's own vector when no compiler exists.
; Input DE:HL facade ID. Return DE:HL actual HV. Restore the C window.
hints40_hash_target:
    PUSH DE
    PUSH HL
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,hints40_hash_compiling
    POP HL
    POP DE
    XOR A
    RET
hints40_hash_compiling:
    POP BC
    POP BC
    CALL exec32_mapping
    PUSH HL
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    CALL compile32_view
    JP C,hints40_mapping_error
    LD HL,(CC40_HASH)
    LD DE,(CC40_HASH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,hints40_hash_ready
    CALL hv32_new
    JP C,hints40_mapping_error
    LD (CC40_HASH),HL
    LD (CC40_HASH+2),DE
hints40_hash_ready:
    POP BC
    PUSH DE
    PUSH HL
    LD H,B
    LD L,C
    CALL exec32_map
    POP HL
    POP DE
    XOR A
    RET
; hv32_load has validated the facade; preserve H32_ID and return its view.
hints40_hash_load:
    INC HL
    BIT 6,(HL)
    DEC HL
    RET Z
    LD HL,H32_ID
    LD DE,HH40_SOURCE
    LD BC,4
    LDIR
    LD HL,(H32_ID)
    LD DE,(H32_ID+2)
    CALL hints40_hash_target
    RET C
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    LD (H32_VECTOR),HL
    LD (H32_VECTOR+2),DE
    LD HL,HH40_SOURCE
    LD DE,H32_ID
    LD BC,4
    LDIR
    LD HL,(H32_ID)
    LD DE,(H32_ID+2)
    JP sv32_view
; Mark the compiler whose BEGIN/import is running. Preserve the caller's
; register values and window A, since HL can be an active scalar view.
hints40_mutating:
    PUSH AF
    INC HL
    BIT 6,(HL)
    DEC HL
    JR Z,hints40_mutating_done
    PUSH BC
    PUSH DE
    PUSH HL
    IN A,(0x94)
    LD L,A
    IN A,(0x95)
    LD H,A
    PUSH HL
    CALL exec32_mapping
    PUSH HL
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,hints40_mutating_runtime
    CALL compile32_view
    JR C,hints40_mutating_restore
    LD HL,CC32_HINTS+2
    SET 1,(HL)
    JR hints40_mutating_restore
hints40_mutating_runtime:
    LD HL,H40_RUNTIME_HINTS+2
    SET 1,(HL)
hints40_mutating_restore:
    POP HL
    CALL exec32_map
    POP HL
    LD A,L
    OUT (0x94),A
    LD A,H
    OUT (0x95),A
    POP HL
    POP DE
    POP BC
hints40_mutating_done:
    POP AF
    RET
; Whole-hash assignment must swap the actual compiler HV's vector.
hints40_exchange_target:
    XOR A
    LD (HE40_REPLACE),A
    PUSH DE
    PUSH HL
    CALL sv32_view
    JR C,hints40_exchange_return
    LD A,(HL)
    CP V32_HV
    JR NZ,hints40_exchange_unchanged
    INC HL
    LD A,(HL)
    AND 96
    DEC HL
    JR Z,hints40_exchange_unchanged
    LD (HE40_REPLACE),A
    BIT 6,A
    JR Z,hints40_exchange_unchanged
    POP HL
    POP DE
    JP hints40_hash_target
hints40_exchange_unchanged:
    XOR A
hints40_exchange_return:
    POP HL
    POP DE
    RET

HH40_COPY_WATCH EQU 0xEF43
; Clone a hints map and its scalar values. Keys are immutable buffers.
; A=1 marks the new values for live %^H; A=0 makes an ordinary snapshot.
hints40_hash_clone:
    LD (HH40_COPY_WATCH),A
    LD (HH40_SOURCE),HL
    LD (HH40_SOURCE+2),DE
    LD BC,0
    LD (HH40_DEST),BC
    LD (HH40_DEST+2),BC
    LD (HH40_VALUE),BC
    LD (HH40_VALUE+2),BC
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,hints40_clone_present
    JP hv32_new
hints40_clone_present:
    CALL hv32_load
    RET C
    LD HL,H32_VECTOR
    LD DE,HH40_VECTOR
    LD BC,4
    LDIR
    LD HL,(HH40_VECTOR)
    LD DE,(HH40_VECTOR+2)
    CALL vec_length
    RET C
    LD (HH40_COUNT),HL
    LD (HH40_COUNT+2),DE
    CALL hv32_new
    RET C
    LD (HH40_DEST),HL
    LD (HH40_DEST+2),DE
    LD HL,0
    LD (HH40_INDEX),HL
    LD (HH40_INDEX+2),HL
hints40_clone_next:
    LD HL,(HH40_INDEX)
    LD DE,(HH40_COUNT)
    OR A
    SBC HL,DE
    LD HL,(HH40_INDEX+2)
    LD DE,(HH40_COUNT+2)
    SBC HL,DE
    JR NC,hints40_clone_done
    LD HL,HH40_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(HH40_VECTOR)
    LD DE,(HH40_VECTOR+2)
    CALL vec_read
    JR C,hints40_clone_failed
    LD HL,VC_ITEM
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(H32_KEY)
    LD DE,(H32_KEY+2)
    PUSH DE
    PUSH HL
    LD HL,(VC_ITEM+4)
    LD DE,(VC_ITEM+6)
    CALL hints40_clone_scalar
    POP BC
    LD (H32_KEY),BC
    POP BC
    LD (H32_KEY+2),BC
    JR C,hints40_clone_failed
    LD (HH40_VALUE),HL
    LD (HH40_VALUE+2),DE
    LD (H32_VALUE),HL
    LD (H32_VALUE+2),DE
hints40_clone_store:
    LD A,(HH40_COPY_WATCH)
    OR A
    JR Z,hints40_clone_store_ready
    LD HL,(HH40_VALUE)
    LD DE,(HH40_VALUE+2)
    CALL hints40_element_new
    JR C,hints40_clone_failed
    PUSH DE
    PUSH HL
    LD HL,HH40_VALUE
    CALL sv32_clear_owner
    POP HL
    POP DE
    LD (HH40_VALUE),HL
    LD (HH40_VALUE+2),DE
    LD (H32_VALUE),HL
    LD (H32_VALUE+2),DE
hints40_clone_store_ready:
    LD HL,(HH40_DEST)
    LD DE,(HH40_DEST+2)
    CALL hv32_set
    JR C,hints40_clone_failed
    LD HL,HH40_VALUE
    CALL sv32_clear_owner
    JR C,hints40_clone_failed
    LD HL,HH40_INDEX
    CALL run32_inc_cell
    JR hints40_clone_next
hints40_clone_done:
    LD HL,(HH40_DEST)
    LD DE,(HH40_DEST+2)
    LD BC,0
    LD (HH40_DEST),BC
    LD (HH40_DEST+2),BC
    XOR A
    RET
hints40_clone_failed:
    PUSH AF
    LD HL,HH40_VALUE
    CALL sv32_clear_owner
    LD HL,HH40_DEST
    CALL sv32_clear_owner
    POP AF
    RET

; Location+24 owns a stable map. Element setters publish changed snapshots.
; A compiler owns its current map and one cached snapshot independently.
hints40_location:
    LD HL,(CC32_NODE+20)
    LD DE,(CC32_NODE+22)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL location32_view
    RET C
    LD DE,24
    ADD HL,DE
; HL is a validated location's saved-hash owner field. A location can be
; shared by several generated OPs. Its existing owner already protects an
; identical snapshot, including the empty (zero) snapshot.
hints40_location_owner:
    LD DE,CC40_SNAPSHOT
    LD B,4
hints40_location_compare:
    LD A,(DE)
    CP (HL)
    JR NZ,hints40_location_cached
    INC HL
    INC DE
    DJNZ hints40_location_compare
    XOR A
    RET
hints40_location_cached:
    LD HL,(CC40_SNAPSHOT)
    LD DE,(CC40_SNAPSHOT+2)
    CALL sv32_retain
    RET C
    LD HL,(CC32_NODE+20)
    LD DE,(CC32_NODE+22)
    CALL location32_view
    RET C
    LD DE,24
    ADD HL,DE
    CALL sv32_clear_owner
    RET C
    LD HL,(CC32_NODE+20)
    LD DE,(CC32_NODE+22)
    CALL location32_view
    RET C
    LD DE,24
    ADD HL,DE
    EX DE,HL
    LD HL,CC40_SNAPSHOT
    LD BC,4
    LDIR
    XOR A
    RET
; Scope vector width is 32. +16 owns the previous live hash and +20 the
; previous snapshot. The compiler keeps the newly cloned live state.
hints40_scope_enter:
    LD HL,(CC40_HASH)
    LD DE,(CC40_HASH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,hints40_scope_empty
    LD A,(CC32_HINTS+2)
    AND 2
    JR Z,hints40_scope_share
hints40_scope_clone:
    LD A,1
    CALL hints40_hash_clone
    RET C
    JR hints40_scope_have_new
hints40_scope_share:
    CALL sv32_retain
    RET C
    JR hints40_scope_have_new
hints40_scope_empty:
    LD HL,0
    LD DE,0
hints40_scope_have_new:
    PUSH DE
    PUSH HL
    LD HL,(CC40_SNAPSHOT)
    LD DE,(CC40_SNAPSHOT+2)
    CALL sv32_retain
    JR NC,hints40_scope_retained
    POP HL
    POP DE
    PUSH AF
    CALL sv32_release
    POP AF
    RET
hints40_scope_retained:
    LD HL,CC40_HASH
    LD DE,CC40_OLD
    LD BC,8
    LDIR
    POP HL
    POP DE
    LD (CC40_HASH),HL
    LD (CC40_HASH+2),DE
    LD HL,CC40_OLD
    LD DE,VC_ITEM+16
    LD BC,8
    LDIR
    LD HL,0
    LD (VC_ITEM+24),HL
    LD (VC_ITEM+26),HL
    LD (VC_ITEM+28),HL
    LD (VC_ITEM+30),HL
    XOR A
    RET
hints40_scope_rollback:
    PUSH AF
    CALL hints40_clear_current
    LD HL,CC40_OLD
    LD DE,CC40_HASH
    LD BC,8
    LDIR
    CALL hints40_scope_published
    POP AF
    RET
hints40_scope_published:
    LD HL,0
    LD (CC40_OLD),HL
    LD (CC40_OLD+2),HL
    LD (CC40_OLD+4),HL
    LD (CC40_OLD+6),HL
    XOR A
    RET
hints40_scope_leave:
    ; Without a saved HINT_LOCALIZE_HH, an inner write discards the old
    ; live map too. COPHH restoration remains independent of live %^H.
    LD A,(VC_ITEM+14)
    AND 2
    JR NZ,hints40_scope_keep_old
    LD A,(VC_ITEM+26)
    AND 2
    JR Z,hints40_scope_keep_old
    LD HL,VC_ITEM+16
    CALL sv32_clear_owner
    RET C
hints40_scope_keep_old:
    LD HL,(VC_ITEM+16)
    LD DE,(VC_ITEM+18)
    PUSH DE
    PUSH HL
    LD HL,(VC_ITEM+20)
    LD DE,(VC_ITEM+22)
    PUSH DE
    PUSH HL
    CALL hints40_clear_current
    POP HL
    POP DE
    LD (CC40_SNAPSHOT),HL
    LD (CC40_SNAPSHOT+2),DE
    POP HL
    POP DE
    LD (CC40_HASH),HL
    LD (CC40_HASH+2),DE
    XOR A
    RET
hints40_clear_current:
    LD HL,CC40_HASH
    CALL sv32_clear_owner
    RET C
    LD HL,CC40_SNAPSHOT
    JP sv32_clear_owner
hints40_destroy:
    LD HL,CC41_WARNING
    CALL sv32_clear_owner
    RET C
    CALL hints40_clear_current
    RET C
    LD HL,(CC32_SCOPES)
    LD DE,(CC32_SCOPES+2)
    CALL vec_length
    RET C
    LD (HH40_COUNT),HL
    LD (HH40_COUNT+2),DE
    LD HL,0
    LD (HH40_INDEX),HL
    LD (HH40_INDEX+2),HL
hints40_destroy_next:
    LD HL,(HH40_INDEX)
    LD DE,(HH40_COUNT)
    OR A
    SBC HL,DE
    LD HL,(HH40_INDEX+2)
    LD DE,(HH40_COUNT+2)
    SBC HL,DE
    RET NC
    LD HL,HH40_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(CC32_SCOPES)
    LD DE,(CC32_SCOPES+2)
    CALL vec_read
    RET C
    LD HL,(VC_ITEM+16)
    LD DE,(VC_ITEM+18)
    PUSH DE
    PUSH HL
    LD HL,(VC_ITEM+20)
    LD DE,(VC_ITEM+22)
    PUSH DE
    PUSH HL
    LD HL,(VC_ITEM+28)
    LD DE,(VC_ITEM+30)
    CALL sv32_release
    POP HL
    POP DE
    CALL NC,sv32_release
    POP HL
    POP DE
    RET C
    CALL sv32_release
    RET C
    LD HL,HH40_INDEX
    CALL run32_inc_cell
    JR hints40_destroy_next

hints40_drop_location:
    PUSH DE
    PUSH HL
    CALL location32_view
    JR C,hints40_drop_location_return
    LD DE,24
    ADD HL,DE
    CALL sv32_clear_owner
hints40_drop_location_return:
    POP HL
    POP DE
    RET

; Read the suspended caller's OP snapshot, then restore the child's compiler.
; Ordinary require does not invoke this helper and starts with empty hints.
hints40_eval_seed:
    CALL exec32_mapping
    PUSH HL
    LD HL,(EV38_EXEC)
    LD DE,(EV38_EXEC+2)
    CALL exec32_view
    JP C,hints40_mapping_error
    LD HL,(X32_OP+20)
    LD DE,(X32_OP+22)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,hints40_eval_empty
    CALL location32_view
    JP C,hints40_mapping_error
    LD DE,16
    ADD HL,DE
    LD DE,HH40_COUNT
    LD BC,4
    LDIR
    LD DE,W41_EVAL
    LD BC,4
    LDIR
    LD DE,HH40_SOURCE
    LD BC,4
    LDIR
    LD E,(HL)
    INC HL
    LD D,(HL)
    POP HL
    PUSH DE
    CALL exec32_map
    POP DE
    LD (CC40_VERSION),DE
    LD HL,(W41_EVAL)
    LD DE,(W41_EVAL+2)
    CALL sv32_retain
    RET C
    LD (CC41_WARNING),HL
    LD (CC41_WARNING+2),DE
    LD HL,HH40_COUNT
    LD DE,CC32_HINTS
    LD BC,4
    LDIR
    LD HL,(HH40_SOURCE)
    LD DE,(HH40_SOURCE+2)
    CALL sv32_retain
    RET C
    LD (CC40_SNAPSHOT),HL
    LD (CC40_SNAPSHOT+2),DE
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD A,1
    CALL hints40_hash_clone
    RET C
    LD (CC40_HASH),HL
    LD (CC40_HASH+2),DE
    XOR A
    RET
hints40_eval_empty:
    POP HL
    JP exec32_map

; COPHH stores only undef, integer or string. NV and reference values are
; stringified when the snapshot is made; a live hash clone retains SV types.
hints40_clone_scalar:
    XOR A
    CALL alias32_resolve
    RET C
    LD A,(HH40_COPY_WATCH)
    OR A
    JP NZ,sv32_clone
    PUSH DE
    PUSH HL
    CALL sv32_view
    JR C,hints40_clone_scalar_return
    LD A,(HL)
    CP 0
    JR Z,hints40_clone_scalar_plain
    CP V32_IV
    JR Z,hints40_clone_scalar_plain
    CP V32_IV64
    JR Z,hints40_clone_scalar_plain
    CP V32_UV64
    JR Z,hints40_clone_scalar_plain
    CP V32_PV
    JR Z,hints40_clone_scalar_plain
    POP HL
    POP DE
    JP scalar32_string
hints40_clone_scalar_plain:
    POP HL
    POP DE
    JP sv32_clone
hints40_clone_scalar_return:
    POP HL
    POP DE
    RET
