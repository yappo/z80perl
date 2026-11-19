; C-for is the existing loop graph plus a scoped initializer and a
; distinct next edge. All IDs below are borrowed synchronous action scratch.
CC32_CFOR_INIT EQU 0xC500
CC32_CFOR_UPDATE EQU 0xC4E0
semantic32_for_open:
    LD HL,2
    CALL semantic32_rhs
    RET C
    JP semantic32_first_location
semantic32_cfor_init:
    CALL semantic32_discard
    RET C
    JP symbol32_introduce
semantic32_condition_true:
    LD A,O32_DRAFT_IV
    CALL semantic32_setup
    LD HL,1
    LD (CC32_NODE+16),HL
    JP semantic32_leaf
semantic32_cfor:
    LD HL,1
    CALL semantic32_rhs
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_CFOR_INIT
    LD BC,28
    LDIR
    LD HL,5
    CALL semantic32_rhs
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_CFOR_UPDATE
    LD BC,28
    LDIR
    LD HL,7
    CALL semantic32_rhs
    RET C
    LD HL,CC32_CFOR_UPDATE
    LD DE,CC32_RIGHT
    LD BC,28
    LDIR
    CALL semantic32_combine
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_THEN
    LD BC,28
    LDIR
    LD HL,3
    CALL semantic32_rhs
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_CONDITION
    LD BC,28
    LDIR
    LD HL,(CC32_CFOR_UPDATE)
    LD DE,(CC32_CFOR_UPDATE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,semantic32_cfor_update_ready
    LD HL,CC32_CONDITION
    LD DE,CC32_CFOR_UPDATE
    LD BC,4
    LDIR
semantic32_cfor_update_ready:
    LD A,4
    LD (CC32_CONTROL_FLAGS),A
    LD A,5
    LD (CC32_CONTROL_MODE),A
    CALL semantic32_build_branch
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_BLOCK_BODY
    LD BC,28
    LDIR
    CALL semantic32_first
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_BLOCK_SCOPE
    LD BC,4
    LDIR
    LD HL,7
    LD (CC32_BLOCK_CLOSE),HL
    CALL semantic32_block_loaded
    RET C
    ; Perl scopes the initializer's my, but its local belongs to the
    ; enclosing runtime scope. Enter the loop scope after initialization.
    LD HL,CC32_SEM
    LD DE,CC32_RIGHT
    LD BC,28
    LDIR
    LD HL,CC32_CFOR_INIT
    LD DE,CC32_SEM
    LD BC,28
    LDIR
    JP semantic32_combine

semantic32_aand:
    LD A,35
    JR semantic32_short_assign
semantic32_aor:
    LD A,36
    JR semantic32_short_assign
semantic32_ador:
    LD A,37
semantic32_short_assign:
    LD (CC32_ACTION),A
    CALL semantic32_first
    RET C
    CALL semantic32_scalar_lvalue
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_CONDITION
    LD BC,28
    LDIR
    LD HL,2
    CALL semantic32_rhs
    RET C
    LD A,57
    CALL semantic32_setup
    LD A,1
    LD (CC32_NODE+2),A
    CALL semantic32_append
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_THEN
    LD BC,28
    LDIR
    CALL semantic32_selection_nodes
    RET C
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    INC HL
    INC HL
    SET 4,(HL)
    XOR A
    RET

semantic32_do:
    CALL semantic32_second
    RET C
semantic38_do_loaded:
    LD HL,CC32_SEM
    LD DE,CC32_EVAL_BODY
    LD BC,28
    LDIR
    LD A,106
    CALL semantic32_setup
    CALL semantic32_make
    RET C
    CALL semantic32_copy_new_edge
    LD HL,(CC32_EVAL_BODY+4)
    LD DE,(CC32_EVAL_BODY+6)
    LD A,4
    CALL semantic32_edge
    RET C
    LD HL,(CC32_EVAL_BODY+8)
    LD DE,(CC32_EVAL_BODY+10)
    LD A,12
    CALL semantic32_edge
    RET C
    CALL semantic32_first
    RET C
    LD A,105
    CALL semantic32_setup
    LD HL,CC32_EVAL_BODY+8
    LD DE,CC32_NODE+8
    LD BC,4
    LDIR
    CALL semantic32_leaf
    RET C
    XOR A
    JP context32_sem

; The DO node carries ordinary call-context modes; its body keeps the
; enclosing sub's wantarray. Only the block's final expression changes mode.
context32_do:
    CALL context32_call_write
    JP C,context32_failed
    LD HL,(CC32_TREE_CACHE+8)
    LD DE,(CC32_TREE_CACHE+10)
    LD A,(CC32_CONTEXT_MODE)
    ADD A,11
    CALL context32_push
    JP C,context32_failed
    JP context32_visit_done
context32_do_expression:
    LD HL,(CC32_TREE_ID)
    LD DE,(CC32_TREE_ID+2)
    CALL op32_view
    JP C,context32_failed
    LD (HL),104
    LD A,(CC32_CONTEXT_MODE)
    SUB 11
    JP context32_tail_expression_mode

semantic32_do_postcheck:
    LD A,(CC32_CONTROL_MODE)
    CP 3
    JR NZ,semantic32_do_postcheck_no
    LD HL,(CC32_THEN+8)
    LD DE,(CC32_THEN+10)
    CALL op32_view
    RET C
    LD A,(HL)
    CP 29
    JR NZ,semantic32_do_postcheck_no
    LD DE,8
    ADD HL,DE
    CALL named32_read_id
    CALL op32_view
    RET C
    LD A,(HL)
    CP 105
    JR NZ,semantic32_do_postcheck_no
    LD A,11
    LD (CC32_CONTROL_MODE),A
semantic32_do_postcheck_no:
    XOR A
    RET

semantic32_aslice:
    LD A,107
    LD B,2
    JR semantic32_slice
semantic32_hslice:
    LD A,108
    LD B,4
semantic32_slice:
    LD (CC32_COLLECTION_KIND),A
    LD A,B
    LD (CC32_COLLECTION_SIGIL),A
    LD HL,2
    CALL semantic32_rhs
    RET C
    LD A,3
    CALL context32_sem
    RET C
    CALL semantic32_prepend_mark
    RET C
    LD HL,0
    CALL compile32_rhs
    RET C
    LD HL,(CC32_FRAME+4)
    LD DE,(CC32_FRAME+6)
    LD A,(CC32_COLLECTION_SIGIL)
    CALL symbol32_resolve
    RET C
    LD A,(CC32_COLLECTION_KIND)
    CALL semantic32_setup
    LD HL,CC32_SYMBOL_BINDING
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    CALL compiler32_pad_slot
    RET C
    JP semantic32_append
context32_slice_target:
    LD A,(CC32_TREE_CACHE+2)
    OR 65
    LD (CC32_TREE_CACHE+2),A
    JP context32_write_next
context32_slice_argument:
    LD A,(CC32_TREE_CACHE+2)
    OR 64
    LD (CC32_TREE_CACHE+2),A
    JP context32_argument_element

semantic32_list_slice_base:
    CALL semantic32_first
    RET C
    LD A,3
    CALL context32_sem
    RET C
    LD A,6
    CALL context32_sem
    RET C
    CALL semantic32_prepend_mark
    RET C
    LD A,110
    CALL semantic32_setup
    JP semantic32_append
semantic32_array_slice:
    LD A,107
    JR semantic32_indirect_slice
semantic32_hash_slice:
    LD A,108
    JR semantic32_indirect_slice
semantic32_list_slice:
    LD A,109
semantic32_indirect_slice:
    LD (CC32_COLLECTION_KIND),A
    LD HL,1
    CALL semantic32_rhs
    RET C
    LD A,3
    CALL context32_sem
    RET C
    CALL semantic32_prepend_mark
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_RIGHT
    LD BC,28
    LDIR
    CALL semantic32_first
    RET C
    CALL semantic32_combine
    RET C
    LD A,(CC32_COLLECTION_KIND)
    CALL semantic32_setup
    LD A,128
    LD (CC32_NODE+2),A
    JP semantic32_append

semantic32_ref_slice_base:
    LD A,77
    JR semantic32_slice_ref_base
semantic32_href_slice_base:
    LD A,78
semantic32_slice_ref_base:
    LD (CC32_COLLECTION_KIND),A
    CALL semantic32_first
    RET C
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    LD A,(CC32_COLLECTION_KIND)
    LD (HL),A
    INC HL
    INC HL
    SET 0,(HL)
    XOR A
    RET

semantic32_parenthesized:
    CALL semantic32_second
    RET C
semantic42_parenthesis_flag:
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    INC HL
    INC HL
    INC HL
    ; OP flags bit 14 records parentheses; bit 15 belongs to the collector.
    SET 6,(HL)
    XOR A
    RET
semantic32_repeat:
    CALL semantic32_first
    RET C
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    LD A,(HL)
    CP 54
    LD A,16
    JR Z,semantic32_repeat_flags
    INC HL
    INC HL
    INC HL
    BIT 6,(HL)
    LD A,0
    JR Z,semantic32_repeat_flags
    LD A,16
semantic32_repeat_flags:
    LD (CC32_COLLECTION_FLAGS),A
    CALL semantic32_prepend_mark
    RET C
    LD HL,2
    CALL semantic32_right
    RET C
    LD A,111
    LD (CC32_ACTION),A
    CALL semantic32_setup
    LD A,(CC32_COLLECTION_FLAGS)
    OR 8
    LD (CC32_NODE+2),A
    JP semantic32_binary_flags
context32_repeat:
    CALL context32_flag
    JP C,context32_failed
    LD A,(CC32_TREE_CACHE+2)
    AND 16
    JP Z,context32_visit_done
    LD HL,(CC32_TREE_CACHE+8)
    LD DE,(CC32_TREE_CACHE+10)
    LD A,(CC32_CONTEXT_MODE)
    CALL context32_push
    JP C,context32_failed
    JP context32_visit_done

semantic32_local_aslice:
    CALL semantic32_aslice
    JR semantic32_local_slice_flag
semantic32_local_hslice:
    CALL semantic32_hslice
    JR semantic32_local_slice_flag
semantic32_local_aelem:
    LD A,51
    LD B,2
    CALL semantic32_element
semantic32_local_slice_flag:
    RET C
    CALL compiler32_hint_block
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    INC HL
    INC HL
    SET 4,(HL)
    SET 0,(HL)
    XOR A
    RET

context32_list_slice_argument:
    LD A,(CC32_TREE_CACHE+2)
    OR 64
    LD (CC32_TREE_CACHE+2),A
    JP context32_write_next
