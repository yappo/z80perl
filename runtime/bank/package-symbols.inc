; The globals HV owns an index (prefix buffer -> ordinary package HV).
; Package entries own the SAME GVs as ordinary lookups. Parent package GVs
; point at child stashes. The main:: self entry is severed explicitly when
; the owning globals registry is destroyed; ordinary user cycles are unchanged.
; Scratch is resident because publication may also occur during compilation.
PG32_ACTIVE EQU 0xEF60
PG32_ERROR EQU 0xEF61
PG32_TABLE EQU 0xEF64
PG32_INDEX EQU 0xEF68
PG32_GV EQU 0xEF6C
PG32_FULL EQU 0xEF70
PG32_LENGTH EQU 0xEF74
PG32_SCAN EQU 0xEF78
PG32_LIMIT EQU 0xEF7C
PG32_SPLIT EQU 0xEF80
PG32_PART EQU 0xEF84
PG32_LOCAL EQU 0xEF88
PG32_NEW EQU 0xEF8C
PG32_PARENT EQU 0xEF90
PG32_BUFFER EQU 0xEF94
PG32_COUNT EQU 0xEF98
PG32_OFFSET EQU 0xEF9C
PG32_LAST EQU 0xEFA0

package32_new_registry:
    PUSH IY
    PUSH DE
    PUSH HL
    CALL hv32_new
    JR C,package32_registry_failed
    PUSH DE
    PUSH HL
    LD IY,0
    ADD IY,SP
    LD L,(IY+4)
    LD H,(IY+5)
    LD E,(IY+6)
    LD D,(IY+7)
    CALL sv32_view
    LD DE,12
    ADD HL,DE
    EX DE,HL
    PUSH IY
    POP HL
    LD BC,4
    LDIR
    POP HL
    POP DE
    POP HL
    POP DE
    POP IY
    XOR A
    RET
package32_registry_failed:
    POP HL
    POP DE
    PUSH AF
    CALL sv32_release
    POP AF
    POP IY
    RET
; Child release can remap the record window. Reacquire the dropping record.
package32_release_registry:
    CALL stash42_release_name
    RET C
    INC HL
    BIT 3,(HL)
    DEC HL
    RET Z
    CALL stash42_detach_registry
    RET C
    ; +16 borrows the root GV. Break only the registry-owned main:: cycle
    ; before releasing the index, without allocating or tracing user cycles.
    PUSH HL
    LD DE,16
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,package32_disconnect_root
    POP HL
    RET C
    LD HL,(V32_DROPPING)
    LD DE,(V32_DROPPING+2)
    CALL sv32_raw_view
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    CALL sv32_release
    RET C
    LD HL,(V32_DROPPING)
    LD DE,(V32_DROPPING+2)
    JP sv32_raw_view

package32_after_global:
    PUSH AF
    LD A,(PG32_ACTIVE)
    OR A
    JR NZ,package32_skip
    LD A,(GS32_CREATED)
    OR A
    JR Z,package32_skip
    POP AF
    LD HL,GS32_TABLE
    LD DE,PG32_TABLE
    LD BC,4
    LDIR
    LD HL,GS32_BORROWED_GV
    LD DE,PG32_GV
    LD BC,4
    LDIR
    LD HL,GS32_TABLE
    LD B,32
package32_save_global:
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH DE
    DJNZ package32_save_global
    LD A,1
    LD (PG32_ACTIVE),A
    CALL package32_publish
    PUSH AF
    CALL package32_clear
    POP BC
    LD (PG32_ERROR),BC
    LD HL,GS32_TABLE+63
    LD B,32
package32_restore_global:
    POP DE
    LD (HL),D
    DEC HL
    LD (HL),E
    DEC HL
    DJNZ package32_restore_global
    XOR A
    LD (PG32_ACTIVE),A
    LD BC,(PG32_ERROR)
    PUSH BC
    POP AF
    RET C
    LD A,(GS32_MODE)
    CP 7
    JR Z,package32_refresh_done
    CP 6
    JR Z,package32_refresh_done
    LD A,(GS32_SLOT)
    CP 2
    JR Z,package32_refresh_hash
package32_refresh_done:
    XOR A
    RET
package32_refresh_hash:
    LD HL,(GS32_BORROWED_GV)
    LD DE,(GS32_BORROWED_GV+2)
    CALL sv32_view
    RET C
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    PUSH DE
    PUSH HL
    LD HL,2
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    POP HL
    POP DE
    CALL av32_get
    RET C
    LD (GS32_RESULT),HL
    LD (GS32_RESULT+2),DE
    XOR A
    RET
