; A %^H element is a magical scalar identity. It owns its ordinary scalar
; value and frozen key. Retained references keep both after hash deletion.
; Its setter updates the active compiler's COPHH equivalent, independently
; of which live hints hash currently occupies the global slot.
V32_HELEM EQU 19
HE40_VALUE EQU 0xEFA4
HE40_KEY EQU 0xEFA8
HE40_NEW EQU 0xEFAC
HE40_HASH EQU 0xEFB0
HE40_MODE EQU 0xEFB4
HE40_REPLACE EQU 0xEFB5

; Return an owned wrapper around borrowed DE:HL and H32_KEY.
hints40_element_new:
    LD (HE40_VALUE),HL
    LD (HE40_VALUE+2),DE
    CALL sv32_retain
    RET C
    LD HL,(H32_KEY)
    LD DE,(H32_KEY+2)
    LD (HE40_KEY),HL
    LD (HE40_KEY+2),DE
    CALL buf_retain
    JR C,hints40_element_value_rollback
    CALL sv32_new
    JR C,hints40_element_key_rollback
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_HELEM
    LD DE,8
    ADD HL,DE
    EX DE,HL
    LD HL,HE40_VALUE
    LD BC,8
    LDIR
    POP HL
    POP DE
    XOR A
    RET
hints40_element_key_rollback:
    PUSH AF
    LD HL,(HE40_KEY)
    LD DE,(HE40_KEY+2)
    CALL buf_release
    POP AF
hints40_element_value_rollback:
    PUSH AF
    LD HL,(HE40_VALUE)
    LD DE,(HE40_VALUE+2)
    CALL sv32_release
    POP AF
    RET
hints40_element_resolve:
    LD A,(L32_MODE)
    OR A
    JR Z,hints40_element_read
    LD HL,(L32_CURRENT)
    LD DE,(L32_CURRENT+2)
    XOR A
    RET
hints40_element_read:
    CALL sv32_payload_id
    XOR A
    JP alias32_resolve
hints40_element_write:
    ; Retain identity on the hardware stack while ordinary assignment uses
    ; V32_DEST_ID. No callback occurs within this synchronous setter.
    LD HL,(V32_DEST_ID)
    LD DE,(V32_DEST_ID+2)
    PUSH DE
    PUSH HL
    CALL sv32_view
    CALL NC,sv32_payload_id
    CALL NC,sv32_assign
    POP HL
    POP DE
    RET C
    PUSH DE
    PUSH HL
    CALL sv32_view
    JR C,hints40_element_write_return
    LD DE,8
    ADD HL,DE
    LD DE,HE40_VALUE
    LD BC,8
    LDIR
    XOR A
    CALL hints40_snapshot_change
hints40_element_write_return:
    POP HL
    POP DE
    RET

; Wrap an existing live-hash element on first access. Only hints hashes call
; this helper; ordinary HV reads do not allocate or enter this ROM bank.
hints40_watch_element:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    PUSH DE
    PUSH HL
    CALL sv32_view
    JR C,hints40_watch_existing
    LD A,(HL)
    CP V32_HELEM
    JR Z,hints40_watch_existing_ok
    POP HL
    POP DE
    LD BC,(H32_ID)
    PUSH BC
    LD BC,(H32_ID+2)
    PUSH BC
    CALL hints40_element_new
    POP BC
    LD (HE40_HASH+2),BC
    POP BC
    LD (HE40_HASH),BC
    RET C
    LD (HE40_NEW),HL
    LD (HE40_NEW+2),DE
    LD (H32_VALUE),HL
    LD (H32_VALUE+2),DE
    LD HL,HE40_KEY
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(HE40_HASH)
    LD DE,(HE40_HASH+2)
    CALL hv32_raw_set
    PUSH AF
    LD HL,(HE40_NEW)
    LD DE,(HE40_NEW+2)
    CALL sv32_release
    POP AF
    RET C
    LD HL,(HE40_NEW)
    LD DE,(HE40_NEW+2)
    XOR A
    RET
