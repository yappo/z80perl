; B4 HV storage. A vector of {key-buffer-id:u32, value-sv-id:u32} owns both.
; H32_KEY is a canonical immutable byte buffer ID, not a mutable source SV.
; Perl stringification and slicing create that key before entering this layer.
; new -> DE:HL=HV ID; get/exists/set/delete(DE:HL=HV ID, H32_KEY), set also
; takes H32_VALUE. get borrows its value; delete transfers the removed owner.
; Iteration follows the stored vector; deletion preserves its order.
V32_HV EQU 6
H32_ID EQU 0xE300
H32_VECTOR EQU 0xE304
H32_KEY EQU 0xE308
H32_VALUE EQU 0xE30C
H32_INDEX EQU 0xE310
H32_LENGTH EQU 0xE314
H32_KEY_LENGTH EQU 0xE318
H32_OLD_KEY EQU 0xE31C
H32_OLD_VALUE EQU 0xE320
H32_FOUND EQU 0xE324
H32_ERRNO EQU 0xE325
H40_FLAGS EQU 0xE326
; Borrowed only during one synchronous find. No allocation/callback occurs
; between entries, so the vector's buffer and physical page cannot move.
H49_SCAN_BUFFER EQU 0xE328
H49_SCAN_PAGE EQU 0xE32C
H49_SCAN_BASE EQU 0xE32E
H32_DROP_VECTOR EQU 0xE330
H32_DROP_INDEX EQU 0xE334
H32_DROP_COUNT EQU 0xE338
H32_NEW_LENGTH EQU 0xE33C

hv32_new:
    LD BC,8
    CALL vec_new
    RET C
    LD (H32_VECTOR),HL
    LD (H32_VECTOR+2),DE
    CALL sv32_new
    JR C,hv32_new_failed
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_HV
    LD DE,8
    ADD HL,DE
    EX DE,HL
    LD HL,H32_VECTOR
    LD BC,4
    LDIR
    POP HL
    POP DE
    XOR A
    RET
hv32_new_failed:
    LD (H32_ERRNO),A
    LD HL,(H32_VECTOR)
    LD DE,(H32_VECTOR+2)
    CALL vec_delete
    LD A,(H32_ERRNO)
    SCF
    RET
hv32_load:
    LD (H32_ID),HL
    LD (H32_ID+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_HV
    JP NZ,av32_type_error
    INC HL
    LD A,(HL)
    LD (H40_FLAGS),A
    DEC HL
    PUSH HL
    CALL sv32_payload_id
    LD (H32_VECTOR),HL
    LD (H32_VECTOR+2),DE
    POP HL
    INC HL
    BIT 6,(HL)
    DEC HL
    RET Z
    JP hints40_hash_load
hv32_mutable:
    CALL hv32_load
    RET C
    INC HL
    BIT 7,(HL)
    DEC HL
    JR NZ,hv32_readonly
    INC HL
    BIT 6,(HL)
    DEC HL
    CALL NZ,hints40_mutating
    XOR A
    RET
hv32_readonly:
    LD A,V32_E_READONLY
    SCF
    RET
hv32_length:
    CALL hv32_load
    RET C
    LD HL,(H32_VECTOR)
    LD DE,(H32_VECTOR+2)
    JP vec_length
hv32_find:
    CALL hv32_load
    RET C
hv32_find_loaded:
    LD HL,(H32_KEY)
    LD DE,(H32_KEY+2)
    CALL buf_length
    RET C
    LD (H32_KEY_LENGTH),HL
    LD (H32_KEY_LENGTH+2),DE
    LD HL,(H32_VECTOR)
    LD DE,(H32_VECTOR+2)
    CALL vec_length
    RET C
    LD (H32_LENGTH),HL
    LD (H32_LENGTH+2),DE
    LD HL,VC_CACHE+8
    LD DE,H49_SCAN_BUFFER
    LD BC,4
    LDIR
    LD HL,(VC_CACHE+12)
    LD DE,8
    OR A
    SBC HL,DE
    JP NZ,av32_type_error
    LD HL,0
    LD (H32_INDEX),HL
    LD (H32_INDEX+2),HL
    XOR A
    LD (H32_FOUND),A
hv32_find_loop:
    LD HL,(H32_INDEX)
    LD DE,(H32_LENGTH)
    OR A
    SBC HL,DE
    LD HL,(H32_INDEX+2)
    LD DE,(H32_LENGTH+2)
    SBC HL,DE
    JP NC,hv32_not_found
    CALL hv49_scan_entry
    RET C
    LD HL,VC_ITEM
    LD DE,H32_OLD_KEY
    LD BC,8
    LDIR
    LD HL,(H32_OLD_KEY)
    LD DE,(H32_OLD_KEY+2)
    CALL buf_length
    RET C
    LD BC,(H32_KEY_LENGTH)
    OR A
    SBC HL,BC
    JR NZ,hv32_find_next
    EX DE,HL
    LD BC,(H32_KEY_LENGTH+2)
    OR A
    SBC HL,BC
    JR NZ,hv32_find_next
    LD HL,H32_KEY
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,H32_OLD_KEY
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_SRC_POS),HL
    LD (BF_SRC_POS+2),HL
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    LD HL,H32_KEY_LENGTH
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL buf_compare
    RET C
    OR A
    JR NZ,hv32_find_next
    LD A,1
    LD (H32_FOUND),A
    XOR A
    RET
