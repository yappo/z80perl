; Optional open-addressed index, owned by vector descriptor +16 (flag bit 1).
; BUF header: count:u32, mask:u32, reserved:8; slots: hash:u32,row+1:u32.
; Dense rows retain their original order/owners. HX_NEW owns construction.
HX_BUF EQU 0xEB40
HX_NEW EQU 0xEB44
HX_OLD EQU 0xEB48
HX_MASK EQU 0xEB4C
HX_HASH EQU 0xEB50
HX_SLOT EQU 0xEB54
HX_COUNT EQU 0xEB58
HX_ROW EQU 0xEB5C
HX_POS EQU 0xEB60
HX_LEFT EQU 0xEB64
HX_KEY EQU 0xEB68
HX_QUERY EQU 0xEB6C
HX_LIMIT EQU 0xEB70
HX_MIX EQU 0xEB74
HX_SAVED_KEY EQU 0xEB78
HX_SAVED_INDEX EQU 0xEB7C
HX_ACTIVE EQU 0xEB84
HX_BYTES EQU 0xEB88

hx_record:
    PUSH IX
    LD IX,VC_NAMESPACE
    LD HL,(H32_VECTOR)
    LD DE,(H32_VECTOR+2)
    CALL record_view10
    POP IX
    RET
hx_load_owner:
    CALL hx_record
    RET C
    LD DE,16
    ADD HL,DE
    LD DE,HX_BUF
    LD BC,4
    LDIR
    RET
; A=1: index ready; A=0: dense search. Optional allocation can fail safely.
hx_prepare:
    XOR A
    LD (HX_ACTIVE),A
    LD HL,0
    LD (HX_NEW),HL
    LD (HX_NEW+2),HL
    LD HL,(H32_LENGTH+2)
    LD A,H
    OR L
    JR NZ,hx_large
    LD HL,(H32_LENGTH)
    LD DE,8
    OR A
    SBC HL,DE
    JR C,hx_absent