hints40_watch_existing_ok:
    XOR A
hints40_watch_existing:
    POP HL
    POP DE
    RET

; A=0 store, 1 delete. Borrowed HE40_KEY and HE40_VALUE. Snapshot clones
; contain only ordinary values; only mutation creates a new snapshot owner.
hints40_snapshot_change:
    LD (HE40_MODE),A
    CALL exec32_mapping
    PUSH HL
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,hints40_snapshot_runtime
    CALL compile32_view
    JP C,hints40_mapping_error
    LD HL,CC32_HINTS+2
    SET 1,(HL)
    LD HL,(CC40_SNAPSHOT)
    LD DE,(CC40_SNAPSHOT+2)
    XOR A
    CALL hints40_hash_clone
    JP C,hints40_mapping_error
    LD (HE40_HASH),HL
    LD (HE40_HASH+2),DE
    LD HL,HE40_KEY
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD A,(HE40_MODE)
    OR A
    JR NZ,hints40_snapshot_delete
    LD HL,(HE40_VALUE)
    LD DE,(HE40_VALUE+2)
    XOR A
    LD (HH40_COPY_WATCH),A
    CALL hints40_clone_scalar
    JR C,hints40_snapshot_failed
    LD (HE40_NEW),HL
    LD (HE40_NEW+2),DE
    LD (H32_VALUE),HL
    LD (H32_VALUE+2),DE
    ; Stringification can use hash scratch to find a class name.
    LD HL,HE40_KEY
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(HE40_HASH)
    LD DE,(HE40_HASH+2)
    CALL hv32_set
    PUSH AF
    LD HL,HE40_NEW
    CALL sv32_clear_owner
    POP AF
    JR C,hints40_snapshot_failed
    JR hints40_snapshot_publish
hints40_snapshot_delete:
    LD HL,(HE40_HASH)
    LD DE,(HE40_HASH+2)
    CALL hv32_delete
    CALL NC,sv32_release
    JR C,hints40_snapshot_failed
hints40_snapshot_publish:
    LD HL,CC40_SNAPSHOT
    CALL sv32_clear_owner
    JR C,hints40_snapshot_failed
    LD HL,HE40_HASH
    LD DE,CC40_SNAPSHOT
    LD BC,4
    LDIR
    LD HL,0
    LD (HE40_HASH),HL
    LD (HE40_HASH+2),HL
hints40_snapshot_runtime:
    POP HL
    CALL exec32_map
    XOR A
    RET
hints40_snapshot_failed:
    PUSH AF
    LD HL,HE40_HASH
    CALL sv32_clear_owner
    POP AF
    JP hints40_mapping_error

