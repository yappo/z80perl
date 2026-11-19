; Hash OPs use immutable canonical byte keys and collection/element IDs.
; Stored enumeration order is deterministic but is not a Perl order promise.
X32_HASH_VECTOR EQU 0xC100
X32_HASH_INDEX EQU 0xC104
X32_HASH_KEY EQU 0xC108
X32_HASH_VALUE EQU 0xC10C
X32_HASH_MODE EQU 0xC110
X40_HASH_HINT EQU 0xC111

run32_hash_read:
    LD A,V32_HV
    LD (X32_CONTAINER_TYPE),A
    XOR A
    JP run32_array_binding
run32_hash_write:
    LD A,V32_HV
    LD (X32_CONTAINER_TYPE),A
    LD A,1
    JP run32_array_binding
run32_hvref:
    LD A,V32_HV
    LD (X32_CONTAINER_TYPE),A
    JP run32_container_ref
run32_hash:
    LD A,(X32_OP)
    LD B,0
    CP 72
    JR C,run32_hash_mode
    LD B,1
    JR Z,run32_hash_mode
    LD B,2
run32_hash_mode:
    LD A,B
    LD (X32_HASH_MODE),A
    CALL run32_hash_read
    RET C
    CALL run32_list_context
    RET C
    JP Z,run32_array_number
    LD HL,X32_VALUES
    LD DE,X32_ENUM_STACK
    LD BC,4
    LDIR
run32_hash_enumerate:
    LD HL,(X32_ARRAY_LENGTH)
    LD DE,(X32_ARRAY_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    CALL hv32_load
    RET C
    LD A,(H40_FLAGS)
    AND 96
    LD (X40_HASH_HINT),A
    LD HL,H32_VECTOR
    LD DE,X32_HASH_VECTOR
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_HASH_INDEX),HL
    LD (X32_HASH_INDEX+2),HL