hx_large:
    CALL hx_key_hash
    JR C,hx_absent
    LD HL,HX_HASH
    LD DE,HX_QUERY
    LD BC,4
    LDIR
    CALL hx_load_owner
    RET C
    LD HL,(HX_BUF)
    LD DE,(HX_BUF+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,hx_build
    CALL hx_header
    RET C
    LD DE,HX_COUNT
    LD BC,4
    LDIR
    LD DE,HX_MASK
    LD BC,4
    LDIR
    LD HL,(HX_COUNT)
    LD DE,(H32_LENGTH)
    OR A
    SBC HL,DE
    JR NZ,hx_build
    LD HL,(HX_COUNT+2)
    LD DE,(H32_LENGTH+2)
    SBC HL,DE
    JR NZ,hx_build
    LD HL,(H32_LENGTH)
    LD DE,(H32_LENGTH+2)
    ADD HL,HL
    RL E
    RL D
    JR C,hx_absent
    LD BC,(HX_MASK)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(HX_MASK+2)
    SBC HL,BC
    JR NC,hx_build
hx_ready:
    LD A,1
    LD (HX_ACTIVE),A
    OR A
    RET
hx_absent:
    XOR A
    RET
hx_build:
    LD HL,H32_KEY
    LD DE,HX_SAVED_KEY
    LD BC,4
    LDIR
    LD HL,H32_INDEX
    LD DE,HX_SAVED_INDEX
    LD BC,4
    LDIR
    LD HL,HX_BUF
    LD DE,HX_OLD
    LD BC,4
    LDIR
    LD HL,16
    LD DE,0
hx_capacity:
    LD (HX_LIMIT),HL
    LD (HX_LIMIT+2),DE
    SRL D
    RR E
    RR H
    RR L
    ; half-capacity > length, with a 32-bit unsigned comparison.
    LD BC,(H32_LENGTH)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(H32_LENGTH+2)
    SBC HL,BC
    JR C,hx_capacity_grow
    OR E
    OR D
    OR H
    OR L
    JR NZ,hx_capacity_ready
hx_capacity_grow:
    LD HL,(HX_LIMIT)
    LD DE,(HX_LIMIT+2)
    ADD HL,HL
    RL E
    RL D
    JP C,hx_build_abandon
    JR hx_capacity
hx_capacity_ready:
    LD HL,(HX_LIMIT)
    LD DE,(HX_LIMIT+2)
    LD A,H
    OR L
    DEC HL
    JR NZ,hx_mask_ready
    DEC DE
hx_mask_ready:
    LD (HX_MASK),HL
    LD (HX_MASK+2),DE
    LD HL,(HX_LIMIT)
    LD DE,(HX_LIMIT+2)
    LD B,3
hx_size:
    ADD HL,HL
    RL E
    RL D
    JP C,hx_build_abandon
    DJNZ hx_size
    LD BC,16
    ADD HL,BC
    JR NC,hx_size_ready
    INC DE
    LD A,D
    OR E
    JP Z,hx_build_abandon
hx_size_ready:
    LD (HX_BYTES),HL
    LD (HX_BYTES+2),DE
    CALL buf_new
    JP C,hx_build_abandon
    LD (HX_NEW),HL
    LD (HX_NEW+2),DE
    LD (HX_BUF),HL
    LD (HX_BUF+2),DE
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    LD HL,0
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    XOR A
    LD (BF_FILL),A
    LD HL,HX_BYTES
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL buf_fill
    JP C,hx_build_abandon
    LD HL,0
    LD (H32_INDEX),HL
    LD (H32_INDEX+2),HL
hx_build_row:
    LD HL,(H32_INDEX)
    LD DE,(H32_LENGTH)
    OR A
    SBC HL,DE
    LD HL,(H32_INDEX+2)
    LD DE,(H32_LENGTH+2)
    SBC HL,DE
    JR NC,hx_publish
    CALL hv32_read_entry
    JP C,hx_build_abandon
    LD HL,VC_ITEM
    LD DE,H32_KEY
    LD BC,4
    LDIR
    CALL hx_key_hash
    JP C,hx_build_abandon
    CALL hx_start_slot
hx_build_probe:
    CALL hx_slot_view
    JP C,hx_build_abandon
    LD DE,4
    ADD HL,DE
    LD A,(HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    JR Z,hx_build_insert
    CALL hx_next_slot
    JR hx_build_probe
hx_build_insert:
    ; The empty row number was checked at offsets 4..7. Its page is
    ; still mapped and HL points at byte 7 of this same slot.
    LD DE,-7
    ADD HL,DE
    CALL hx_store_mapped
    JP C,hx_build_abandon
    LD HL,H32_INDEX
    CALL source32_increment
    JP C,hx_build_abandon
    JR hx_build_row
hx_publish:
    CALL hx_write_header
    JP C,hx_build_abandon
    CALL hx_record
    JP C,hx_build_abandon
    LD DE,14
    ADD HL,DE
    SET 1,(HL)
    INC HL
    INC HL
    EX DE,HL
    LD HL,HX_NEW
    LD BC,4
    LDIR
    LD HL,0
    LD (HX_NEW),HL
    LD (HX_NEW+2),HL
    LD HL,(HX_OLD)
    LD DE,(HX_OLD+2)
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,buf_release
    CALL hx_restore_query
    JP hx_ready
hx_build_abandon:
    LD HL,(HX_NEW)
    LD DE,(HX_NEW+2)
    LD BC,0
    LD (HX_NEW),BC
    LD (HX_NEW+2),BC
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,buf_release
    CALL hx_restore_query
    JP hx_absent
hx_restore_query:
    LD HL,HX_SAVED_KEY
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,HX_SAVED_INDEX
    LD DE,H32_INDEX
    LD BC,4
    LDIR
    LD HL,HX_QUERY
    LD DE,HX_HASH
    LD BC,4
    LDIR
    RET
hx_start_slot:
    LD HL,HX_HASH
    LD DE,HX_SLOT
    LD BC,4
    LDIR
hx_mask_slot:
    LD HL,HX_SLOT
    LD DE,HX_MASK
    LD B,4
hx_mask_byte:
    LD A,(DE)
    AND (HL)
    LD (HL),A
    INC HL
    INC DE
    DJNZ hx_mask_byte
    RET
hx_next_slot:
    LD HL,HX_SLOT
    CALL source32_increment
    JP hx_mask_slot
hx_slot_view:
    LD HL,(HX_SLOT)
    LD DE,(HX_SLOT+2)
    LD B,3
hx_slot_offset:
    ADD HL,HL
    RL E
    RL D
    DJNZ hx_slot_offset
    LD BC,16
    ADD HL,BC
    JR NC,hx_map
    INC DE
    JR hx_map
hx_header:
    LD HL,0
    LD DE,0
hx_map:
    LD (BF_POS),HL
    LD (BF_POS+2),DE
    LD HL,(HX_BUF)
    LD DE,(HX_BUF+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    XOR A
    RET
hx_store_slot:
    CALL hx_slot_view
    RET C
hx_store_mapped:
    EX DE,HL
    LD HL,HX_HASH
    LD BC,4
    LDIR
    LD HL,H32_INDEX
    LD BC,4
    LDIR
    EX DE,HL
    LD DE,-4
    ADD HL,DE
    JP source32_increment
hx_write_header:
    CALL hx_header
    RET C
    PUSH HL
    EX DE,HL
    LD HL,H32_LENGTH
    LD BC,4
    LDIR
    LD HL,HX_MASK
    LD BC,4
    LDIR
    POP HL
    XOR A
    RET
hx_find:
    CALL hx_start_slot
hx_probe:
    CALL hx_slot_view
    RET C
    LD DE,HX_MIX
    LD BC,4
    LDIR
    LD DE,HX_ROW
    LD BC,4
    LDIR
    LD HL,(HX_ROW)
    LD DE,(HX_ROW+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,hx_missing
    LD HL,HX_HASH
    LD DE,HX_MIX
    LD B,4
hx_compare_hash:
    LD A,(DE)
    CP (HL)
    JR NZ,hx_probe_next
    INC DE
    INC HL
    DJNZ hx_compare_hash
    LD HL,(HX_ROW)
    LD DE,(HX_ROW+2)
    LD A,H
    OR L
    DEC HL
    JR NZ,hx_row_ready
    DEC DE
hx_row_ready:
    LD (H32_INDEX),HL
    LD (H32_INDEX+2),DE
    CALL hv32_read_entry
    RET C
    LD HL,VC_ITEM
    LD DE,H32_OLD_KEY
    LD BC,8
    LDIR
    CALL unicode51_key_match
    RET C
    OR A
    JR NZ,hx_probe_next
    LD A,1
    LD (H32_FOUND),A
    XOR A
    RET
hx_probe_next:
    CALL hx_next_slot
    JR hx_probe
hx_missing:
    LD HL,H32_LENGTH
    LD DE,H32_INDEX
    LD BC,4
    LDIR
    XOR A
    LD (H32_FOUND),A
    RET
hx_appended:
    LD A,(HX_ACTIVE)
    OR A
    RET Z
    CALL hx_store_slot
    RET C
    CALL hx_write_header
    RET C
    ; Increment the count in the header whose bytes were just written.
    JP source32_increment
hx_vector_delete:
    LD A,(VC_CACHE+14)
    BIT 1,A
    RET Z
    PUSH IX
    LD IX,VC_NAMESPACE
    LD HL,(VC_ID)
    LD DE,(VC_ID+2)
    CALL record_view10
    POP IX
    RET C
    LD DE,16
    ADD HL,DE
    LD E,(HL)
    LD (HL),0
    INC HL
    LD D,(HL)
    LD (HL),0
    INC HL
    LD C,(HL)
    LD (HL),0
    INC HL
    LD B,(HL)
    LD (HL),0
    EX DE,HL
    LD D,B
    LD E,C
    JP buf_release
; djb2 over codepoints; fold upper bits for Perl's extended codepoints.
; Equal Latin-1 and UTF-8 names have equal hashes. Collisions compare fully.
hx_key_hash:
    LD HL,5381
    LD (HX_HASH),HL
    LD HL,0
    LD (HX_HASH+2),HL
    LD HL,(H32_KEY)
    LD DE,(H32_KEY+2)
    CALL buf_length
    RET C
    LD (HX_LEFT),HL
    LD (HX_LEFT+2),DE
    LD A,(BF_CACHE+20)
    AND V51_UTF8
    JP Z,hx_hash_bytes
    LD HL,(H32_KEY)
    LD DE,(H32_KEY+2)
    CALL unicode51_key_range
    RET C
hx_hash_char:
    CALL unicode51_next
    RET C
    OR A
    RET Z
    LD HL,U50_VALUE
    LD DE,U50_VALUE+4
    PUSH IX
    LD IX,HX_MIX
    LD B,4
hx_fold_char:
    LD A,(DE)
    XOR (HL)
    LD (IX+0),A
    INC HL
    INC DE
    INC IX
    DJNZ hx_fold_char
    POP IX
    CALL hx_hash_mix
    JR hx_hash_char
hx_hash_bytes:
    PUSH IX
    LD HL,0
    LD (HX_POS),HL
    LD (HX_POS+2),HL
    LD (HX_MIX),HL
    LD (HX_MIX+2),HL
hx_hash_chunk:
    LD HL,(HX_LEFT)
    LD DE,(HX_LEFT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,hx_hash_bytes_done
    LD HL,HX_POS
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(H32_KEY)
    LD DE,(H32_KEY+2)
    CALL buf_page
    JR C,hx_hash_bytes_done
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    PUSH HL
    POP IX
    LD HL,4096
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,(HX_LEFT+2)
    LD A,H
    OR L
    JR NZ,hx_hash_chunk_count
    LD HL,(HX_LEFT)
    OR A
    SBC HL,BC
    JR NC,hx_hash_chunk_count
    LD BC,(HX_LEFT)
hx_hash_chunk_count:
    LD HL,(HX_POS)
    ADD HL,BC
    LD (HX_POS),HL
    JR NC,hx_hash_pos_ready
    LD HL,(HX_POS+2)
    INC HL
    LD (HX_POS+2),HL
hx_hash_pos_ready:
    LD HL,(HX_LEFT)
    OR A
    SBC HL,BC
    LD (HX_LEFT),HL
    JR NC,hx_hash_byte
    LD HL,(HX_LEFT+2)
    DEC HL
    LD (HX_LEFT+2),HL
hx_hash_byte:
    LD A,(IX+0)
    INC IX
    LD (HX_MIX),A
    PUSH BC
    CALL hx_hash_mix
    POP BC
    DEC BC
    LD A,B
    OR C
    JR NZ,hx_hash_byte
    JR hx_hash_chunk
hx_hash_bytes_done:
    POP IX
    RET
hx_hash_mix:
    LD HL,(HX_HASH)
    LD DE,(HX_HASH+2)
hx_hash_shift:
    ADD HL,HL
    RL E
    RL D
    ADD HL,HL
    RL E
    RL D
    ADD HL,HL
    RL E
    RL D
    ADD HL,HL
    RL E
    RL D
    ADD HL,HL
    RL E
    RL D
    LD BC,(HX_HASH)
    ADD HL,BC
    EX DE,HL
    LD BC,(HX_HASH+2)
    ADC HL,BC
    EX DE,HL
    LD BC,(HX_MIX)
    ADD HL,BC
    LD (HX_HASH),HL
    EX DE,HL
    LD BC,(HX_MIX+2)
    ADC HL,BC
    LD (HX_HASH+2),HL
    RET