; Mutating a local %^H preserves element magic, but does not redirect the
; local HV to the active compiler's normal hash. Bit 5 marks that local HV.
hints40_local_hash:
    LD HL,(LC32_OLD)
    LD DE,(LC32_OLD+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_HV
    JR NZ,hints40_local_plain
    INC HL
    LD A,(HL)
    AND 96
    RET Z
    LD HL,(LC32_NEW)
    LD DE,(LC32_NEW+2)
    CALL sv32_view
    RET C
    INC HL
    SET 5,(HL)
hints40_local_plain:
    XOR A
    RET

; Called before physical deletion. Snapshot deletion is independent of
; whether the live hash still contains the key (e.g. a localized %^H).
hints40_hash_delete:
    LD A,(H40_FLAGS)
    AND 96
    RET Z
    LD HL,H32_KEY
    LD DE,HE40_KEY
    LD BC,4
    LDIR
    LD HL,(H32_ID)
    LD DE,(H32_ID+2)
    PUSH DE
    PUSH HL
    LD A,1
    CALL hints40_snapshot_change
    POP HL
    POP DE
    RET C
    PUSH DE
    PUSH HL
    LD HL,HE40_KEY
    LD DE,H32_KEY
    LD BC,4
    LDIR
    POP HL
    POP DE
    JP hv32_load

; Whole-hash replacement clears the COPHH equivalent and publishes the new
; values, even when the live target is a localized hash.
hints40_hash_replaced:
    LD A,(HE40_REPLACE)
    OR A
    RET Z
    CALL exec32_mapping
    PUSH HL
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,hints40_snapshot_runtime
    CALL compile32_view
    JP C,hints40_mapping_error
    LD HL,(CT32_TARGET)
    LD DE,(CT32_TARGET+2)
    XOR A
    CALL hints40_hash_clone
    JP C,hints40_mapping_error
    LD (HE40_HASH),HL
    LD (HE40_HASH+2),DE
    LD HL,CC32_HINTS+2
    SET 1,(HL)
    JR hints40_snapshot_publish

LC40_HINTS EQU 0xC728
; local $^H preserves magical access and saves the numeric compiler state in
; its existing local-save record, not in the shared magic scalar's payload.
hints40_local_scalar:
    LD HL,(LC32_OLD)
    LD DE,(LC32_OLD+2)
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_HINT
    JR Z,hints40_local_scalar_magic
    XOR A
    RET
hints40_local_scalar_magic:
    LD A,128
    LD (LC32_KIND),A
    CALL exec32_mapping
    PUSH HL
    CALL hints40_local_cell
    JP C,hints40_mapping_error
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    POP BC
    POP HL
    PUSH BC
    PUSH DE
    CALL exec32_map
    POP DE
    POP HL
    LD (LC40_HINTS),HL
    LD (LC40_HINTS+2),DE
    XOR A
    RET
hints40_local_cell:
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    LD A,H
    OR L
    OR D
    OR E
    LD HL,H40_RUNTIME_HINTS
    RET Z
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    CALL compile32_view
    LD HL,CC32_HINTS
    RET
hints40_local_zero:
    LD A,(LC32_KIND)
    CP 128
    JR Z,hints40_local_zero_magic
    XOR A
    RET
hints40_local_zero_magic:
    CALL exec32_mapping
    PUSH HL
    CALL hints40_local_cell
    JP C,hints40_mapping_error
    XOR A
    LD (HL),A
    INC HL
    LD (HL),A
    INC HL
    LD (HL),A
    INC HL
    LD (HL),A
    JP hints40_snapshot_runtime
hints40_local_restore:
    LD A,(VC_ITEM+20)
    CP 128
    JR Z,hints40_local_restore_magic
    XOR A
    RET
hints40_local_restore_magic:
    CALL exec32_mapping
    PUSH HL
    CALL hints40_local_cell
    JP C,hints40_mapping_error
    EX DE,HL
    LD HL,VC_ITEM+24
    LD BC,4
    LDIR
    JP hints40_snapshot_runtime

; local $^H{key} restores the element through its magic, while local %^H
; restores only the hash slot. Keep the caller's hash ABI across COPHH work.
hints40_local_element_set:
    PUSH DE
    PUSH HL
    CALL sv32_view
    JR C,hints40_local_element_return
    LD A,(HL)
    CP V32_HV
    JR NZ,hints40_local_element_plain
    INC HL
    LD A,(HL)
    AND 96
    JR Z,hints40_local_element_plain
    LD HL,H32_KEY
    LD DE,HE40_KEY
    LD BC,4
    LDIR
    LD HL,H32_VALUE
    LD DE,HE40_VALUE
    LD BC,4
    LDIR
    LD HL,(H32_KEY)
    LD DE,(H32_KEY+2)
    PUSH DE
    PUSH HL
    LD HL,(H32_VALUE)
    LD DE,(H32_VALUE+2)
    PUSH DE
    PUSH HL
    XOR A
    CALL hints40_snapshot_change
    POP HL
    POP DE
    LD (H32_VALUE),HL
    LD (H32_VALUE+2),DE
    POP HL
    POP DE
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    JR hints40_local_element_return
hints40_local_element_plain:
    XOR A
hints40_local_element_return:
    POP HL
    POP DE
    RET