package32_skip:
    POP AF
    RET
package32_publish:
    LD HL,(PG32_TABLE)
    LD DE,(PG32_TABLE+2)
    CALL sv32_view
    RET C
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    LD (PG32_INDEX),HL
    LD (PG32_INDEX+2),DE
package32_publish_next:
    LD HL,(PG32_GV)
    LD DE,(PG32_GV+2)
    CALL sv32_view
    RET C
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    LD (PG32_FULL),HL
    LD (PG32_FULL+2),DE
    CALL buf_length
    RET C
    LD (PG32_LENGTH),HL
    LD (PG32_LENGTH+2),DE
    LD (PG32_LIMIT),HL
    LD (PG32_LIMIT+2),DE
    LD A,H
    OR L
    OR D
    OR E
    JR Z,package32_root
    ; Exclude the final :: from the parent search for a package GV.
    LD A,H
    OR L
    DEC HL
    JR NZ,package32_last_byte
    DEC DE
package32_last_byte:
    LD (PG32_SCAN),HL
    LD (PG32_SCAN+2),DE
    CALL package32_read_byte
    RET C
    CP 58
    JR NZ,package32_split_begin
    LD HL,(PG32_LENGTH)
    LD DE,(PG32_LENGTH+2)
    LD BC,2
    OR A
    SBC HL,BC
    LD (PG32_LIMIT),HL
    EX DE,HL
    LD BC,0
    SBC HL,BC
    LD (PG32_LIMIT+2),HL
    ; Every package GV owns its package HV, including explicit *P:: reads.
