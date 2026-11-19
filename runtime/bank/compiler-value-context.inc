; Expression context traversal uses (OP ID, mode) records in a managed vector.
; Modes match call context: 0 scalar, 1 void, 2 inherited, 3 list, 4 inherited
; list-or-void. Only result-producing children inherit a parent's context.
CC32_CONTEXT_WORK EQU 0xCC20
CC32_CONTEXT_MODE EQU 0xC374
CC32_CONTEXT_CHILD EQU 0xC378
CC32_CONTEXT_NEXT EQU 0xC37C
CC32_CONTEXT_COUNT EQU 0xC380
CC32_CONTEXT_ERROR EQU 0xC384
CC32_LIST_TARGET EQU 0xC38C
CC32_HAS_DISCARD EQU 0xC38D

context32_destroy:
    LD HL,(CC32_CONTEXT_WORK)
    LD DE,(CC32_CONTEXT_WORK+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP vec_delete
; DE:HL root, A context. OP views never survive a banked helper.
context32_set:
    LD (CC32_CONTEXT_MODE),A
    XOR A
    LD (CC32_LIST_TARGET),A
    LD (CC32_HAS_DISCARD),A
    JR context32_root
; Only list assignment admits the bare undef placeholder. Scalar updates
; still reject it, and unrelated readonly constants never become targets.
context32_list_target:
    LD A,5
    LD (CC32_CONTEXT_MODE),A
    LD A,1
    LD (CC32_LIST_TARGET),A
    XOR A
    LD (CC32_HAS_DISCARD),A
context32_root:
    LD (CC32_TREE_ID),HL
    LD (CC32_TREE_ID+2),DE
context32_ready:
    LD HL,(CC32_TREE_ID)
    LD DE,(CC32_TREE_ID+2)
    LD A,(CC32_CONTEXT_MODE)
    CALL context32_push
    RET C
context32_next:
    PUSH IY
    LD IY,CC32_CONTEXT_WORK
    CALL compiler_work32_pop
    POP IY
    JP C,context32_failed
    OR A
    RET Z
    ; Finish one work item, including every cross-ROM call, before popping
    ; another. The work vector owns the traversal depth.
    CALL context32_visit
    RET C
    JR context32_next
context32_visit_done:
    OR A
    RET
context32_visit:
    LD HL,VC_ITEM
    LD DE,CC32_TREE_ID
    LD BC,4
    LDIR
    LD A,(VC_ITEM+4)
    LD (CC32_CONTEXT_MODE),A
    LD HL,(CC32_TREE_ID)
    LD DE,(CC32_TREE_ID+2)
    CALL op32_view
    JP C,context32_failed
    LD DE,CC32_TREE_CACHE
    LD BC,32
    LDIR
    LD A,(CC32_CONTEXT_MODE)
    CP 32
    JP Z,context42_reference
    CP 8
    JP NC,context32_tail
    CP 5
    JP Z,context32_lvalue
    CP 6
    JP NC,context32_argument
context42_scalar_dispatch:
    LD A,(CC32_TREE_CACHE)
    CP 165
    JP Z,context32_flags
    LD A,(CC32_TREE_CACHE)
    CP 151
    JP Z,context32_flags
    LD A,(CC32_TREE_CACHE)
    CP 136
    JP Z,context32_flags
    CP 133
    JP Z,context32_flags
    CP 128
    JP Z,context32_call
    CP 126
    JP Z,context32_flags
    CP 112
    JP Z,context32_flags
    CP 111
    JP Z,context32_repeat
    CP 107
    JP Z,context32_flags
    CP 109
    JP Z,context32_flags
    CP 108
    JP Z,context32_flags
    CP 105
    JP Z,context32_do
    CP 140
    JP Z,context32_call
    CP 101
    JP Z,context32_call
    CP 98
    JP Z,context32_call
    CP 99
    JP Z,context32_flags
    CP 30
    JP Z,context32_call
    CP 34
    JP Z,context32_call
    CP 92
    JP Z,context32_list_block
    CP 54
    JP Z,context32_list
    CP 50
    JP Z,context32_flags
    CP 58
    JP Z,context32_flags
    CP 69
    JP Z,context32_flags
    CP 72
    JP Z,context32_flags
    CP 73
    JP Z,context32_flags
    CP 77
    JP Z,context32_flags
    CP 78
    JP Z,context32_flags
    CP 35
    JP Z,context32_right
    CP 36
    JP Z,context32_right
    CP 37
    JP Z,context32_right
    CP 48
    JP Z,context32_branches
    JP context32_visit_done
context32_push:
    LD (VC_ITEM+4),A
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD (VC_ITEM),HL
    LD (VC_ITEM+2),DE
    LD HL,0
    LD (VC_ITEM+5),HL
    LD (VC_ITEM+6),HL
    PUSH IY
    LD IY,CC32_CONTEXT_WORK
    LD A,8
    CALL compiler_work32_push
    POP IY
    RET
context32_call_write:
    LD A,(CC32_CONTEXT_MODE)
    LD (CC32_TREE_CACHE+2),A
    JP context32_write
context32_call:
    CALL context32_call_write
    JP C,context32_failed
    JP context32_visit_done
context32_list_block:
    LD A,(CC32_TREE_CACHE+2)
    AND 239
    LD B,A
    LD A,(CC32_CONTEXT_MODE)
    CP 1
    LD A,B
    JR NZ,context32_list_block_flags
    OR 16
context32_list_block_flags:
    LD (CC32_TREE_CACHE+2),A
context32_flags:
    CALL context32_flag
    JP C,context32_failed
    JP context32_visit_done
context32_flag:
    LD A,(CC32_TREE_CACHE+2)
    AND 159
    LD B,A
    LD A,(CC32_CONTEXT_MODE)
    CP 3
    LD A,64
    JR Z,context32_flag_ready
    LD A,(CC32_CONTEXT_MODE)
    CP 2
    LD A,32
    JR Z,context32_flag_ready
    LD A,(CC32_CONTEXT_MODE)
    CP 4
    LD A,32
    JR Z,context32_flag_ready
    XOR A
context32_flag_ready:
    OR B
    LD (CC32_TREE_CACHE+2),A
context32_write:
    LD HL,(CC32_TREE_ID)
    LD DE,(CC32_TREE_ID+2)
    CALL op32_view
    RET C
    INC HL
    INC HL
    LD A,(CC32_TREE_CACHE+2)
    LD (HL),A
    XOR A
    RET
context32_write_next:
    CALL context32_write
    JP C,context32_failed
    JP context32_visit_done
context32_list:
    CALL context32_flag
    JP C,context32_failed
    LD HL,CC32_TREE_CACHE+8
    LD DE,CC32_CONTEXT_CHILD
    LD BC,4
    LDIR
context32_items:
    LD HL,(CC32_CONTEXT_CHILD)
    LD DE,(CC32_CONTEXT_CHILD+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,context32_visit_done
    CALL context32_sibling
    JP C,context32_failed
    LD A,(CC32_CONTEXT_MODE)
    CP 2
    JR NC,context32_item_mode
    LD HL,(CC32_CONTEXT_NEXT)
    LD DE,(CC32_CONTEXT_NEXT+2)
    LD A,H
    OR L
    OR D
    OR E
    LD A,(CC32_CONTEXT_MODE)
    JR Z,context32_item_mode
    LD A,1
context32_item_mode:
    LD HL,(CC32_CONTEXT_CHILD)
    LD DE,(CC32_CONTEXT_CHILD+2)
    CALL context32_push
    JP C,context32_failed
    LD HL,CC32_CONTEXT_NEXT
    LD DE,CC32_CONTEXT_CHILD
    LD BC,4
    LDIR
    JP context32_items
context32_sibling:
    CALL op32_view
    RET C
    LD DE,12
    ADD HL,DE
    LD DE,CC32_CONTEXT_NEXT
    LD BC,4
    LDIR
    XOR A
    RET
context32_right:
    CALL context32_right_child
    JP C,context32_failed
    LD HL,(CC32_CONTEXT_CHILD)
    LD DE,(CC32_CONTEXT_CHILD+2)
    LD A,(CC32_CONTEXT_MODE)
    CALL context32_push
    JP C,context32_failed
    JP context32_visit_done
context32_branches:
    CALL context32_right_child
    JP C,context32_failed
context32_branch_next:
    LD HL,(CC32_CONTEXT_CHILD)
    LD DE,(CC32_CONTEXT_CHILD+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,context32_visit_done
    CALL context32_sibling
    JP C,context32_failed
    LD HL,(CC32_CONTEXT_CHILD)
    LD DE,(CC32_CONTEXT_CHILD+2)
    LD A,(CC32_CONTEXT_MODE)
    CALL context32_push
    JP C,context32_failed
    LD HL,CC32_CONTEXT_NEXT
    LD DE,CC32_CONTEXT_CHILD
    LD BC,4
    LDIR
    JR context32_branch_next
context32_right_child:
    LD HL,(CC32_TREE_CACHE+8)
    LD DE,(CC32_TREE_CACHE+10)
    CALL context32_sibling
    RET C
    LD HL,CC32_CONTEXT_NEXT
    LD DE,CC32_CONTEXT_CHILD
    LD BC,4
    LDIR
    XOR A
    RET
context32_failed:
    LD (CC32_CONTEXT_ERROR),A
    PUSH IY
    LD IY,CC32_CONTEXT_WORK
    CALL compiler_work32_reset
    POP IY
    LD A,(CC32_CONTEXT_ERROR)
    SCF
    RET
context32_sem:
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    JP context32_set

; Mode 44 localizes result slots only. The expression that provides an
; indirect container (including a method call) keeps its ordinary context.
context59_local:
    LD A,(CC32_TREE_CACHE)
    CP 54
    JP Z,context32_lvalue_list
    CP 52
    JP Z,context32_lvalue_element
    CP 3
    JR Z,context59_local_binding
    CP 4
    JR Z,context59_local_binding
    CP 50
    JR Z,context59_local_binding
    CP 69
    JR Z,context59_local_binding
    CP 96
    JR Z,context59_local_flag
    CP 51
    JR Z,context59_local_element
    CP 70
    JR Z,context59_local_element
    CP 76
    JR Z,context59_local_element
    CP 77
    JR Z,context59_local_element
    CP 78
    JR Z,context59_local_element
    CP 83
    JR Z,context59_local_element
    CP 84
    JR Z,context59_local_element
    CP 107
    JR Z,context59_local_element
    CP 108
    JR Z,context59_local_element
    JP context42_bad_target
context59_local_binding:
    LD HL,(CC32_TREE_CACHE+16)
    LD DE,(CC32_TREE_CACHE+18)
    CALL binding32_read
    JP C,context32_failed
    LD A,(B32_CACHE+12)
    AND 9
    JP Z,context42_bad_target
context59_local_flag:
    LD A,(CC32_TREE_CACHE+2)
    OR 16
    LD (CC32_TREE_CACHE+2),A
    JP context32_write_next
context59_local_element:
    LD A,(CC32_TREE_CACHE+2)
    OR 17
    LD (CC32_TREE_CACHE+2),A
    JP context32_write_next

; Mode 5 converts result nodes to writable targets. Arithmetic children
; are deliberately not traversed as targets.
context32_lvalue:
    LD A,(CC32_TREE_CACHE)
    CP 57
    JP Z,context32_visit_done
    CP 107
    JP Z,context32_slice_target
    CP 108
    JP Z,context32_slice_target
    CP 96
    JP Z,context32_glob_target
    CP 1
    JP Z,context32_lvalue_undef
    CP 3
    JR Z,context32_lvalue_scalar
    CP 4
    JR Z,context32_lvalue_scalar
    CP 50
    JR Z,context32_lvalue_array
    CP 69
    JR Z,context32_lvalue_hash
    CP 5
    JP Z,context32_visit_done
    CP 55
    JP Z,context32_visit_done
    CP 56
    JP Z,context32_visit_done
    CP 71
    JP Z,context32_visit_done
    CP 51
    JR Z,context32_lvalue_element
    CP 70
    JR Z,context32_lvalue_element
    CP 76
    JR Z,context32_lvalue_element
    CP 77
    JR Z,context32_lvalue_element
    CP 78
    JR Z,context32_lvalue_element
    CP 83
    JR Z,context32_lvalue_element
    CP 84
    JR Z,context32_lvalue_element
    CP 135
    JP Z,context32_lvalue_element
    CP 52
    JP Z,context32_lvalue_element
    CP 123
    JP Z,context32_substr_alias
    CP 90
    JP Z,context32_substr_target
    CP 54
    JR Z,context32_lvalue_list
    LD A,(CC32_CONTEXT_MODE)
    CP 32
    JR NZ,context42_bad_target
    XOR A
    LD (CC32_CONTEXT_MODE),A
    JP context42_scalar_dispatch
context42_bad_target:
    LD A,1
    LD (CC32_DIAGNOSTIC_KIND),A
    LD A,MM_E_UNSUPPORTED
    JP context32_failed

; Reference operands preserve writable identity, but ordinary rvalues are
; legal too. Do-blocks and selected branches propagate reference context;
; calls/eval keep their normal scalar return-copy semantics.
context42_reference:
    LD A,(CC32_TREE_CACHE)
    CP 105
    JR Z,context42_reference_do
    CP 35
    JP Z,context32_right
    CP 36
    JP Z,context32_right
    CP 37
    JP Z,context32_right
    CP 48
    JP Z,context32_branches
    JP context32_lvalue
context42_reference_do:
    XOR A
    LD (CC32_TREE_CACHE+2),A
    CALL context32_write
    JP C,context32_failed
    LD HL,(CC32_TREE_CACHE+8)
    LD DE,(CC32_TREE_CACHE+10)
    LD A,43
    CALL context32_push
    JP C,context32_failed
    JP context32_visit_done
context32_lvalue_undef:
    LD A,(CC32_CONTEXT_MODE)
    CP 32
    JP Z,context32_visit_done
    LD A,(CC32_LIST_TARGET)
    OR A
    JR Z,context32_bad_undef
    LD HL,CC32_TREE_CACHE+16
    LD A,(HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    JR NZ,context32_bad_undef
    LD A,1
    LD (CC32_HAS_DISCARD),A
    JP context32_visit_done
context32_bad_undef:
    LD A,1
    LD (CC32_DIAGNOSTIC_KIND),A
    LD A,MM_E_UNSUPPORTED
    JP context32_failed
context32_lvalue_scalar:
    LD A,56
    JR context32_rekind
context32_lvalue_array:
    LD A,55
    JR context32_rekind
context32_lvalue_hash:
    LD A,71
context32_rekind:
    LD (CC32_TREE_CACHE),A
    LD HL,(CC32_TREE_ID)
    LD DE,(CC32_TREE_ID+2)
    CALL op32_view
    JP C,context32_failed
    LD A,(CC32_TREE_CACHE)
    LD (HL),A
    JP context32_visit_done
context32_lvalue_element:
    LD A,(CC32_TREE_CACHE+2)
    OR 1
    LD (CC32_TREE_CACHE+2),A
    JP context32_write_next
context32_lvalue_list:
    LD A,(CC32_TREE_CACHE+2)
    OR 64
    LD (CC32_TREE_CACHE+2),A
    CALL context32_write
    JP C,context32_failed
    LD HL,CC32_TREE_CACHE+8
    LD DE,CC32_CONTEXT_CHILD
    LD BC,4
    LDIR
    JP context32_items

; Argument modes retain aliases only for returned lvalues. Mode 7 is the
; foreach form: an existing indexed value is writable before iteration.
context32_argument:
    LD A,(CC32_TREE_CACHE)
    CP 107
    JP Z,context32_slice_argument
    CP 109
    JP Z,context32_list_slice_argument
    CP 108
    JP Z,context32_slice_argument
    CP 3
    JP Z,context32_lvalue_scalar
    CP 4
    JP Z,context32_lvalue_scalar
    CP 135
    JP Z,context32_lvalue_element
    CP 52
    JP Z,context32_lvalue_element
    CP 123
    JP Z,context32_substr_alias
    CP 90
    JP Z,context32_substr_target
    CP 54
    JP Z,context32_argument_items
    CP 35
    JP Z,context32_right
    CP 36
    JP Z,context32_right
    CP 37
    JP Z,context32_right
    CP 48
    JP Z,context32_branches
    CP 50
    JR Z,context32_argument_deferred
    CP 69
    JR Z,context32_argument_deferred
    CP 73
    JR Z,context32_argument_deferred
    CP 77
    JR Z,context59_argument_deref
    CP 78
    JR Z,context59_argument_deref
    CP 51
    JR Z,context32_argument_element
    CP 70
    JR Z,context32_argument_element
    CP 83
    JR Z,context32_argument_element
    CP 84
    JP NZ,context32_visit_done
context32_argument_element:
    LD A,(CC32_CONTEXT_MODE)
    CP 6
    JR Z,context32_argument_deferred
    LD A,(CC32_TREE_CACHE+2)
    AND 253
    OR 1
    LD (CC32_TREE_CACHE+2),A
    JP context32_write_next
context32_argument_deferred:
    LD A,(CC32_TREE_CACHE+2)
    OR 2
    LD (CC32_TREE_CACHE+2),A
    JP context32_write_next
context59_argument_deref:
    LD A,(CC32_CONTEXT_MODE)
    CP CTX59_SORT
    JR Z,context32_argument_deferred
    LD HL,CC32_TREE_CACHE+2
    SET 1,(HL)
    CALL context32_write
    JP C,context32_failed
    LD A,(CC32_TREE_CACHE)
    SUB 77
    ADD A,CTX59_DEREF_AV
context59_deref_child:
    LD HL,(CC32_TREE_CACHE+8)
    LD DE,(CC32_TREE_CACHE+10)
    CALL context32_push
    JP C,context32_failed
    JP context32_visit_done

; Perl_doref propagates the requested referent type to the expression
; that supplies a writable scalar, including both arms of a conditional.
; Function return values and constants keep their ordinary scalar behavior.
context59_deref_operand:
    LD A,(CC32_TREE_CACHE)
    CP 48
    JP Z,context32_branches
    CP 3
    JR Z,context59_deref_mark
    CP 4
    JR Z,context59_deref_mark
    CP 56
    JR Z,context59_deref_mark
    CP 51
    JR Z,context59_deref_mark
    CP 70
    JR Z,context59_deref_mark
    CP 83
    JR Z,context59_deref_mark
    CP 84
    JR Z,context59_deref_mark
    CP 76
    JP NZ,context32_visit_done
context59_deref_mark:
    LD HL,(CC32_TREE_ID)
    LD DE,(CC32_TREE_ID+2)
    CALL op32_view
    JP C,context32_failed
    INC HL
    INC HL
    INC HL
    LD A,(HL)
    AND 252
    LD B,A
    LD A,(CC32_CONTEXT_MODE)
    SUB CTX59_DEREF_SV-1
    OR B
    LD (HL),A
    LD A,(CC32_TREE_CACHE)
    CP 76
    JP NZ,context32_lvalue
    LD A,CTX59_DEREF_SV
    JP context59_deref_child
context32_argument_items:
    LD HL,CC32_TREE_CACHE+8
    LD DE,CC32_CONTEXT_CHILD
    LD BC,4
    LDIR
    JP context32_items
context32_substr_target:
    LD A,(CC32_TREE_CACHE+16)
    CP 4
    JR NZ,context32_substr_alias
    LD A,(CC32_CONTEXT_MODE)
    CP 5
    JP NZ,context32_visit_done
    LD A,MM_E_UNSUPPORTED
    JP context32_failed
context32_substr_alias:
    LD A,(CC32_CONTEXT_MODE)
    CP 5
    JR NZ,context32_substr_writable
    LD HL,(CC32_TREE_CACHE+8)
    LD DE,(CC32_TREE_CACHE+10)
    CALL op32_view
    JP C,context32_failed
    LD A,(HL)
    CP 1
    JP Z,context32_bad_undef
    CP O32_DRAFT_IV
    JP Z,context32_bad_undef
context32_substr_writable:
    LD A,(CC32_TREE_CACHE+2)
    OR 1
    LD (CC32_TREE_CACHE+2),A
    CALL context32_write
    JP C,context32_failed
    LD HL,(CC32_TREE_CACHE+8)
    LD DE,(CC32_TREE_CACHE+10)
    LD A,6
    CALL context32_push
    JP C,context32_failed
    JP context32_visit_done

; Mode 8 visits only implicit-return statements. The work vector retains
; nesting state, including branch alternatives, across every banked call.
CC32_CONTEXT_LAST EQU 0xC388
; Sort preserves element aliases. It does not impose a writable context
; on an entire dereferenced aggregate in its input list.
CTX59_SORT EQU 45
CTX59_DEREF_SV EQU 46
CTX59_DEREF_AV EQU 47
CTX59_DEREF_HV EQU 48
context32_tail:
    LD A,(CC32_CONTEXT_MODE)
    CP CTX59_SORT
    JP Z,context32_argument
    CP CTX59_DEREF_SV
    JP NC,context59_deref_operand
    CP 44
    JP Z,context59_local
    CP 17
    JP Z,warning56_void_siblings
    CP 16
    JP Z,warning56_void_node
    LD A,(CC32_TREE_CACHE)
    CP 104
    JP Z,context32_do_expression
    CP 29
    JR Z,context32_tail_expression
    CP 65
    JR Z,context32_tail_loop
    CP 15
    JR Z,context32_tail_block
    CP 25
    JP Z,context32_tail_warn
    CP 23
    JP NZ,context32_visit_done
    LD A,(CC32_TREE_CACHE+2)
    AND 4
    JP NZ,context32_visit_done
    LD A,(CC32_CONTEXT_MODE)
    CP 11
    JP NC,context32_branches
    CP 8
    JP Z,context32_branches
    LD A,(CC32_TREE_CACHE+2)
    OR 16
    LD (CC32_TREE_CACHE+2),A
    CALL context32_write
    JP C,context32_failed
    JP context32_branches
context32_tail_loop:
    LD A,(CC32_TREE_CACHE+2)
    AND 4
    JR Z,context32_tail_unspecified
    LD HL,(CC32_TREE_CACHE+8)
    LD DE,(CC32_TREE_CACHE+10)
    LD A,(CC32_CONTEXT_MODE)
    CALL context32_push
    JP C,context32_failed
    JP context32_visit_done
context32_tail_expression:
    LD A,(CC32_CONTEXT_MODE)
    CP 11
    JP NC,context32_do_expression
    LD A,(CC32_CONTEXT_MODE)
    CP 8
    JR Z,context32_tail_sub_expression
    LD HL,(CC32_TREE_ID)
    LD DE,(CC32_TREE_ID+2)
    CALL op32_view
    JP C,context32_failed
    LD (HL),94
    LD A,(CC32_TREE_CACHE+2)
    AND 16
    RRCA
    RRCA
    RRCA
    LD (CC32_TREE_CACHE+2),A
    CALL context32_write
    JP C,context32_failed
    LD A,(CC32_CONTEXT_MODE)
    CP 9
    LD A,0
    JR NZ,context32_tail_expression_mode
    LD A,3
    JR context32_tail_expression_mode
context32_tail_sub_expression:
    LD A,2
context32_tail_expression_mode:
    LD HL,(CC32_TREE_CACHE+8)
    LD DE,(CC32_TREE_CACHE+10)
    CALL context32_push
    JP C,context32_failed
    JP context32_visit_done
context32_tail_block:
    LD A,(CC32_CONTEXT_MODE)
    CP 11
    JR NC,context32_tail_block_children
    LD A,(CC32_CONTEXT_MODE)
    CP 8
    JR Z,context32_tail_block_children
    LD A,(CC32_TREE_CACHE+2)
    OR 16
    LD (CC32_TREE_CACHE+2),A
    CALL context32_write
    JP C,context32_failed
context32_tail_block_children:
    LD HL,CC32_TREE_CACHE+8
    LD DE,CC32_CONTEXT_CHILD
    LD BC,4
    LDIR
    LD HL,0
    LD (CC32_CONTEXT_LAST),HL
    LD (CC32_CONTEXT_LAST+2),HL
context32_tail_scan:
    LD HL,(CC32_CONTEXT_CHILD)
    LD DE,(CC32_CONTEXT_CHILD+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,context32_tail_found
    CALL op32_view
    JP C,context32_failed
    LD A,(HL)
    CP 16
    JR Z,context32_tail_advance
    PUSH HL
    LD HL,CC32_CONTEXT_CHILD
    LD DE,CC32_CONTEXT_LAST
    LD BC,4
    LDIR
    POP HL
context32_tail_advance:
    LD DE,12
    ADD HL,DE
    LD DE,CC32_CONTEXT_CHILD
    LD BC,4
    LDIR
    JR context32_tail_scan
context32_tail_found:
    LD HL,(CC32_CONTEXT_LAST)
    LD DE,(CC32_CONTEXT_LAST+2)
    LD A,(CC32_CONTEXT_MODE)
    CALL context32_push
    JP C,context32_failed
    JP context32_visit_done
context32_tail_warn:
    LD A,(CC32_CONTEXT_MODE)
    CP 11
    JP NC,context32_visit_done
    LD A,(CC32_CONTEXT_MODE)
    CP 8
    JP Z,context32_visit_done
    LD A,(CC32_TREE_CACHE+2)
    OR 32
    LD (CC32_TREE_CACHE+2),A
    JP context32_write_next
context32_tail_unspecified:
    LD A,(CC32_CONTEXT_MODE)
    CP 11
    JP NC,context32_visit_done
    LD A,(CC32_CONTEXT_MODE)
    CP 8
    JP Z,context32_visit_done
    LD A,(CC32_TREE_CACHE+2)
    OR 16
    LD (CC32_TREE_CACHE+2),A
    JP context32_write_next

context32_glob_target:
    LD A,(CC32_LIST_TARGET)
    OR A
    JP Z,context32_visit_done
    LD A,MM_E_UNSUPPORTED
    JP context32_failed
