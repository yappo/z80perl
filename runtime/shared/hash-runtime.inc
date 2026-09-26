; HV uses the existing vector allocator: length is the number of SV IDs (2N).
; Keys and values are distinct owners. Enumeration order is not a language promise.
pp_hvref:
    BIT 2,(IX+1)
    JP Z,m17_hvref_ready
    CALL m3_target
    CALL pv_release_value
    LD B,6
    XOR A
m17_hvref_clear:
    LD (HL),A
    INC HL
    DJNZ m17_hvref_clear
m17_hvref_ready:
    CALL m17_hash_target
    LD HL,(AV_ID)
    CALL push_sv
    JP op_next
m17_hash_target:
    BIT 7,(IX+1)
    JP NZ,m18_indirect_container
    CALL m3_target
    LD (HL),SV_HV
    LD HL,(ASSIGN_TARGET)
    JP m14_av_read
pp_hash:
    LD A,0
    JP m17_enumerate
pp_keys:
    LD A,1
    JP m17_enumerate
pp_values:
    LD A,2
m17_enumerate:
    LD (HASH_MODE),A
    CALL m14_av_binding
    CALL m15_list_context
    JP NZ,m17_hash_list
    LD HL,(AV_LENGTH)
    SRL H
    RR L
    JP m3_push_number
m17_hash_list:
    LD HL,(AV_VECTOR)
    LD BC,(AV_LENGTH)
m17_enum_loop:
    LD A,B
    OR C
    JP Z,op_next
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH HL
    PUSH BC
    LD A,(HASH_MODE)
    CP 2
    JP Z,m17_enum_value
    EX DE,HL
    CALL m11_clone
    CALL push_owned_sv
m17_enum_value:
    POP BC
    POP HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH HL
    PUSH BC
    LD A,(HASH_MODE)
    CP 1
    JP Z,m17_enum_next
    EX DE,HL
    CALL push_sv
m17_enum_next:
    POP BC
    POP HL
    DEC BC
    DEC BC
    JP m17_enum_loop
; HASH_KEY is a borrowed immutable PV ID. AV_* is current HV. Returns HL value
; cell or 0. No insertion. AV_INDEX is the vector offset of the key ID.
m17_find:
    LD HL,(HASH_KEY)
    CALL m10_string_view
    LD (HASH_QUERY),HL
    LD (HASH_LENGTH),BC
    LD HL,(AV_VECTOR)
    LD (HASH_CURSOR),HL
    LD BC,(AV_LENGTH)
    LD (HASH_SCAN_LEFT),BC
    LD HL,0
    LD (AV_INDEX),HL
m17_find_loop:
    LD BC,(HASH_SCAN_LEFT)
    LD A,B
    OR C
    JP Z,m17_not_found
    LD HL,(HASH_CURSOR)
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL m10_string_view
    PUSH HL
    LD HL,(HASH_LENGTH)
    OR A
    SBC HL,BC
    POP HL
    JP NZ,m17_find_next
    LD DE,(HASH_QUERY)
m17_compare_bytes:
    LD A,B
    OR C
    JP Z,m17_found
    LD A,(DE)
    CP (HL)
    JP NZ,m17_find_next
    INC HL
    INC DE
    DEC BC
    JP m17_compare_bytes
m17_find_next:
    LD HL,(HASH_CURSOR)
    LD DE,4
    ADD HL,DE
    LD (HASH_CURSOR),HL
    LD HL,(AV_INDEX)
    INC HL
    INC HL
    LD (AV_INDEX),HL
    LD HL,(HASH_SCAN_LEFT)
    DEC HL
    DEC HL
    LD (HASH_SCAN_LEFT),HL
    JP m17_find_loop
m17_found:
    LD HL,(HASH_CURSOR)
    INC HL
    INC HL
    RET
m17_not_found:
    LD HL,0
    RET
; Find or create a value cell; new key retains HASH_KEY and new value owns undef.
m17_ensure:
    CALL m17_find
    LD A,H
    OR L
    RET NZ
    LD HL,(AV_LENGTH)
    INC HL
    INC HL
    PUSH HL
    CALL m14_av_reserve
    POP HL
    CALL m14_av_set_length
    CALL m14_av_cell
    LD DE,(HASH_KEY)
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    PUSH HL
    EX DE,HL
    CALL sv_retain
    CALL sv_alloc
    EX DE,HL
    POP HL
    LD (HL),E
    INC HL
    LD (HL),D
    DEC HL
    RET
; Convert the top owned key to an immutable string value, retaining stack ownership.
m17_key_from_stack:
    LD HL,1
    CALL m10_join
    CALL pop_sv
    LD (HASH_KEY),HL
    JP push_owned_sv