hv32_find_next:
    LD HL,(H32_INDEX)
    INC HL
    LD (H32_INDEX),HL
    LD A,H
    OR L
    JP NZ,hv32_find_loop
    LD HL,(H32_INDEX+2)
    INC HL
    LD (H32_INDEX+2),HL
    JP hv32_find_loop
hv32_not_found:
    XOR A
    RET
; Eight-byte HV rows cannot straddle a 4 KiB page. Resolve a page only
; at each 512th row, and remap it after key comparison used window D.
hv49_scan_entry:
    LD HL,(H32_INDEX)
    LD A,L
    OR A
    JR NZ,hv49_scan_mapped
    BIT 0,H
    JR NZ,hv49_scan_mapped
    LD DE,(H32_INDEX+2)
    LD B,3
hv49_scan_offset:
    ADD HL,HL
    RL E
    RL D
    JP C,buf_overflow
    DJNZ hv49_scan_offset
    LD (BF_POS),HL
    LD (BF_POS+2),DE
    LD HL,(H49_SCAN_BUFFER)
    LD DE,(H49_SCAN_BUFFER+2)
    CALL buf_page
    RET C
    LD (H49_SCAN_PAGE),HL
    LD (H49_SCAN_BASE),DE
hv49_scan_mapped:
    LD HL,(H49_SCAN_PAGE)
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,(H32_INDEX)
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD A,H
    AND 15
    OR 0xD0
    LD H,A
    LD DE,(H49_SCAN_BASE)
    ADD HL,DE
    LD DE,VC_ITEM
    LD BC,8
    LDIR
    XOR A
    RET
hv32_read_entry:
    LD HL,H32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(H32_VECTOR)
    LD DE,(H32_VECTOR+2)
    JP vec_read
hv32_get:
    CALL global32_is_table
    RET C
    JR Z,hv32_raw_get
    LD A,0
    JP global32_access
hv32_raw_get:
    CALL hv32_find
    RET C
    LD A,(H32_FOUND)
    OR A
    JP Z,av32_absent
    LD HL,(H32_OLD_VALUE)
    LD DE,(H32_OLD_VALUE+2)
    JP hash40_watch_element
hv32_exists:
    CALL global32_is_table
    RET C
    JR Z,hv32_raw_exists
    LD A,4
    JP global32_access
hv32_raw_exists:
    CALL hv32_find
    RET C
    LD A,(H32_FOUND)
    OR A
    RET
hv32_ensure:
    CALL global32_is_table
    RET C
    JP Z,stash42_ensure
    LD A,2
    JP global32_access
