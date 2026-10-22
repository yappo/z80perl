; Binding operands are global managed IDs. The unit owns compile metadata;
; execution pads and the shared globals HV own runtime values. A read never
; materializes an undeclared global. Assignment writes into the existing SV.
X32_BIND_MODE EQU 0xC09C

run32_binding_read:
    XOR A
    JR run32_binding
run32_binding_write:
    LD A,1
run32_binding:
    LD (X32_BIND_MODE),A
    LD HL,(X32_OP+16)
    LD DE,(X32_OP+18)
    LD (X32_BINDING_ID),HL
    LD (X32_BINDING_ID+2),DE
    CALL binding32_read
    RET C
    LD HL,(B32_CACHE+16)
    LD DE,(X32_UNIT_ID)
    OR A
    SBC HL,DE
    JR NZ,run32_binding_bad
    LD HL,(B32_CACHE+18)
    LD DE,(X32_UNIT_ID+2)
    OR A
    SBC HL,DE
    JR NZ,run32_binding_bad
    LD A,(B32_CACHE+12)
    BIT 3,A
    JR NZ,run32_binding_arguments
    AND 1
    JR NZ,run32_binding_global
    LD HL,X32_BINDING_ID
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    LD HL,(X32_PAD_ID)
    LD DE,(X32_PAD_ID+2)
    LD BC,(X32_OP+24)
    LD A,B
    OR C
    LD BC,(X32_OP+26)
    OR B
    OR C
    JR Z,run32_binding_search
    LD A,(X32_BIND_MODE)
    OR A
    JP Z,pad32_op_get
    JP pad32_op_ensure
run32_binding_search:
    LD A,(X32_BIND_MODE)
    OR A
    JP Z,pad32_get
    JP pad32_ensure
run32_binding_arguments:
    LD A,(X32_OP+2)
    AND 16
    JR Z,run40_arguments_existing
    LD A,(X32_OP)
    CP 51
    JP NZ,local32_arguments
run40_arguments_existing:
    JP call32_arguments
run32_binding_global:
    LD HL,B32_CACHE
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD A,(B32_CACHE+12)
    AND 32
    CALL NZ,exception32_ensure_global
    RET C
    LD A,(X32_OP+2)
    AND 16
    JR Z,run40_global_existing
    ; Element local saves that one slot in its OP handler. Do not also
    ; localize the entire named container while looking it up.
    LD A,(X32_OP)
    CP 51
    JR Z,run40_global_existing
    CP 70
    JP NZ,regex36_local
run40_global_existing:
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    LD A,(X32_BIND_MODE)
    OR A
    JP Z,hv32_get
    JP hv32_ensure
run32_binding_bad:
    LD A,MM_E_OP
    SCF
    RET
run32_variable:
    CALL run32_binding_read
    RET C
    JP run32_push_borrowed

run32_declare:
    CALL run32_binding_read
    RET C
    LD A,(B32_CACHE+12)
    AND 7
    JP NZ,run32_unported
    LD A,(X32_OP+2)
    AND 1
    JR Z,run32_declare_undef
    CALL run32_pop_left
    RET C
    XOR A
    CALL alias32_resolve
    RET C
    CALL sv32_clone
    JR run32_declare_ready
run32_declare_undef:
    CALL sv32_new
run32_declare_ready:
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD (X32_TARGET),HL
    LD (X32_TARGET+2),DE
    CALL named32_declaration
    RET C
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    LD (C32_VALUE),HL
    LD (C32_VALUE+2),DE
    LD HL,X32_BINDING_ID
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    LD HL,(X32_PAD_ID)
    LD DE,(X32_PAD_ID+2)
    CALL pad32_set
    RET C
    JR run32_assignment_result
run32_assign:
    CALL run32_pop_left
    RET C
    CALL run32_binding_write
    RET C
    LD A,1
    CALL alias32_resolve
    RET C
    LD (X32_TARGET),HL
    LD (X32_TARGET+2),DE
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    XOR A
    CALL alias32_resolve
    RET C
    LD (V32_SOURCE_ID),HL
    LD (V32_SOURCE_ID+2),DE
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_assign
    RET C
run32_assignment_result:
    LD A,(X32_OP+2)
    AND 4
    JR Z,run32_assignment_statement
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    JP run32_push_borrowed

run32_assignment_statement:
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL call32_record
    RET C
    JP run32_statement

run32_update:
    LD A,(X32_OP+2)
    AND 8
    JR Z,run32_update_binding
    CALL run32_pop_left
    RET C
    LD A,1
    CALL alias32_resolve
    JR run32_update_target
run32_update_binding:
    CALL run32_binding_write
run32_update_target:
    RET C
    LD A,1
    CALL alias32_resolve
    RET C
    LD (X32_TARGET),HL
    LD (X32_TARGET+2),DE
    CALL scalar32_capture
    RET C
    LD A,(X32_OP+2)
    AND 2
    JR Z,run32_update_number
    ; A discarded binding update in a void call needs no old-value snapshot.
    LD A,(X32_OP+2)
    AND 12
    JR NZ,run32_update_old_value
    LD A,(X32_WANT)
    OR A
    JR Z,run32_update_number
run32_update_old_value:
    LD A,(S32_CACHE)
    OR A
    JR NZ,run32_update_clone
    LD A,(X32_OP)
    CP 13
    JR NZ,run32_update_clone
    LD BC,0
    CALL sv32_make_iv
    JR run32_update_snapshot
run32_update_clone:
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    XOR A
    CALL alias32_resolve
    RET C
    CALL sv32_clone