pp_helem:
    CALL m17_key_from_stack
    LD A,(IX+1)
    AND 3
    JP Z,m17_helem_read
    CALL m17_hash_target
    JP m17_helem_find
m17_helem_read:
    CALL m14_av_binding
m17_helem_find:
    BIT 0,(IX+1)
    CALL NZ,m17_ensure
    BIT 0,(IX+1)
    CALL Z,m17_find
    LD A,H
    OR L
    JP NZ,m17_helem_value
    BIT 1,(IX+1)
    JP NZ,m17_new_alias
    LD HL,0
    JP m17_key_result
m17_helem_value:
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
m17_key_result:
    CALL sv_retain
m17_key_owned_result:
    PUSH HL
    CALL pop_sv
    CALL sv_release
    POP HL
    CALL push_owned_sv
    JP op_next
pp_exists:
    CALL m17_key_from_stack
    CALL m14_av_binding
    CALL m17_find
    LD A,H
    OR L
    PUSH AF
    CALL pop_sv
    CALL sv_release
    POP AF
    JP m17_exists_boolean
pp_delete:
    CALL m17_key_from_stack
    CALL m14_av_binding
    CALL m17_find
    LD A,H
    OR L
    JP Z,m17_key_result
    LD E,(HL)
    INC HL
    LD D,(HL)
    PUSH DE
    LD HL,(HASH_CURSOR)
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL sv_release
    LD HL,(AV_LENGTH)
    DEC HL
    DEC HL
    CALL m14_av_set_length
    LD HL,(AV_LENGTH)
    LD DE,(AV_INDEX)
    OR A
    SBC HL,DE
    ADD HL,HL
    LD B,H
    LD C,L
    LD DE,(HASH_CURSOR)
    LD HL,4
    ADD HL,DE
    LD A,B
    OR C
    JP Z,m17_delete_moved
    LDIR
m17_delete_moved:
    XOR A
    LD (DE),A
    INC DE
    LD (DE),A
    INC DE
    LD (DE),A
    INC DE
    LD (DE),A
    POP HL
    JP m17_key_owned_result
; A nonzero / Z flag from exists -> Perl's canonical boolean.
m17_exists_boolean:
    JP Z,m4_compare_false
    JP m4_compare_true
; LASSIGN consumes frozen RHS pairs into a cleared HV. Odd final key gets undef.
m17_assign_hash:
    LD HL,(TARGET_ID)
    CALL m14_av_read
    LD HL,(AV_ADDR)
    CALL pv_release_value
    LD HL,(AV_ADDR)
    INC HL
    INC HL
    LD B,4
    XOR A
m17_assign_clear:
    LD (HL),A
    INC HL
    DJNZ m17_assign_clear
    LD HL,(TARGET_ID)
    CALL m14_av_read
m17_assign_pair:
    LD HL,(LIST_RHS)
    LD DE,(LIST_LHS)
    OR A
    SBC HL,DE
    JP Z,m14_assign_target_loop
    CALL m14_rhs_next
    CALL push_sv
    CALL m17_key_from_stack
    ; Conversion can resolve a deferred RHS and clobber AV scratch; reload it.
    LD HL,(TARGET_ID)
    CALL m14_av_read
    CALL m17_ensure
    LD E,(HL)
    INC HL
    LD D,(HL)
    PUSH DE
    CALL m14_rhs_next
    POP DE
    CALL m14_copy_value
    CALL pop_sv
    CALL sv_release
    JP m17_assign_pair
; Deferred hash alias owns the HV and a snapshot of its key, not an entry address.
m17_new_alias:
    LD HL,(AV_ID)
    LD (HASH_ID),HL
    CALL sv_retain
    LD HL,(HASH_KEY)
    CALL sv_retain
    CALL sv_alloc
    PUSH HL
    CALL resolve_sv_raw
    LD (HL),SV_HALIAS
    INC HL
    INC HL
    LD DE,(HASH_ID)
    CALL m11_write_word
    LD DE,(HASH_KEY)
    CALL m11_write_word
    POP HL
    JP m17_key_owned_result
m17_alias_parts:
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    LD (HASH_KEY),BC
    EX DE,HL
    JP m14_av_read
m17_read_alias:
    CALL m17_alias_parts
    CALL m17_find
    LD A,H
    OR L
    JP Z,m15_read_alias_missing_direct
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    JP resolve_sv
m15_read_alias_missing_direct:
    LD HL,SHARED_UNDEF
    RET
m17_write_alias:
    CALL m17_alias_parts
    CALL m17_ensure
    LD E,(HL)
    INC HL
    LD D,(HL)
    POP HL
    EX DE,HL
    RET
m17_release_alias:
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH HL
    EX DE,HL
    CALL sv_release
    POP HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL sv_release
    JP pv_owner_done
