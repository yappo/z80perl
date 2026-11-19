; A statement becomes definitely void when another statement follows it,
; or at the end of a main program. Do not warn while initially constructing
; DISCARD: a sub/module/eval may subsequently make that statement its result.
CC56_VOID_VALUE EQU 0xCA10
CC56_VOID_KIND EQU 0xCA14
warning56_statement:
    PUSH IY
    LD BC,0
    LD A,14
warning56_save_sem:
    PUSH BC
    DEC A
    JR NZ,warning56_save_sem
    LD IY,0
    ADD IY,SP
    PUSH IY
    POP DE
    LD HL,CC32_SEM
    LD BC,28
    LDIR
    LD HL,(CC32_SEM+24)
    LD DE,(CC32_SEM+26)
    LD A,16
    CALL context32_set
    EX AF,AF'
    PUSH IY
    POP HL
    LD DE,CC32_SEM
    LD BC,28
    LDIR
    LD HL,28
    ADD HL,SP
    LD SP,HL
    POP IY
    EX AF,AF'
    RET

warning56_void_node:
    LD A,(CC32_TREE_CACHE)
    CP 29
    JR Z,warning56_void_child
    CP 15
    JP Z,context32_tail_block_children
    CP 23
    JP Z,warning56_void_branches
    CP 54
    JP Z,warning56_void_list
    CP O32_DRAFT_IV
    JR Z,warning56_void_constant
    CP 1
    JP NZ,context32_visit_done
warning56_void_constant:
    LD A,(CC32_TREE_CACHE+3)
    BIT 4,A
    JP NZ,context32_visit_done
    LD A,90
    LD (WC41_BIT),A
    XOR A
    LD (WC41_POLICY),A
    LD HL,(CC32_TREE_CACHE+20)
    LD DE,(CC32_TREE_CACHE+22)
    CALL location32_view
    JP C,context32_failed
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    CALL warning41_enabled_mask
    JP C,context32_failed
    OR A
    JP Z,context32_visit_done
    LD (CC41_DIAG_MODE),A
    LD HL,(CC32_TREE_ID)
    LD DE,(CC32_TREE_ID+2)
    CALL draft32_view
    JP C,context32_failed
    PUSH HL
    LD DE,3
    ADD HL,DE
    SET 4,(HL)
    POP HL
    LD DE,16
    ADD HL,DE
    CALL named32_read_id
    LD (CC56_VOID_VALUE),HL
    LD (CC56_VOID_VALUE+2),DE
    CALL scalar32_capture
    JP C,context32_failed
    LD A,(S32_CACHE)
    LD (CC56_VOID_KIND),A
    OR A
    JP Z,context32_visit_done
    CP V32_PV
    JR Z,warning56_void_message
    CALL scalar32_local
    JP C,context32_failed
    LD HL,(S32_LOCAL_LENGTH)
    DEC HL
    LD A,H
    OR L
    JR NZ,warning56_void_message
    LD A,(S32_BYTES)
    CP 48
    JP Z,context32_visit_done
    CP 49
    JP Z,context32_visit_done
warning56_void_message:
    LD HL,(CC32_TREE_CACHE+20)
    LD DE,(CC32_TREE_CACHE+22)
    LD A,(CC41_DIAG_MODE)
    CALL warning41_compile_begin
    JP C,context32_failed
    LD HL,warning56_void_prefix
    CALL warning41_compile_text
    LD A,(CC56_VOID_KIND)
    CP V32_PV
    JR NZ,warning56_void_number
    LD HL,(CC56_VOID_VALUE)
    LD DE,(CC56_VOID_VALUE+2)
    CALL warning56_pretty
    JP C,context32_failed
    JR warning56_void_suffix
warning56_void_number:
    LD HL,(CC56_VOID_VALUE)
    LD DE,(CC56_VOID_VALUE+2)
    CALL scalar32_print
    JP C,context32_failed
warning56_void_suffix:
    LD HL,warning56_void_tail
    CALL warning41_compile_text
    LD HL,(CC41_DIAG_LOCATION)
    LD DE,(CC41_DIAG_LOCATION+2)
    CALL fold32_warning_location
    JP C,context32_failed
    CALL warning41_compile_finish
    JP C,context32_failed
    JP context32_visit_done
warning56_void_child:
    LD HL,(CC32_TREE_CACHE+8)
    LD DE,(CC32_TREE_CACHE+10)
    LD A,16
    CALL context32_push
    JP C,context32_failed
    JP context32_visit_done
warning56_void_list:
    LD HL,(CC32_TREE_CACHE+8)
    LD DE,(CC32_TREE_CACHE+10)
warning56_void_queue_siblings:
    LD A,17
    CALL context32_push
    JP C,context32_failed
    JP context32_visit_done
warning56_void_siblings:
    ; Queue the rest before this node: the work vector is a stack, whereas
    ; diagnostics must follow source order.
    LD HL,(CC32_TREE_CACHE+12)
    LD DE,(CC32_TREE_CACHE+14)
    LD A,17
    CALL context32_push
    JP C,context32_failed
    LD HL,(CC32_TREE_ID)
    LD DE,(CC32_TREE_ID+2)
    LD A,16
    CALL context32_push
    JP C,context32_failed
    JP context32_visit_done
warning56_void_branches:
    LD HL,(CC32_TREE_CACHE+8)
    LD DE,(CC32_TREE_CACHE+10)
    CALL op32_view
    JP C,context32_failed
    LD A,(HL)
    CP 1
    JR Z,warning56_void_constant_condition
    CP O32_DRAFT_IV
    JR Z,warning56_void_constant_condition
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    JR warning56_void_queue_siblings
warning56_void_constant_condition:
    LD HL,(CC32_TREE_CACHE+8)
    LD DE,(CC32_TREE_CACHE+10)
    CALL draft32_view
    JP C,context32_failed
    LD DE,16
    ADD HL,DE
    CALL named32_read_id
    CALL scalar32_truth
    JP C,context32_failed
    LD B,A
    LD A,(CC32_TREE_CACHE+2)
    AND 8
    RRCA
    RRCA
    RRCA
    XOR B
    PUSH AF
    LD HL,(CC32_TREE_CACHE+8)
    LD DE,(CC32_TREE_CACHE+10)
    CALL context32_sibling
    POP BC
    JP C,context32_failed
    LD HL,(CC32_CONTEXT_NEXT)
    LD DE,(CC32_CONTEXT_NEXT+2)
    LD A,B
    OR A
    JR NZ,warning56_void_chosen
    CALL context32_sibling
    JP C,context32_failed
    LD HL,(CC32_CONTEXT_NEXT)
    LD DE,(CC32_CONTEXT_NEXT+2)
warning56_void_chosen:
    LD A,16
    CALL context32_push
    JP C,context32_failed
    JP context32_visit_done
warning56_void_prefix:
    DB 'Useless use of a constant (',0
warning56_void_tail:
    DB ') in void context',0
