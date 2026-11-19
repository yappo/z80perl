; Named sub lookup uses the execution environment's globals HV. Variable keys
; contain their sigil; function names are bare byte strings. An RV in this HV
; owns its CV/unit. The unit never points back to that live CV.
X32_NAMED_BOOT EQU 0xC234
N32_PENDING EQU 0xC238
N32_SEEDS EQU 0xC23C
N32_FUNCTIONS EQU 0xC240
N32_SCAN_INDEX EQU 0xC244
N32_DEFINITION EQU 0xC248
N32_NAME EQU 0xC24C
N32_VECTOR EQU 0xC250
N32_INDEX EQU 0xC254
N32_COUNT EQU 0xC258
N32_CV EQU 0xC25C
N32_CAPTURE_VECTOR EQU 0xC260
N32_CAPTURE_COUNT EQU 0xC264
N32_CAPTURE_INDEX EQU 0xC268
N32_BINDING EQU 0xC26C
N32_VALUE EQU 0xC270
N32_PARENT EQU 0xC274
N32_TARGET EQU 0xC278
N32_ERROR EQU 0xC27C
N32_PHASE_PASS EQU 0xC27D
X32_PENDING_PAD EQU 0xC280
X32_CALLEE_PENDING EQU 0xC284
MM_E_UNDEFINED_SUB EQU 24

