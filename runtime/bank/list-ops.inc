; MARK positions are u32 value-stack indices in a context-owned vector. The
; mark vector stores no SV owners; the private values AV owns every value.
; LIST keeps the last owner in scalar context and all owners in list context.
X32_MARKS EQU 0xC0A0
X32_MARK_INDEX EQU 0xC0A4
X32_LIST_BEGIN EQU 0xC0A8
X32_LIST_END EQU 0xC0AC
X32_LIST_CURSOR EQU 0xC0B0
X32_WANT EQU 0xC0B4
MM_E_MARK EQU 18

run32_mark:
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_length
    RET C
    LD (X32_LIST_BEGIN),HL
    LD (X32_LIST_BEGIN+2),DE
    LD HL,(X32_MARKS)
    LD DE,(X32_MARKS+2)
    CALL vec_length
    RET C
    LD (X32_MARK_INDEX),HL
    LD (X32_MARK_INDEX+2),DE
    INC HL
    LD A,H
    OR L
    JR NZ,run32_mark_count
    INC DE
    LD A,D
    OR E
    JP Z,buf_overflow
run32_mark_count:
    LD (VC_COUNT),HL
    LD (VC_COUNT+2),DE
    LD HL,(X32_MARKS)
    LD DE,(X32_MARKS+2)
    CALL vec_resize
    RET C
    LD HL,X32_MARK_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,X32_LIST_BEGIN
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,(X32_MARKS)
    LD DE,(X32_MARKS+2)
    JP vec_write
run32_mark_top:
    LD HL,(X32_MARKS)
    LD DE,(X32_MARKS+2)
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,run32_mark_error
    LD A,H
    OR L
    DEC HL
    JR NZ,run32_mark_last
    DEC DE
run32_mark_last:
    LD (X32_MARK_INDEX),HL
    LD (X32_MARK_INDEX+2),DE
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(X32_MARKS)
    LD DE,(X32_MARKS+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,X32_LIST_BEGIN
    LD BC,4
    LDIR
    LD HL,(X32_LIST_BEGIN)
    LD BC,(X32_FLOOR)
    OR A
    SBC HL,BC
    LD HL,(X32_LIST_BEGIN+2)
    LD BC,(X32_FLOOR+2)
    SBC HL,BC
    JP C,run32_mark_error
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_length
    RET C
    LD (X32_LIST_END),HL
    LD (X32_LIST_END+2),DE
    LD BC,(X32_LIST_BEGIN)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(X32_LIST_BEGIN+2)
    SBC HL,BC
    JP C,run32_mark_error
    XOR A
    RET
run32_mark_pop:
    CALL run32_mark_top
    RET C
    LD HL,X32_MARK_INDEX
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(X32_MARKS)
    LD DE,(X32_MARKS+2)
    JP vec_resize
run32_marks_done:
    LD HL,(X32_MARKS)
    LD DE,(X32_MARKS+2)
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET Z
run32_mark_error:
    LD A,MM_E_MARK
    SCF
    RET
; NZ means list context. Dynamic context is stored in the active execution
; frame (0 void, 1 scalar, 2 list); top level starts in void context.
run32_list_context:
    LD A,(X32_OP+2)
    BIT 5,A
    JR Z,run32_static_list
    CALL list32_expression_context
    RET C
    CP 2
    LD A,0
    JR NZ,run32_list_mode
    INC A
run32_list_mode:
    OR A
    RET
run32_static_list:
    AND 64
    RET
run32_list:
    CALL run32_mark_pop
    RET C
    CALL run32_list_context
    RET C
    JR Z,run32_list_scalar
    XOR A
    RET
run32_list_scalar:
    LD HL,(X32_LIST_END)
    LD DE,(X32_LIST_BEGIN)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    JR NZ,run32_list_last
    LD HL,(X32_LIST_END+2)
    LD DE,(X32_LIST_BEGIN+2)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    JR Z,run32_list_truncate
run32_list_last:
    CALL run32_pop_left
    RET C
run32_list_truncate:
    LD HL,X32_LIST_BEGIN
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    JP run32_push_borrowed
run32_lvalue:
    CALL run32_binding_write
    RET C
run59_push_writable:
    LD A,(X32_OP+3)
    AND 3
    JP NZ,run59_vivify_operand
    JP run32_push_borrowed
run32_store:
    CALL globwarn32_before_store
    RET C
    OR A
    RET NZ
    CALL run32_pop_right
    RET C
    CALL run32_pop_left
    RET C
    LD HL,X32_RIGHT
    LD DE,X32_LEFT
    LD A,(X32_OP+2)
    AND 1
    JR Z,run32_store_order
    EX DE,HL
run32_store_order:
    PUSH DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    EX DE,HL
    LD D,B
    LD E,C
    LD A,1
    CALL alias32_resolve
    POP BC
    RET C
    LD (X32_TARGET),HL
    LD (X32_TARGET+2),DE
    LD H,B
    LD L,C
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD H,B
    LD L,C
    XOR A
    CALL alias32_resolve
    RET C
    LD (V32_SOURCE_ID),HL
    LD (V32_SOURCE_ID+2),DE
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL glob32_store_or_assign
    RET C
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    LD A,(X32_OP+2)
    AND 1
    JP Z,run32_push_borrowed
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    JP run32_push_borrowed
; Compiler flag bit 1 defers snapshots until all targets have evaluated.
; The explicit low-level FREEZE form still snapshots its marked range here.
run32_freeze:
    LD A,(X32_OP+2)
    AND 2
    RET NZ
    CALL run32_mark_top
    RET C
run32_freeze_range:
    LD HL,X32_LIST_BEGIN
    LD DE,X32_LIST_CURSOR
    LD BC,4
    LDIR
run32_freeze_next:
    LD HL,(X32_LIST_CURSOR)
    LD BC,(X32_LIST_END)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    JR NZ,run32_freeze_value
    LD HL,(X32_LIST_CURSOR+2)
    LD BC,(X32_LIST_END+2)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    RET Z
run32_freeze_value:
    LD HL,X32_LIST_CURSOR
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    XOR A
    CALL alias32_resolve
    RET C
    CALL sv32_clone
    RET C
    LD A,(X32_OP+2)
    AND 1
    JR Z,run32_freeze_replace
    CALL run32_push_owned
    RET C
    JR run32_freeze_advance
run32_freeze_replace:
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,X32_LIST_CURSOR
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_set
    RET C
    LD HL,X32_RESULT
    CALL run32_clear_owner
    RET C
run32_freeze_advance:
    LD HL,(X32_LIST_CURSOR)
    INC HL
    LD (X32_LIST_CURSOR),HL
    LD A,H
    OR L
    JR NZ,run32_freeze_next
    LD HL,(X32_LIST_CURSOR+2)
    INC HL
    LD (X32_LIST_CURSOR+2),HL
    JP run32_freeze_next