run32_hash_next:
    LD HL,X32_HASH_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_HASH_VECTOR)
    LD DE,(X32_HASH_VECTOR+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,X32_HASH_KEY
    LD BC,8
    LDIR
    LD A,(X32_HASH_MODE)
    CP 2
    JR Z,run32_hash_value
    LD HL,(X32_HASH_KEY)
    LD DE,(X32_HASH_KEY+2)
    CALL unicode51_key_pv
    RET C
    CALL run32_enum_owned
    RET C
run32_hash_value:
    LD A,(X32_HASH_MODE)
    CP 1
    JR Z,run32_hash_advance
    ; values/foreach must expose the same magical slot as a keyed lookup.
    LD A,(X40_HASH_HINT)
    OR A
    JR Z,run40_hash_value_ready
    CALL run32_hash_query
    CALL hv32_get
    RET C
    LD (X32_HASH_VALUE),HL
    LD (X32_HASH_VALUE+2),DE
run40_hash_value_ready:
    LD HL,(X32_HASH_VALUE)
    LD DE,(X32_HASH_VALUE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,run32_hash_push
    LD A,(X32_OP+2)
    AND 2
    JR Z,run32_hash_push
    LD HL,X32_HASH_KEY
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    CALL alias32_hash
    RET C
    CALL run32_enum_owned
    JR run32_hash_advanced
run32_hash_push:
    CALL run32_enum_borrowed
run32_hash_advanced:
    RET C
run32_hash_advance:
    LD HL,X32_HASH_INDEX
    CALL run32_inc_cell
    RET C
    LD HL,(X32_HASH_INDEX)
    LD DE,(X32_ARRAY_LENGTH)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    JP NZ,run32_hash_next
    LD HL,(X32_HASH_INDEX+2)
    LD DE,(X32_ARRAY_LENGTH+2)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    JP NZ,run32_hash_next
    RET
run32_hash_key:
    CALL run32_pop_left
    RET C
    CALL scalar32_key
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    LD (X32_HASH_KEY),HL
    LD (X32_HASH_KEY+2),DE
    XOR A
    RET
run32_hash_query:
    LD HL,X32_HASH_KEY
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    RET
run32_hash_present:
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    CALL sv32_view
    RET C
    LD A,(HL)
    OR A
    RET
run32_helem:
    CALL run32_hash_key
    RET C
    LD A,(X32_OP+2)
    AND 3
    JR Z,run32_helem_read
    CALL run32_hash_write
    JR run32_helem_ready
run32_helem_read:
    CALL run32_hash_read
run32_helem_ready:
    RET C
    CALL run32_hash_present
    RET C
    JR NZ,run32_helem_alias
    LD HL,0
    LD DE,0
    JP run32_push_borrowed
run32_helem_alias:
    LD A,(X32_OP+2)
    AND 16
    CALL NZ,local32_hash_element
    RET C
    CALL run32_hash_query
    CALL alias32_hash
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD A,(X32_OP+2)
    AND 1
    JR NZ,run40_helem_write
    LD A,(X32_OP+2)
    AND 2
    ; Potential lvalues (arguments and substr) keep magical element identity.
    JR run32_helem_resolve
run40_helem_write:
    LD A,5
run32_helem_resolve:
    CALL alias32_resolve
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,run59_push_writable
    LD A,(X32_OP+2)
    AND 2
    JP Z,run32_push_borrowed
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    JP run32_push_borrowed
run32_exists:
    CALL run32_hash_key
    RET C
    CALL run32_hash_read
    RET C
    CALL run32_hash_present
    RET C
    JR Z,run32_exists_result
    CALL run32_hash_query
    CALL tie59_exists
    RET C
run32_exists_result:
    LD (X32_ORDER),A
    LD HL,X32_RESULT
    CALL run32_clear_owner
    RET C
    LD A,(X32_ORDER)
    JP run32_boolean
run32_delete:
    CALL run32_hash_key
    RET C
    CALL run32_hash_read
    RET C
    CALL run32_hash_present
    RET C
    JR NZ,run32_delete_value
    LD HL,0
    LD DE,0
    JR run32_delete_result
run32_delete_value:
    CALL run32_hash_query
    CALL tie59_delete
    RET C
run32_delete_result:
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD HL,X32_RESULT
    CALL run32_clear_owner
    RET C
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    LD BC,0
    LD (X32_EXTRA),BC
    LD (X32_EXTRA+2),BC
    JP run32_push_owned

run32_assign_hash:
    XOR A
    LD (X32_PACK_CLONE),A
    CALL run32_build_hash
    RET C
    JP run32_assign_replace_collection
; Build a private hash from [ASSIGN_RHS,ASSIGN_RHS_END). Assignment passes
; frozen values; anonymous hashes request scalar copies. RIGHT owns the
; hash, RESULT the canonical key, and EXTRA an in-flight value copy.
run32_build_hash:
    LD HL,X32_RIGHT
    CALL run32_clear_owner
    RET C
    CALL hv32_new
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
run32_assign_pair:
    LD HL,(X32_ASSIGN_RHS)
    LD DE,(X32_ASSIGN_RHS_END)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    JR NZ,run32_assign_key
    LD HL,(X32_ASSIGN_RHS+2)
    LD DE,(X32_ASSIGN_RHS_END+2)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    RET Z
run32_assign_key:
    CALL run32_rhs_next
    RET C
    CALL scalar32_key
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    LD (X32_HASH_KEY),HL
    LD (X32_HASH_KEY+2),DE
    CALL run32_rhs_next
    RET C
    XOR A
    CALL alias32_resolve
    RET C
    LD A,(X32_PACK_CLONE)
    OR A
    JR Z,run32_assign_hash_value
    CALL sv32_clone
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
run32_assign_hash_value:
    LD (H32_VALUE),HL
    LD (H32_VALUE+2),DE
    LD HL,X32_HASH_KEY
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL hv32_set
    RET C
    LD HL,X32_RESULT
    CALL run32_clear_owner
    RET C
    LD HL,X32_EXTRA
    CALL run32_clear_owner
    RET C
    JP run32_assign_pair
run32_assign_collect_hash:
    XOR A
    LD (X32_HASH_MODE),A
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    CALL hv32_length
    RET C
    LD (X32_ARRAY_LENGTH),HL
    LD (X32_ARRAY_LENGTH+2),DE
    CALL run32_hash_enumerate
    RET C
    JP run32_assign_collect