package32_root:
    LD HL,PG32_FULL
    LD DE,H32_KEY
    LD BC,4
    LDIR
    CALL package32_stash
    RET C
    LD (PG32_PARENT),HL
    LD (PG32_PARENT+2),DE
    CALL package32_connect
    RET C
    LD HL,(PG32_LENGTH)
    LD DE,(PG32_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    CALL Z,package32_root_entry
    RET C
package32_split_begin:
    LD HL,0
    LD (PG32_SCAN),HL
    LD (PG32_SCAN+2),HL
    LD (PG32_SPLIT),HL
    LD (PG32_SPLIT+2),HL
package32_split_loop:
    LD HL,(PG32_SCAN)
    LD BC,(PG32_LIMIT)
    OR A
    SBC HL,BC
    JR NZ,package32_scan_more
    LD HL,(PG32_SCAN+2)
    LD BC,(PG32_LIMIT+2)
    SBC HL,BC
    JR Z,package32_split_ready
package32_scan_more:
    CALL package32_read_byte
    RET C
    LD (PG32_LAST),A
    LD HL,PG32_SCAN
    CALL source32_increment
    RET C
    LD A,(PG32_LAST)
    CP 58
    JR NZ,package32_split_loop
    LD HL,PG32_SCAN
    LD DE,PG32_SPLIT
    LD BC,4
    LDIR
    JR package32_split_loop
package32_split_ready:
    LD HL,PG32_LENGTH
    LD DE,PG32_COUNT
    LD BC,4
    LDIR
    LD HL,(PG32_LENGTH)
    LD DE,(PG32_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,PG32_SPLIT
    LD DE,PG32_COUNT
    LD BC,4
    LDIR
    LD HL,0
    LD (PG32_OFFSET),HL
    LD (PG32_OFFSET+2),HL
    CALL package32_slice
    RET C
    LD (PG32_PART),HL
    LD (PG32_PART+2),DE
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    CALL package32_stash
    RET C
    LD (PG32_PARENT),HL
    LD (PG32_PARENT+2),DE
    LD HL,PG32_SPLIT
    LD DE,PG32_OFFSET
    LD BC,4
    LDIR
    LD HL,(PG32_LENGTH)
    LD BC,(PG32_SPLIT)
    OR A
    SBC HL,BC
    LD (PG32_COUNT),HL
    LD HL,(PG32_LENGTH+2)
    LD BC,(PG32_SPLIT+2)
    SBC HL,BC
    LD (PG32_COUNT+2),HL
    CALL package32_slice
    RET C
    LD (PG32_LOCAL),HL
    LD (PG32_LOCAL+2),DE
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD HL,PG32_GV
    LD DE,H32_VALUE
    LD BC,4
    LDIR
    LD HL,(PG32_PARENT)
    LD DE,(PG32_PARENT+2)
    CALL hv32_raw_set
    RET C
    LD HL,(PG32_SPLIT)
    LD DE,(PG32_SPLIT+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    ; Build a canonical glob key for the parent without recursive publication.
    LD HL,PG32_PART
    LD DE,GS32_INPUT_KEY
    LD BC,4
    LDIR
    LD HL,PG32_SPLIT
    LD DE,GS32_LENGTH
    LD BC,4
    LDIR
    LD HL,0
    LD (GS32_OFFSET),HL
    LD (GS32_OFFSET+2),HL
    CALL global32_canonical_key
    RET C
    LD HL,GS32_CANON
    LD DE,PG32_BUFFER
    LD BC,4
    LDIR
    LD HL,0
    LD (GS32_CANON),HL
    LD (GS32_CANON+2),HL
    LD HL,PG32_BUFFER
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(PG32_TABLE)
    LD DE,(PG32_TABLE+2)
    CALL hv32_ensure
    RET C
    LD (PG32_GV),HL
    LD (PG32_GV+2),DE
    LD HL,(PG32_PARENT)
    LD DE,(PG32_PARENT+2)
    CALL package32_connect
    RET C
    CALL package32_clear
    RET C
    JP package32_publish_next
; H32_KEY borrowed; return borrowed package HV. Index owns created stashes.
package32_stash:
    LD HL,(PG32_INDEX)
    LD DE,(PG32_INDEX+2)
    CALL hv32_raw_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    CALL hv32_new
    RET C
    LD (PG32_NEW),HL
    LD (PG32_NEW+2),DE
    LD (H32_VALUE),HL
    LD (H32_VALUE+2),DE
    CALL stash42_mark
    RET C
    LD HL,(PG32_INDEX)
    LD DE,(PG32_INDEX+2)
    CALL hv32_raw_set
    RET C
    LD HL,(PG32_NEW)
    LD DE,(PG32_NEW+2)
    PUSH DE
    PUSH HL
    LD HL,PG32_NEW
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET
package32_connect:
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,(PG32_GV)
    LD DE,(PG32_GV+2)
    CALL sv32_view
    RET C
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    PUSH DE
    PUSH HL
    LD HL,2
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    POP HL
    POP DE
    JP av32_set
package32_read_byte:
    LD HL,PG32_SCAN
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(PG32_FULL)
    LD DE,(PG32_FULL+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    LD A,(HL)
    OR A
    RET
package32_slice:
    LD HL,(PG32_COUNT)
    LD DE,(PG32_COUNT+2)
    CALL buf_new
    RET C
    LD (PG32_BUFFER),HL
    LD (PG32_BUFFER+2),DE
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    LD HL,PG32_FULL
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,PG32_COUNT
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    LD HL,PG32_OFFSET
    LD DE,BF_SRC_POS
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    CALL buf_copy
    RET C
    LD HL,(PG32_BUFFER)
    LD DE,(PG32_BUFFER+2)
    LD BC,0
    LD (PG32_BUFFER),BC
    LD (PG32_BUFFER+2),BC
    XOR A
    RET
package32_clear:
    LD HL,PG32_NEW
    CALL sv32_clear_owner
    RET C
    LD HL,PG32_PART
    CALL global32_clear_buffer
    RET C
    LD HL,PG32_LOCAL
    CALL global32_clear_buffer
    RET C
    LD HL,PG32_BUFFER
    JP global32_clear_buffer

; A syntactic package-hash reference creates that stash, but ordinary
; hash-element existence queries remain non-creating reads.
package32_hash_mode:
    CP 2
    JR NZ,package32_hash_mode_done
    LD A,(GS32_MODE)
    OR A
    JR NZ,package32_hash_mode_done
    LD HL,(GS32_LENGTH)
    LD DE,(GS32_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,package32_hash_ensure
    ; The original key has a leading '%' so (name length) is its last byte.
    LD (BF_POS),HL
    LD (BF_POS+2),DE
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    LD A,(HL)
    CP 58
    JR NZ,package32_hash_mode_done
package32_hash_ensure:
    LD A,2
    LD (GS32_MODE),A
package32_hash_mode_done:
    XOR A
    RET

; A compiled package-variable spelling installs its glob and typed slot.
; Dynamic existence queries do not take this path. my bindings remain pads.
; Namespace scan storage is live in the parser, so preserve it around the
; registry operation. No parser frame or token is used as temporary memory.
package32_register_binding:
    LD A,(B32_FLAGS)
    AND 1
    RET Z
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,NS32_RAW
    LD B,43
package32_save_namespace:
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH DE
    DJNZ package32_save_namespace
    LD HL,CC32_NAME_BUFFER
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    CALL hv32_ensure
    CALL NC,warning56_once_registered
    PUSH AF
    POP BC
    LD (PG32_ERROR),BC
    LD HL,NS32_RAW+85
    LD B,43
package32_restore_namespace:
    POP DE
    LD (HL),D
    DEC HL
    LD (HL),E
    DEC HL
    DJNZ package32_restore_namespace
    LD BC,(PG32_ERROR)
    PUSH BC
    POP AF
    LD HL,(CC32_SYMBOL_BINDING)
    LD DE,(CC32_SYMBOL_BINDING+2)
    RET

package32_root_entry:
    LD HL,(PG32_TABLE)
    LD DE,(PG32_TABLE+2)
    CALL sv32_view
    RET C
    LD DE,16
    ADD HL,DE
    EX DE,HL
    LD HL,PG32_GV
    LD BC,4
    LDIR
    LD HL,6
    LD DE,0
    CALL buf_new
    RET C
    LD (PG32_PART),HL
    LD (PG32_PART+2),DE
    LD BC,0
    LD (BF_POS),BC
    LD (BF_POS+2),BC
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    EX DE,HL
    LD HL,package32_main_key
    LD BC,6
    LDIR
    LD HL,PG32_PART
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,PG32_GV
    LD DE,H32_VALUE
    LD BC,4
    LDIR
    LD HL,(PG32_PARENT)
    LD DE,(PG32_PARENT+2)
    JP hv32_raw_set
package32_main_key:
    DB "main::"
package32_disconnect_root:
    CALL sv32_view
    RET C
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    PUSH DE
    PUSH HL
    LD HL,0
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),HL
    LD (A32_INDEX+2),HL
    LD HL,2
    LD (A32_INDEX),HL
    POP HL
    POP DE
    JP av32_set

; A package declaration creates its stash even if it has no variables or
; subs. Preserve parser namespace scratch; use the prefix already interned
; by namespace32_set, and publish through the normal package-HV path.
package34_declare:
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,NS32_RAW
    LD B,43
package34_save:
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH DE
    DJNZ package34_save
    CALL package34_declare_inner
    PUSH AF
    POP BC
    LD (PG32_ERROR),BC
    LD HL,NS32_RAW+85
    LD B,43
package34_restore:
    POP DE
    LD (HL),D
    DEC HL
    LD (HL),E
    DEC HL
    DJNZ package34_restore
    LD BC,(PG32_ERROR)
    PUSH BC
    POP AF
    RET
package34_declare_inner:
    LD HL,0
    LD (NS32_RANGE+8),HL
    LD (NS32_RANGE+10),HL
    LD HL,(NS32_PREFIX)
    LD DE,(NS32_PREFIX+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,package34_size
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,NS32_RANGE
    LD BC,12
    LDIR
package34_size:
    LD HL,(NS32_RANGE+8)
    LD DE,(NS32_RANGE+10)
    INC HL
    LD A,H
    OR L
    JR NZ,package34_allocate
    INC DE
package34_allocate:
    CALL buf_new
    RET C
    PUSH DE
    PUSH HL
    LD (NS32_BUFFER),HL
    LD (NS32_BUFFER+2),DE
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    LD HL,0
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    LD (BF_COUNT+2),HL
    INC HL
    LD (BF_COUNT),HL
    LD A,37
    LD (BF_FILL),A
    CALL buf_fill
    JR C,package34_drop_key
    LD HL,(NS32_RANGE+8)
    LD DE,(NS32_RANGE+10)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,package34_ensure
    LD HL,NS32_RANGE
    CALL namespace32_copy_range
    LD HL,1
    LD (BF_DST_POS),HL
    LD HL,0
    LD (BF_DST_POS+2),HL
    CALL buf_copy
    JR C,package34_drop_key
package34_ensure:
    LD HL,NS32_BUFFER
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    CALL hv32_ensure
package34_drop_key:
    POP HL
    POP DE
    PUSH AF
    CALL buf_release
    POP AF
    RET