hv32_raw_ensure:
    CALL hv32_mutable
    RET C
    ; mutable already selected and validated the actual vector (including
    ; the %^H facade). Search once, without reloading the same HV.
    CALL hv32_find_loaded
    RET C
    LD A,(H32_FOUND)
    OR A
    JR Z,hv32_ensure_new
    LD HL,(H32_OLD_VALUE)
    LD DE,(H32_OLD_VALUE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,hv32_ensure_new
    JP hash40_watch_element
hv32_ensure_new:
    CALL sv32_new
    RET C
    LD (H32_VALUE),HL
    LD (H32_VALUE+2),DE
    PUSH DE
    PUSH HL
    ; sv32_new only allocates an undef SV: no callbacks or hash changes.
    ; The lookup result and vector are still valid, including a slot holding
    ; the shared undef ID 0 which must be replaced with a mutable scalar.
    CALL hv32_store_found
    LD (H32_ERRNO),A
    POP HL
    POP DE
    CALL sv32_release
    LD A,(H32_ERRNO)
    OR A
    JP Z,hash40_watch_element
    SCF
    RET
hv32_set:
    CALL global32_is_table
    RET C
    JP Z,stash42_set
    LD A,1
    JP global32_access
hv32_raw_set:
    CALL hv32_mutable
    RET C
    CALL hv32_find_loaded
    RET C
hv32_store_found:
    LD HL,(H32_VALUE)
    LD DE,(H32_VALUE+2)
    CALL sv32_retain
    RET C
    LD A,(H32_FOUND)
    OR A
    JR NZ,hv32_replace
    LD HL,(H32_KEY)
    LD DE,(H32_KEY+2)
    CALL buf_retain
    JP C,hv32_value_rollback
    LD HL,(H32_LENGTH)
    LD DE,(H32_LENGTH+2)
    INC HL
    LD A,H
    OR L
    JR NZ,hv32_grow_count
    INC DE
    LD A,D
    OR E
    JR Z,hv32_count_overflow
hv32_grow_count:
    LD (VC_COUNT),HL
    LD (VC_COUNT+2),DE
    LD HL,(H32_VECTOR)
    LD DE,(H32_VECTOR+2)
    CALL vec_resize
    JR C,hv32_key_rollback
    LD HL,H32_KEY
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,H32_VALUE
    LD DE,VC_ITEM+4
    LD BC,4
    LDIR
    CALL hv32_write_entry
    JR C,hv32_key_rollback
    XOR A
    RET
hv32_replace:
    LD HL,H32_OLD_KEY
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,H32_VALUE
    LD DE,VC_ITEM+4
    LD BC,4
    LDIR
    CALL hv32_write_entry
    JR C,hv32_value_rollback
    LD HL,(H32_OLD_VALUE)
    LD DE,(H32_OLD_VALUE+2)
    JP sv32_release
hv32_write_entry:
    LD HL,H32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(H32_VECTOR)
    LD DE,(H32_VECTOR+2)
    JP vec_write
hv32_count_overflow:
    LD A,MM_E_OVERFLOW
hv32_key_rollback:
    LD (H32_ERRNO),A
    LD HL,(H32_KEY)
    LD DE,(H32_KEY+2)
    CALL buf_release
    LD A,(H32_ERRNO)
hv32_value_rollback:
    LD (H32_ERRNO),A
    LD HL,(H32_VALUE)
    LD DE,(H32_VALUE+2)
    CALL sv32_release
    LD A,(H32_ERRNO)
    SCF
    RET

hv32_delete:
    CALL global32_is_table
    RET C
    JP Z,stash42_delete
    LD A,3
    JP global32_access
hv32_raw_delete:
    CALL hv32_mutable
    RET C
    CALL hints40_hash_delete
    RET C
    CALL hv32_find_loaded
    RET C
    LD A,(H32_FOUND)
    OR A
    JP Z,av32_absent
    ; Move later entries left, transferring their owners without retaining.
    LD HL,(H32_LENGTH)
    LD DE,(H32_LENGTH+2)
    LD A,H
    OR L
    DEC HL
    JR NZ,hv32_delete_length
    DEC DE
hv32_delete_length:
    LD (H32_NEW_LENGTH),HL
    LD (H32_NEW_LENGTH+2),DE
    LD BC,(H32_INDEX)
    OR A
    SBC HL,BC
    PUSH HL
    EX DE,HL
    LD BC,(H32_INDEX+2)
    SBC HL,BC
    EX DE,HL
    POP HL
    ; The vector width is 8; compute remaining byte count using checked helper.
    CALL vec_bytes
    RET C
    LD (BF_COUNT),HL
    LD (BF_COUNT+2),DE
    LD HL,(H32_INDEX)
    LD DE,(H32_INDEX+2)
    CALL vec_bytes
    RET C
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),DE
    LD BC,8
    ADD HL,BC
    JR NC,hv32_delete_source
    INC DE
