; Unit records: parent:u8, anonymous:u8, entry:u16, root:u16, named CV:u16.
m12_unit_address:
    LD A,H
    OR L
    JP Z,error_op
    PUSH HL
    LD DE,(UNIT_COUNT)
    OR A
    SBC HL,DE
    JP C,m12_unit_valid
    JP NZ,error_op
m12_unit_valid:
    POP HL
    DEC HL
    LD DE,UNIT_BASE
    JP m3_sv_address
; Allocate a lexical definition unit, A=anonymous flag.
m12_new_unit:
    PUSH AF
    LD HL,(UNIT_COUNT)
    LD DE,UNIT_CAPACITY
    OR A
    SBC HL,DE
    JP NC,m11_error_functions
    ADD HL,DE
    INC HL
    LD (UNIT_COUNT),HL
    PUSH HL
    CALL m12_unit_address
    LD A,(COMPILE_UNIT)
    LD (HL),A
    INC HL
    POP DE
    POP AF
    LD (HL),A
    LD (COMPILE_UNIT),DE
    RET
m12_action_anon_begin:
    XOR A
    LD (SUB_EXPECT_NAME),A
    LD HL,(COMPILE_UNIT)
    LD (SEM_ROOT),HL
    LD A,1
    JP m12_new_unit
m12_action_anon:
    LD HL,34
    LD DE,SUB_BODY_SEM
    CALL m4_rhs_copy
    LD HL,0
    LD (SUB_DEF_ID),HL
    LD IX,(RHS_PTR)
    LD L,(IX+22)
    LD H,(IX+23)
    LD (SUB_PREVIOUS_UNIT),HL
    JP m12_sub_finish
m12_action_refcall:
    CALL m3_action_first
    JP m12_build_refcall
m12_action_callback:
    CALL m11_action_call
m12_build_refcall:
    LD A,OP_CALLREF
    LD (NODE_KIND),A
    XOR A
    LD (NODE_FLAGS),A
    LD HL,0
    LD (NODE_OPERAND),HL
    JP m3_statement_node
; Entered from m3_pad_scan with the pad address on the CPU stack and BC=index.
m12_resolve_capture:
    LD A,(HL)
    LD (CAP_OWNER),A
    POP HL
    LD H,B
    LD L,C
    LD DE,256
    ADD HL,DE
    LD (CAP_BIND),HL
    LD (BIND_ID),HL
    LD HL,(COMPILE_UNIT)
    LD (CAP_UNIT),HL
m12_capture_parent:
    LD A,(CAP_UNIT)
    LD HL,CAP_OWNER
    CP (HL)
    JP Z,m12_capture_complete
    OR A
    JP Z,error_op
    LD HL,CAPTURE_BASE
    LD BC,(CAPTURE_COUNT)
m12_capture_find:
    LD A,B
    OR C
    JP Z,m12_capture_append
    PUSH BC
    PUSH HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH HL
    LD HL,(CAP_UNIT)
    OR A
    SBC HL,DE
    POP HL
    JP NZ,m12_capture_next
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD HL,(CAP_BIND)
    OR A
    SBC HL,DE
    JP Z,m12_capture_found
m12_capture_next:
    POP HL
    LD DE,4
    ADD HL,DE
    POP BC
    DEC BC
    JP m12_capture_find
m12_capture_found:
    POP HL
    POP BC
    JP m12_capture_outer
m12_capture_append:
    PUSH HL
    LD HL,(CAPTURE_COUNT)
    LD DE,CAPTURE_CAPACITY
    OR A
    SBC HL,DE
    JP NC,m12_error_captures
    ADD HL,DE
    INC HL
    LD (CAPTURE_COUNT),HL
    POP HL
    LD DE,(CAP_UNIT)
    CALL m11_write_word
    LD DE,(CAP_BIND)
    CALL m11_write_word
m12_capture_outer:
    LD HL,(CAP_UNIT)
    CALL m12_unit_address
    LD L,(HL)
    LD H,0
    LD (CAP_UNIT),HL
    JP m12_capture_parent
m12_capture_complete:
    LD HL,(BIND_ID)
    RET
m12_error_captures:
    LD A,E_CAPTURES
    LD HL,m12_msg_captures
    JP m2_fail
m12_msg_captures: DB "Z80 capture table capacity error",0
