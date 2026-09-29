; Evaluate only a checked constant execution chain, using the ordinary Z80
; handlers. Compile allocations go to program constants, never the runtime
; pool/heap which still contain the compiler and parser tables.
fold_fragment:
    LD HL,(SEM_ROOT)
    CALL resolve_op
    LD A,(HL)
    LD C,1
    CP OP_ADD
    RET C
    CP OP_NEGATE+1
    JR C,fold_kind_ready
    CP OP_EQ
    RET C
    CP OP_GE+1
    JR C,fold_kind_ready
    CP OP_NCMP
    JR Z,fold_kind_ready
    LD C,0
    CP OP_CONCAT
    JR Z,fold_kind_ready
    CP OP_LENGTH
    JR Z,fold_kind_ready
    CP OP_STRING_JOIN
    JR Z,fold_kind_ready
    CP OP_NOT
    RET C
    CP OP_SCMP+1
    RET NC
fold_kind_ready:
    LD A,C
    LD (FOLD_NUMERIC),A
    LD HL,(SEM_FIRST)
fold_check:
    LD DE,(SEM_ROOT)
    OR A
    SBC HL,DE
    JR Z,fold_checked
    ADD HL,DE
    CALL resolve_op
    PUSH HL
    POP IX
    LD A,(HL)
    CP OP_MARK
    JR Z,fold_check_next
    CP OP_LIST
    JR Z,fold_check_list
    CP OP_CONST
    RET NZ
    LD L,(IX+10)
    LD H,(IX+11)
    LD A,H
    OR L
    RET Z
    CALL resolve_sv
    LD A,(FOLD_NUMERIC)
    OR A
    JR Z,fold_check_value
    LD A,(HL)
    CP SV_IV
    RET NZ
fold_check_value:
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (FOLD_LAST),DE
fold_check_next:
    LD L,(IX+4)
    LD H,(IX+5)
    JR fold_check
fold_check_list:
    LD A,(FOLD_NUMERIC)
    OR A
    JR Z,fold_check_next
    ; An empty scalar list produces undef, not a numeric constant. In
    ; particular, never execute 1/() during compilation of a dead branch.
    LD A,(IX+6)
    OR (IX+7)
    RET Z
    JR fold_check_next
fold_checked:
    LD A,(NODE_KIND)
    CP OP_DIVIDE
    JR NZ,fold_evaluate
    LD HL,(FOLD_LAST)
    LD A,H
    OR L
    RET Z
fold_evaluate:
    LD HL,VALUE_BASE
    LD (VALUE_SP),HL
    LD A,1
    LD (FOLD_ACTIVE),A
    LD HL,(SEM_FIRST)
fold_run:
    CALL resolve_op
    PUSH HL
    POP IX
    LD L,(IX+2)
    LD H,(IX+3)
    CALL call_handler
    LD A,H
    OR L
    JR NZ,fold_run
    XOR A
    LD (FOLD_ACTIVE),A
    CALL pop_sv
    PUSH HL
    CALL fold_result_flags
    CALL gc_free_fragment
    LD HL,(SEM_ROOT)
    LD A,OP_CONST
    CALL m14_rekind
    PUSH HL
    POP IX
    POP DE
    LD (IX+10),E
    LD (IX+11),D
    XOR A
    LD (IX+1),A
    LD (IX+6),A
    LD (IX+7),A
    LD HL,(SEM_ROOT)
    LD (SEM_FIRST),HL
    JP gc_collect
fold_sv_alloc:
    LD HL,(TOKEN_VALUE)
    PUSH HL
    CALL m3_new_constant
    LD B,8
    XOR A
fold_sv_zero:
    LD (HL),A
    INC HL
    DJNZ fold_sv_zero
    DEC HL
    DEC HL
    LD (HL),1
    POP HL
    LD (TOKEN_VALUE),HL
    LD HL,(GC_ALLOC_ID)
    RET
fold_pv_alloc:
    LD HL,(CONST_PTR)
    PUSH HL
    ADD HL,BC
    LD DE,CONST_END+1
    OR A
    SBC HL,DE
    JP NC,m2_error_constants
    ADD HL,DE
    LD (CONST_PTR),HL
    POP HL
    RET

; The compile-only constant field becomes the runtime CV owner. Clear even
; superseded definitions before materializing the final named definitions.
fold_clear_units:
    LD HL,UNIT_BASE+6
    LD B,UNIT_CAPACITY
    LD DE,7
fold_clear_unit:
    LD (HL),0
    INC HL
    LD (HL),0
    ADD HL,DE
    DJNZ fold_clear_unit
    RET

; Static SV+6 is metadata, never a reference count: 1=PADTMP-like folded
; value, 2=immutable boolean. Dynamic SV+6 remains the reference count.
fold_result_flags:
    LD A,(NODE_KIND)
    CP OP_NOT
    JR Z,fold_boolean
    CP OP_DEFINED
    JR Z,fold_boolean
    CP OP_SEQ
    JR C,fold_numeric_boolean
    CP OP_SCMP
    RET NC
    JR fold_boolean
fold_numeric_boolean:
    CP OP_EQ
    RET C
    CP OP_GE+1
    RET NC
fold_boolean:
    CALL resolve_sv
    LD DE,6
    ADD HL,DE
    LD (HL),2
    RET
; A folded temporary passed by alias becomes a writable copy. Literal
; constants and immutable booleans remain readonly, as in Perl pp_entersub.
fold_argument_copy:
    PUSH HL
    CALL sv_is_dynamic
    JR C,fold_argument_same
    CALL resolve_sv
    LD DE,6
    ADD HL,DE
    BIT 0,(HL)
    POP HL
    JP NZ,m11_clone
    RET
fold_argument_same:
    POP HL
    RET
; A constant CV returns its program constant even through a code reference.
fold_return_copy:
    PUSH HL
    CALL m11_frame
    LD DE,8
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL m12_unit_address
    INC HL
    BIT 2,(HL)
    POP HL
    JP Z,m11_clone
    JP sv_retain

fold_redefined_warning:
    LD HL,fold_msg_redefined
    CALL m2_write_message
    CALL fold_print_name
    LD HL,fold_msg_redefined_end
    CALL m2_write_message
    LD IX,(RHS_PTR)
    LD L,(IX+10)
    LD H,(IX+11)
fold_warning_location:
    PUSH HL
    LD HL,m2_msg_location
    CALL m2_write_message
    POP HL
    CALL m6_unsigned
    LD HL,m2_msg_end
    JP m2_write_message
fold_msg_redefined: DB "Constant subroutine ",0
fold_msg_redefined_end: DB " redefined",0

fold_print_name:
    LD HL,(SUB_DEF_ID)
    CALL m11_function_address
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL m3_name_address
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    EX DE,HL
fold_warning_name:
    LD A,(HL)
    OUT (PORT_STDERR),A
    INC HL
    DEC BC
    LD A,B
    OR C
    JR NZ,fold_warning_name
    RET