run32_update_snapshot:
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
run32_update_number:
    CALL n39_string_increment
    RET C
    OR A
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    JR NZ,run39_update_store
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL n39_load
    RET C
    LD HL,N39_A
    LD DE,N39_R
    CALL n39_copy_slot
    LD HL,N39_B
    CALL u64_zero
    LD A,1
    LD (N39_B),A
    XOR A
    LD (N39_B+8),A
    LD A,(X32_OP)
    CP 13
    LD A,7
    JR Z,run39_update_compute
    INC A
run39_update_compute:
    CALL n39_operation
    RET C
    CALL run39_update_numeric_target
    RET C
    OR A
    JR NZ,run32_update_result
    CALL n39_make
    RET C
run39_update_store:
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD (V32_SOURCE_ID),HL
    LD (V32_SOURCE_ID+2),DE
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_assign
    RET C
run32_update_result:
    LD A,(X32_OP+2)
    AND 12
    JR Z,run32_update_statement
    LD A,(X32_OP+2)
    AND 2
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    JP Z,run32_push_borrowed
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    JP run32_push_borrowed

run32_update_statement:
    LD A,(X32_OP+2)
    AND 2
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    JR Z,run32_update_record
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
run32_update_record:
    CALL call32_record
    RET C
    JP run32_statement

run32_enter:
    CALL call32_empty
    RET C
    CALL list32_block_start
    RET C
    CALL run32_statement
    RET C
    LD HL,(X32_OP+16)
    LD DE,(X32_OP+18)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,run32_scope_error
    LD (X32_SCOPE_ID),HL
    LD (X32_SCOPE_ID+2),DE
    LD HL,(X32_SCOPES)
    LD DE,(X32_SCOPES+2)
    CALL vec_length
    RET C
    LD (X32_SCOPE_INDEX),HL
    LD (X32_SCOPE_INDEX+2),DE
    INC HL
    LD A,H
    OR L
    JR NZ,run32_enter_count
    INC DE
    LD A,D
    OR E
    JP Z,buf_overflow
run32_enter_count:
    LD (VC_COUNT),HL
    LD (VC_COUNT+2),DE
    LD HL,(X32_SCOPES)
    LD DE,(X32_SCOPES+2)
    CALL vec_resize
    RET C
    CALL local32_length
    RET C
    LD (LC32_CALL_COUNT),HL
    LD (LC32_CALL_COUNT+2),DE
    LD HL,X32_SCOPE_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,X32_SCOPE_ID
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,LC32_CALL_COUNT
    LD DE,VC_ITEM+4
    LD BC,4
    LDIR
    LD HL,(X32_SCOPES)
    LD DE,(X32_SCOPES+2)
    JP vec_write
run32_leave:
    CALL run32_statement
    RET C
run32_leave_scope:
    LD HL,(X32_SCOPES)
    LD DE,(X32_SCOPES+2)
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,run32_scope_error
    LD A,H
    OR L
    DEC HL
    JR NZ,run32_leave_index
    DEC DE
run32_leave_index:
    LD (X32_SCOPE_INDEX),HL
    LD (X32_SCOPE_INDEX+2),DE
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(X32_SCOPES)
    LD DE,(X32_SCOPES+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,PD32_SCOPE
    LD BC,4
    LDIR
    LD HL,(VC_ITEM+4)
    LD DE,(VC_ITEM+6)
    CALL local32_restore
    RET C
    LD HL,X32_UNIT_ID
    LD DE,PD32_UNIT
    LD BC,4
    LDIR
    LD HL,(X32_PAD_ID)
    LD DE,(X32_PAD_ID+2)
    CALL pad32_leave
    RET C
    LD HL,X32_SCOPE_INDEX
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(X32_SCOPES)
    LD DE,(X32_SCOPES+2)
    JP vec_resize
run32_scopes_done:
    LD HL,(X32_SCOPES)
    LD DE,(X32_SCOPES+2)
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET Z
run32_scope_error:
    LD A,MM_E_SCOPE
    SCF
    RET

; Retain B8's allocation-free numeric update. The result still comes from
; the common 64-bit operation. Only scalars with no payload owner use this
; path; PVs and aliases continue through the ordinary assignment machinery.
run39_update_numeric_target:
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_view
    RET C
    LD A,(HL)
    OR A
    JR Z,run39_update_numeric_ready
    CP V32_IV
    JR Z,run39_update_numeric_ready
    SUB V32_IV64
    CP 3
    JR C,run39_update_numeric_ready
    XOR A
    RET
run39_update_numeric_ready:
    INC HL
    BIT 7,(HL)
    JP NZ,sv32_assign_readonly
    DEC HL
    CALL inheritance34_mutating
    PUSH HL
    CALL n39_small
    LD A,1
    LD B,2
    JR Z,run39_update_numeric_kind
    LD A,(N39_R+8)
    ADD A,V32_IV64
    LD B,8
run39_update_numeric_kind:
    POP HL
    LD (HL),A
    INC HL
    LD A,(HL)
    AND 48
    LD (HL),A
    XOR A
    INC HL
    LD (HL),A
    INC HL
    LD (HL),A
    LD DE,5
    ADD HL,DE
    PUSH HL
    LD C,16
run39_update_numeric_zero:
    LD (HL),A
    INC HL
    DEC C
    JR NZ,run39_update_numeric_zero
    POP DE
    LD C,B
    LD B,0
    LD HL,N39_R
    LDIR
    LD A,1
    OR A
    RET