; OP operand is a borrowed function metadata ID in the current unit. Runtime
; lookup by its name also sees later definitions from a different unit.
named32_lookup:
    LD HL,(X32_OP+16)
    LD DE,(X32_OP+18)
    CALL function32_read
    RET C
    LD HL,X32_UNIT_ID
    LD DE,FN32_UNIT
    LD BC,4
    LDIR
    CALL function32_check_owner
    RET C
    LD HL,FN32_CACHE+4
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(H32_KEY)
    LD DE,(H32_KEY+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,named32_undefined
    CALL named42_bound
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
named32_undefined:
    LD A,MM_E_UNDEFINED_SUB
    SCF
    RET
run32_coderef:
    CALL named32_lookup
    JR NC,run32_coderef_ready
    CP MM_E_UNDEFINED_SUB
    SCF
    RET NZ
    CALL code42_ensure_bound_code
    RET C
run32_coderef_ready:
    ; A code-reference expression gets its own scalar wrapper. Updating an
    ; argument made from that expression must not overwrite the named slot.
    CALL sv32_clone
    RET C
    JP run32_push_owned
run32_entersub:
    CALL run32_mark_top
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_CALL_BEGIN
    LD BC,4
    LDIR
    CALL named32_lookup
    JP NC,run32_call_value
    CP MM_E_UNDEFINED_SUB
    SCF
    RET NZ
    JP autoload35_named

; Prepare only the last complete definition of each name in this unit.
; This table is private until its CVs and captures have been constructed.
named32_prepare:
    LD A,(X32_NAMED_BOOT)
    OR A
    RET NZ
    LD HL,(X32_UNIT_ID)
    LD DE,(X32_UNIT_ID+2)
    CALL unit32_view
    RET C
    LD DE,44
    ADD HL,DE
    LD DE,N32_SCAN_INDEX
    LD BC,4
    LDIR
named32_scan:
    LD HL,(N32_SCAN_INDEX)
    LD BC,(X32_PUBLISHED)
    OR A
    SBC HL,BC
    LD HL,(N32_SCAN_INDEX+2)
    LD BC,(X32_PUBLISHED+2)
    SBC HL,BC
    JR NZ,named32_scan_new
    LD HL,(N32_SCAN_INDEX)
    LD BC,(X32_PUBLISHED)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    JP Z,named32_scan_done
named32_scan_new:
    LD HL,(N32_SCAN_INDEX)
    LD DE,(N32_SCAN_INDEX+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,named32_scan_done
    LD (N32_DEFINITION),HL
    LD (N32_DEFINITION+2),DE
    CALL function32_read
    JP C,named32_failed
    LD HL,FN32_CACHE+40
    LD DE,N32_SCAN_INDEX
    LD BC,4
    LDIR
    LD A,(FN32_CACHE+24)
    AND 9
    CP 8
    JR NZ,named32_scan
    LD HL,FN32_CACHE+4
    LD DE,N32_NAME
    LD BC,4
    LDIR
    LD HL,(N32_PENDING)
    LD DE,(N32_PENDING+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,named32_pending_exists
    CALL hv32_new
    JP C,named32_failed
    LD (N32_PENDING),HL
    LD (N32_PENDING+2),DE
named32_pending_exists:
    CALL named32_key
    LD HL,(N32_PENDING)
    LD DE,(N32_PENDING+2)
    CALL hv32_get
    JP C,named32_failed
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,named32_scan
    LD HL,(N32_DEFINITION)
    LD DE,(N32_DEFINITION+2)
    CALL cv32_from_function
    JP C,named32_failed
    LD (N32_CV),HL
    LD (N32_CV+2),DE
    CALL sv32_make_rv
    JP C,named32_failed
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD (H32_VALUE),HL
    LD (H32_VALUE+2),DE
    CALL named32_key
    LD HL,(N32_PENDING)
    LD DE,(N32_PENDING+2)
    CALL hv32_set
    JP C,named32_failed
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    JP C,named32_failed
    LD HL,N32_CV
    CALL sv32_clear_owner
    JP C,named32_failed
    JP named32_scan
named32_scan_done:
    LD HL,(N32_PENDING)
    LD DE,(N32_PENDING+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,named32_ready
    CALL pad32_new
    JP C,named32_failed
    LD (N32_SEEDS),HL
    LD (N32_SEEDS+2),DE
    CALL named32_capture_all
    JP C,named32_failed
    CALL named32_distribute_seeds
    JP C,named32_failed
    CALL named32_publish
    JP C,named32_failed
    CALL named32_cleanup
    RET C
named32_ready:
    LD HL,(X32_UNIT_ID)
    LD DE,(X32_UNIT_ID+2)
    CALL unit32_view
    RET C
    LD DE,44
    ADD HL,DE
    LD DE,X32_PUBLISHED
    LD BC,4
    LDIR
    LD A,1
    LD (X32_NAMED_BOOT),A
    XOR A
    RET
named32_key:
    LD HL,N32_NAME
    LD DE,H32_KEY
    LD BC,4
    LDIR
    RET
named32_failed:
    LD (N32_ERROR),A
    CALL named32_cleanup
    LD A,(N32_ERROR)
    SCF
    RET
named32_cleanup:
    LD HL,N32_VALUE
    CALL sv32_clear_owner
    RET C
    LD HL,N32_CV
    CALL sv32_clear_owner
    RET C
    LD HL,N32_SEEDS
    CALL sv32_clear_owner
    RET C
    LD HL,N32_PENDING
    JP sv32_clear_owner

; Iteration over either the pending HV or the temporary seed pad (width 8).
named32_iter_init:
    LD (N32_VECTOR),HL
    LD (N32_VECTOR+2),DE
    CALL vec_length
    RET C
    LD (N32_COUNT),HL
    LD (N32_COUNT+2),DE
    LD HL,0
    LD (N32_INDEX),HL
    LD (N32_INDEX+2),HL
    XOR A
    RET
named32_iter_read:
    LD HL,(N32_INDEX)
    LD BC,(N32_COUNT)
    OR A
    SBC HL,BC
    LD HL,(N32_INDEX+2)
    LD BC,(N32_COUNT+2)
    SBC HL,BC
    JR NC,named32_iter_end
    LD HL,N32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(N32_VECTOR)
    LD DE,(N32_VECTOR+2)
    CALL vec_read
    RET C
    LD A,1
    OR A
    RET
named32_iter_end:
    XOR A
    RET
named32_iter_next:
    LD HL,N32_INDEX
    JP call32_increment
named32_pending_iter:
    LD HL,(N32_PENDING)
    LD DE,(N32_PENDING+2)
    CALL hv32_load
    RET C
    LD HL,(H32_VECTOR)
    LD DE,(H32_VECTOR+2)
    JP named32_iter_init

named32_capture_all:
    CALL named32_pending_iter
    RET C
named32_capture_function:
    CALL named32_iter_read
    RET C
    OR A
    RET Z
    LD HL,(VC_ITEM+4)
    LD DE,(VC_ITEM+6)
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    CALL sv32_retain
    RET C
    LD (N32_CV),HL
    LD (N32_CV+2),DE
    CALL sv32_view
    RET C
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    CALL function32_read
    RET C
    LD HL,FN32_CACHE+20
    LD DE,N32_CAPTURE_VECTOR
    LD BC,4
    LDIR
    LD HL,(N32_CAPTURE_VECTOR)
    LD DE,(N32_CAPTURE_VECTOR+2)
    CALL vec_length
    RET C
    LD (N32_CAPTURE_COUNT),HL
    LD (N32_CAPTURE_COUNT+2),DE
    LD HL,0
    LD (N32_CAPTURE_INDEX),HL
    LD (N32_CAPTURE_INDEX+2),HL
named32_capture_binding:
    LD HL,(N32_CAPTURE_INDEX)
    LD BC,(N32_CAPTURE_COUNT)
    OR A
    SBC HL,BC
    LD HL,(N32_CAPTURE_INDEX+2)
    LD BC,(N32_CAPTURE_COUNT+2)
    SBC HL,BC
    JR NC,named32_capture_next_function
    LD HL,N32_CAPTURE_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(N32_CAPTURE_VECTOR)
    LD DE,(N32_CAPTURE_VECTOR+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,N32_BINDING
    LD BC,4
    LDIR
    CALL named32_capture_value
    RET C
    LD (N32_VALUE),HL
    LD (N32_VALUE+2),DE
    LD (C32_VALUE),HL
    LD (C32_VALUE+2),DE
    LD HL,N32_BINDING
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    LD HL,(N32_CV)
    LD DE,(N32_CV+2)
    CALL cv32_capture_add
    RET C
    LD HL,N32_VALUE
    CALL sv32_clear_owner
    RET C
    LD HL,N32_CAPTURE_INDEX
    CALL call32_increment
    JR named32_capture_binding
named32_capture_next_function:
    LD HL,N32_CV
    CALL sv32_clear_owner
    RET C
    CALL named32_iter_next
    JP named32_capture_function
; HL=CPU address of a u32 field -> DE:HL=its ID. No persistent raw view.
named32_read_id:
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
; Return an owned seed, shared for main/named owners and independent for an
; anonymous owner's lexical. AV/HV seeds have their actual container type.
named32_capture_value:
    LD HL,(N32_BINDING)
    LD DE,(N32_BINDING+2)
    CALL binding32_read
    RET C
    LD A,(B32_CACHE+12)
    AND 9
    JP NZ,mm_range
    LD HL,B32_CACHE+8
    LD DE,N32_PARENT
    LD BC,4
    LDIR
    LD HL,(N32_PARENT)
    LD DE,(N32_PARENT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,named32_capture_seed
    CALL function32_read
    RET C
    LD A,(FN32_CACHE+24)
    AND 1
    JP NZ,named32_new_seed
named32_capture_seed:
    LD HL,N32_BINDING
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    LD HL,(N32_SEEDS)
    LD DE,(N32_SEEDS+2)
    CALL pad32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,sv32_retain
    ; A previous publication or a BEGIN may already own this binding.
    LD HL,(X32_PHASE_SEEDS)
    LD DE,(X32_PHASE_SEEDS+2)
    CALL named32_existing_seed
    RET C
    JP NZ,sv32_retain
    LD HL,(N32_PARENT)
    LD DE,(N32_PARENT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,named32_allocate_seed
    LD HL,(X32_PENDING_PAD)
    LD DE,(X32_PENDING_PAD+2)
    CALL named32_existing_seed
    RET C
    JP NZ,sv32_retain
    ; A compile-time import can initialize a root lexical before its my OP.
    LD HL,(X32_PAD_ID)
    LD DE,(X32_PAD_ID+2)
    CALL named32_existing_seed
    RET C
    JR Z,named32_allocate_seed
    CALL sv32_retain
    JR named32_record_seed
named32_allocate_seed:
    CALL named32_new_seed
named32_record_seed:
    RET C
    LD (N32_VALUE),HL
    LD (N32_VALUE+2),DE
    LD (C32_VALUE),HL
    LD (C32_VALUE+2),DE
    LD HL,N32_BINDING
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    LD HL,(N32_SEEDS)
    LD DE,(N32_SEEDS+2)
    CALL pad32_set
    RET C
    LD HL,(N32_VALUE)
    LD DE,(N32_VALUE+2)
    ; Transfer this temporary owner to the capture loop's N32_VALUE cell.
    XOR A
    RET
; Test a borrowed pad for the binding. A nonzero result is borrowed.
named32_existing_seed:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL pad32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET
named32_new_seed:
    LD A,(B32_CACHE+12)
    AND 6
    CP 2
    JP Z,av32_new
    CP 4
    JP Z,hv32_new
    JP sv32_new

; Publish names after all CVs, captures and first-activation pads are ready.
named32_publish:
    CALL named32_pending_iter
    RET C
named32_publish_loop:
    CALL named32_iter_read
    RET C
    OR A
    RET Z
    LD HL,VC_ITEM
    LD DE,H32_KEY
    LD BC,8
    LDIR
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    CALL hv32_set
    RET C
    CALL named32_iter_next
    JR named32_publish_loop

named32_distribute_seeds:
    ; Give older nested declarations to parents completed in this batch.
    LD HL,(X32_PHASE_SEEDS)
    LD DE,(X32_PHASE_SEEDS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,named32_distribute_batch
    LD A,1
    LD (N32_PHASE_PASS),A
    CALL named32_distribute_pad
    RET C
named32_distribute_batch:
    XOR A
    LD (N32_PHASE_PASS),A
    LD HL,(N32_SEEDS)
    LD DE,(N32_SEEDS+2)
named32_distribute_pad:
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    CALL named32_iter_init
    RET C
named32_distribute_loop:
    CALL named32_iter_read
    RET C
    OR A
    RET Z
    LD HL,VC_ITEM
    LD DE,N32_BINDING
    LD BC,4
    LDIR
    LD HL,(VC_ITEM+4)
    LD DE,(VC_ITEM+6)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,named32_distribute_advance
    CALL sv32_retain
    RET C
    LD (N32_VALUE),HL
    LD (N32_VALUE+2),DE
    LD HL,(N32_BINDING)
    LD DE,(N32_BINDING+2)
    CALL binding32_read
    RET C
    LD HL,B32_CACHE+8
    LD DE,N32_PARENT
    LD BC,4
    LDIR
    LD HL,(N32_PARENT)
    LD DE,(N32_PARENT+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,named32_distribute_root
    CALL function32_read
    RET C
    LD HL,FN32_CACHE+4
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(N32_PENDING)
    LD DE,(N32_PENDING+2)
    CALL hv32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,named32_wait_for_parent
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    CALL sv32_retain
    RET C
    LD (N32_CV),HL
    LD (N32_CV+2),DE
    CALL sv32_view
    RET C
    LD DE,20
    ADD HL,DE
    LD DE,N32_PARENT
    LD B,4
named32_parent_matches:
    LD A,(DE)
    CP (HL)
    JR NZ,named32_distribute_next
    INC HL
    INC DE
    DJNZ named32_parent_matches
    LD DE,4
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,named32_distribute_target
    CALL pad32_new
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD HL,(N32_CV)
    LD DE,(N32_CV+2)
    CALL sv32_view
    RET C
    LD DE,28
    ADD HL,DE
    EX DE,HL
    LD HL,X32_RESULT
    LD BC,4
    LDIR
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    LD BC,0
    LD (X32_RESULT),BC
    LD (X32_RESULT+2),BC
    JR named32_distribute_target
named32_distribute_root:
    LD A,(N32_PHASE_PASS)
    OR A
    JR NZ,named32_distribute_next ; phase32_capture already installed the root
    LD HL,(X32_PENDING_PAD)
    LD DE,(X32_PENDING_PAD+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,named32_distribute_target
    CALL pad32_new
    RET C
    LD (X32_PENDING_PAD),HL
    LD (X32_PENDING_PAD+2),DE
named32_distribute_target:
    LD (N32_TARGET),HL
    LD (N32_TARGET+2),DE
    CALL named32_store_seed
    RET C
    LD HL,(N32_PARENT)
    LD DE,(N32_PARENT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,named32_parent_installed
    LD HL,X32_PAD_ID
    LD DE,N32_TARGET
    LD BC,4
    LDIR
    CALL named32_store_seed
    RET C
    JR named32_distribute_next
named32_parent_installed:
    LD A,(N32_PHASE_PASS)
    OR A
    JR Z,named32_distribute_next
    ; The parent's CV now owns the first-call slot. Drop the temporary owner.
    LD HL,N32_BINDING
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    LD HL,0
    LD (C32_VALUE),HL
    LD (C32_VALUE+2),HL
    LD HL,(X32_PHASE_SEEDS)
    LD DE,(X32_PHASE_SEEDS+2)
    CALL pad32_set
    RET C
    JR named32_distribute_next
named32_wait_for_parent:
    LD A,(N32_PHASE_PASS)
    OR A
    JR NZ,named32_distribute_next
    LD HL,(X32_PHASE_SEEDS)
    LD DE,(X32_PHASE_SEEDS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,named32_keep_nested
    CALL pad32_new
    RET C
    LD (X32_PHASE_SEEDS),HL
    LD (X32_PHASE_SEEDS+2),DE
named32_keep_nested:
    LD (N32_TARGET),HL
    LD (N32_TARGET+2),DE
    CALL named32_store_seed
    RET C
named32_distribute_next:
    LD HL,N32_CV
    CALL sv32_clear_owner
    RET C
    LD HL,N32_VALUE
    CALL sv32_clear_owner
    RET C
named32_distribute_advance:
    CALL named32_iter_next
    JP named32_distribute_loop
named32_store_seed:
    LD HL,N32_BINDING
    LD DE,C32_BINDING
    LD BC,8
    LDIR
    LD HL,(N32_TARGET)
    LD DE,(N32_TARGET+2)
    JP pad32_set

; Borrow the first-activation pad while preparing a callee. Ownership stays
; in the CV until the call frame has been appended successfully.
named32_enter_seeds:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL sv32_view
    RET C
    LD DE,28
    ADD HL,DE
    CALL named32_read_id
    LD (X32_CALLEE_PENDING),HL
    LD (X32_CALLEE_PENDING+2),DE
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    LD (X32_CALL_CAPTURES),HL
    LD (X32_CALL_CAPTURES+2),DE
    JP call32_install_captures
; The retained CV is unchanged since entry validation. This lookup allocates
; nothing; after it returns, four zero stores transfer the seed-pad owner.
named32_take_seeds:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL sv32_view
    RET C
    LD DE,28
    ADD HL,DE
    XOR A
    LD (HL),A
    INC HL
    LD (HL),A
    INC HL
    LD (HL),A
    INC HL
    LD (HL),A
    LD HL,X32_CALLEE_PENDING
    LD DE,X32_PENDING_PAD
    LD BC,4
    LDIR
    XOR A
    RET

; A declaration consumes its first-activation seed exactly once. RESULT owns
; the freshly built initializer (or empty collection); TARGET is borrowed.
; A nonzero seed preserves its scalar/collection identity for named captures.
named32_declaration:
    LD HL,(X32_PENDING_PAD)
    LD DE,(X32_PENDING_PAD+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    PUSH DE
    PUSH HL
    LD HL,X32_BINDING_ID
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    POP HL
    POP DE
    CALL pad32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD (X32_TARGET),HL
    LD (X32_TARGET+2),DE
    LD A,(X32_OP+2)
    AND 1
    JR Z,named32_declaration_remove
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_AV
    JR Z,named32_declaration_collection
    CP V32_HV
    JR Z,named32_declaration_collection
    LD HL,X32_RESULT
    LD DE,V32_SOURCE_ID
    LD BC,4
    LDIR
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_assign
    RET C
    JR named32_declaration_remove
named32_declaration_collection:
    LD HL,X32_RESULT
    LD DE,CT32_DONOR
    LD BC,4
    LDIR
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL collection32_exchange
    RET C
named32_declaration_remove:
    LD HL,X32_BINDING_ID
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    LD HL,0
    LD (C32_VALUE),HL
    LD (C32_VALUE+2),HL
    LD HL,(X32_PENDING_PAD)
    LD DE,(X32_PENDING_PAD+2)
    JP pad32_set
