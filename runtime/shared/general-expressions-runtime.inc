; Each branch consumes the tested value unless it is the selected result.
pp_logic:
    CALL pop_sv
    PUSH HL
    LD A,(IX+0)
    CP OP_DOR
    JP Z,m13_logic_defined
    CALL sv_truth
    JP m13_logic_decide
m13_logic_defined:
    CALL resolve_sv
    LD A,(HL)
m13_logic_decide:
    OR A
    LD A,0
    JP Z,m13_logic_boolean
    INC A
m13_logic_boolean:
    LD B,A
    LD A,(IX+0)
    CP OP_AND
    LD A,B
    JP NZ,m13_logic_or
    XOR 1
m13_logic_or:
    OR A
    POP HL
    JP Z,m13_logic_right
    CALL push_owned_sv
    LD L,(IX+10)
    LD H,(IX+11)
    RET
m13_logic_right:
    CALL sv_release
    JP op_next
pp_select:
    CALL pop_sv
    PUSH HL
    CALL sv_truth
    POP HL
    PUSH AF
    CALL sv_release
    POP AF
    OR A
    JP NZ,op_next
    LD L,(IX+10)
    LD H,(IX+11)
    RET
pp_not:
    CALL pop_sv
    PUSH HL
    CALL sv_truth
    POP HL
    PUSH AF
    CALL sv_release
    POP AF
    OR A
    JP Z,m4_compare_true
    JP m4_compare_false
pp_defined:
    CALL pop_sv
    PUSH HL
    CALL resolve_sv
    LD A,(HL)
    POP HL
    PUSH AF
    CALL sv_release
    POP AF
    OR A
    JP Z,m4_compare_false
    JP m4_compare_true
m13_threeway:
    LD HL,0
    LD A,C
    OR A
    JP Z,m3_push_number
    CP 1
    JP NZ,m13_threeway_positive
    DEC HL
    JP m3_push_number
m13_threeway_positive:
    INC HL
    JP m3_push_number

; Values own both byte views. Copy only the small numeric/code scratch view;
; immutable PV data can be compared directly without allocating another PV.
pp_string_compare:
    CALL pop_sv
    LD (EXPR_RIGHT_ID),HL
    CALL pop_sv
    LD (EXPR_LEFT_ID),HL
    CALL m13_string_order
    JP m13_string_result
m13_string_order:
    LD HL,(EXPR_LEFT_ID)
    CALL resolve_sv
    LD A,(HL)
    CP SV_PV
    PUSH AF
    LD HL,(EXPR_LEFT_ID)
    CALL m10_string_view
    LD (EXPR_LEFT_LEN),BC
    POP AF
    JP Z,m13_left_view_ready
    LD A,B
    OR C
    JP Z,m13_left_view_ready
    LD DE,EXPR_VIEW_BUFFER
    LDIR
    LD HL,EXPR_VIEW_BUFFER
m13_left_view_ready:
    LD (EXPR_LEFT_PTR),HL
    LD HL,(EXPR_RIGHT_ID)
    CALL m10_string_view
    LD (EXPR_RIGHT_LEN),BC
    PUSH HL
    LD HL,(EXPR_LEFT_LEN)
    OR A
    SBC HL,BC
    JP NC,m13_min_right
    LD BC,(EXPR_LEFT_LEN)
m13_min_right:
    POP DE
    LD HL,(EXPR_LEFT_PTR)
m13_string_bytes:
    LD A,B
    OR C
    JP Z,m13_string_lengths
    LD A,(DE)
    CP (HL)
    JP C,m13_string_greater
    JP NZ,m13_string_less
    INC HL
    INC DE
    DEC BC
    JP m13_string_bytes
m13_string_lengths:
    LD HL,(EXPR_LEFT_LEN)
    LD DE,(EXPR_RIGHT_LEN)
    OR A
    SBC HL,DE
    LD C,0
    RET Z
    JP C,m13_string_less
m13_string_greater:
    LD C,2
    RET
m13_string_less:
    LD C,1
    RET
m13_string_result:
    LD HL,(EXPR_LEFT_ID)
    CALL sv_release
    LD HL,(EXPR_RIGHT_ID)
    CALL sv_release
    JP m4_compare_result

; Expression assignments return their target SV. A postfix update instead
; returns an owned snapshot; undef++ returns numeric zero, undef-- undef.
m13_assignment_result:
    CALL push_sv
    JP op_next
m13_before_update:
    LD HL,(ASSIGN_TARGET)
    CALL m11_clone
    LD (UPDATE_OLD),HL
    LD A,H
    OR L
    RET NZ
    LD A,(IX+0)
    CP OP_INC
    RET NZ
    CALL sv_alloc
    LD (UPDATE_OLD),HL
    CALL resolve_sv
    LD DE,0
    JP m3_write_iv
m13_update_result:
    LD HL,(UPDATE_OLD)
    CALL push_owned_sv
    JP op_next