hv32_delete_source:
    LD (BF_SRC_POS),HL
    LD (BF_SRC_POS+2),DE
    LD HL,(VC_CACHE+8)
    LD DE,(VC_CACHE+10)
    LD (BF_SRC_ID),HL
    LD (BF_SRC_ID+2),DE
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    CALL buf_copy
    RET C
    LD HL,H32_NEW_LENGTH
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(H32_VECTOR)
    LD DE,(H32_VECTOR+2)
    CALL vec_resize
    RET C
    LD HL,(H32_OLD_KEY)
    LD DE,(H32_OLD_KEY+2)
    CALL buf_release
    RET C
    LD HL,(H32_OLD_VALUE)
    LD DE,(H32_OLD_VALUE+2)
    XOR A
    RET

sv32_release_hv:
    CALL package32_release_registry
    RET C
    CALL sv32_payload_id
    LD (H32_DROP_VECTOR),HL
    LD (H32_DROP_VECTOR+2),DE
    CALL vec_length
    RET C
    LD (H32_DROP_COUNT),HL
    LD (H32_DROP_COUNT+2),DE
    LD HL,0
    LD (H32_DROP_INDEX),HL
    LD (H32_DROP_INDEX+2),HL
hv32_drop_loop:
    LD HL,(H32_DROP_INDEX)
    LD DE,(H32_DROP_COUNT)
    OR A
    SBC HL,DE
    LD HL,(H32_DROP_INDEX+2)
    LD DE,(H32_DROP_COUNT+2)
    SBC HL,DE
    JP NC,hv32_drop_done
    LD HL,H32_DROP_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(H32_DROP_VECTOR)
    LD DE,(H32_DROP_VECTOR+2)
    CALL vec_chunk
    RET C
    PUSH HL
    LD HL,(H32_DROP_INDEX)
    ADD HL,BC
    LD (H32_DROP_INDEX),HL
    JR NC,hv32_drop_chunk
    LD HL,(H32_DROP_INDEX+2)
    INC HL
    LD (H32_DROP_INDEX+2),HL
hv32_drop_chunk:
    POP HL
hv32_drop_pair:
    PUSH BC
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
    INC HL
    PUSH HL
    LD H,B
    LD L,C
    CALL buf_release
    POP HL
    JR C,hv32_drop_error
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
    INC HL
    PUSH HL
    LD H,B
    LD L,C
    CALL sv32_release
    POP HL
    JR C,hv32_drop_error
    POP BC
    DEC BC
    LD A,B
    OR C
    JR NZ,hv32_drop_pair
    JP hv32_drop_loop
hv32_drop_error:
    POP BC
    RET
hv32_drop_done:
    LD HL,(H32_DROP_VECTOR)
    LD DE,(H32_DROP_VECTOR+2)
    JP vec_delete

; The ordinary hash path pays only a byte test, no bank call or extra view.
hash40_watch_element:
    LD A,(H40_FLAGS)
    AND 96
    RET Z
    JP hints40_watch_element
