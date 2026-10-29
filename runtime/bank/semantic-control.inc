; Control trees use child/sibling for structure, next for execution, and
; operand/aux for alternate execution edges. Tree edges remain acyclic.
CC32_BLOCK_SCOPE EQU 0xC270
CC32_BLOCK_ENTER EQU 0xC274
CC32_BLOCK_LEAVE EQU 0xC278
CC32_BRANCH EQU 0xC27C
CC32_JOIN EQU 0xC280
CC32_BLOCK_BODY EQU 0xC2E0
CC32_CONDITION EQU 0xC300
CC32_THEN EQU 0xC320
CC32_ELSE EQU 0xC340
CC32_CONTROL_FLAGS EQU 0xC360
CC32_LOOP_ENTER EQU 0xC364
CC32_CONTROL_MODE EQU 0xC368

CC32_BLOCK_CLOSE EQU 0xC268
semantic32_block:
    LD HL,3
    LD (CC32_BLOCK_CLOSE),HL
    LD HL,1
    CALL semantic32_rhs
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_BLOCK_SCOPE
    LD BC,4
    LDIR
    LD HL,2
    CALL semantic32_rhs
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_BLOCK_BODY
    LD BC,28
    LDIR
    LD HL,0
    CALL compile32_rhs
    RET C
    LD HL,CC32_FRAME+20
    LD DE,CC32_SEM+16
    LD BC,4
    LDIR
semantic32_block_loaded:
    CALL scope32_leave
    RET C
    LD A,15
    CALL semantic32_setup
    LD HL,CC32_BLOCK_SCOPE
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    CALL semantic32_make
    RET C
    LD HL,CC32_NEW_OP
    LD DE,CC32_BLOCK_ENTER
    LD BC,4
    LDIR
    LD A,16
    CALL semantic32_setup
    LD HL,(CC32_BLOCK_CLOSE)
    CALL compile32_rhs
    RET C
    LD HL,CC32_FRAME+20
    LD DE,CC32_NODE+20
    LD BC,4
    LDIR
    CALL semantic32_make
    RET C
    LD HL,CC32_NEW_OP
    LD DE,CC32_BLOCK_LEAVE
    LD BC,4
    LDIR
    LD HL,(CC32_BLOCK_BODY)
    LD DE,(CC32_BLOCK_BODY+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,semantic32_empty_block
    LD HL,CC32_BLOCK_BODY
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_BLOCK_ENTER)
    LD DE,(CC32_BLOCK_ENTER+2)
    LD A,4
    CALL semantic32_edge
    RET C
    LD HL,CC32_BLOCK_BODY+8
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_BLOCK_ENTER)
    LD DE,(CC32_BLOCK_ENTER+2)
    LD A,8
    CALL semantic32_edge
    RET C
    LD HL,CC32_BLOCK_LEAVE
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_BLOCK_BODY+4)
    LD DE,(CC32_BLOCK_BODY+4+2)
    LD A,4
    CALL semantic32_edge
    RET C
    LD HL,CC32_BLOCK_LEAVE
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_BLOCK_BODY+24)
    LD DE,(CC32_BLOCK_BODY+24+2)
    LD A,12
    CALL semantic32_edge
    RET C
    JR semantic32_block_ready
semantic32_empty_block:
    LD HL,CC32_BLOCK_LEAVE
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_BLOCK_ENTER)
    LD DE,(CC32_BLOCK_ENTER+2)
    LD A,4
    CALL semantic32_edge
    RET C
    LD HL,CC32_BLOCK_LEAVE
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_BLOCK_ENTER)
    LD DE,(CC32_BLOCK_ENTER+2)
    LD A,8
    CALL semantic32_edge
    RET C
semantic32_block_ready:
    LD HL,CC32_BLOCK_ENTER
    LD DE,CC32_SEM
    LD BC,4
    LDIR
    LD HL,CC32_BLOCK_LEAVE
    LD DE,CC32_SEM+4
    LD BC,4
    LDIR
    LD HL,CC32_BLOCK_ENTER
    LD DE,CC32_SEM+8
    LD BC,4
    LDIR
    LD HL,CC32_BLOCK_ENTER
    LD DE,CC32_SEM+24
    LD BC,4
    LDIR
    LD HL,0
    LD (CC32_SEM+12),HL
    LD (CC32_SEM+14),HL
    LD (CC32_SEM+20),HL
    LD (CC32_SEM+22),HL
    XOR A
    RET
semantic32_bare:
    CALL semantic32_first
    RET C
    LD A,67
    CALL semantic32_setup
    CALL semantic32_make
    RET C
    LD HL,CC32_NEW_OP
    LD DE,CC32_JOIN
    LD BC,4
    LDIR
    LD HL,CC32_JOIN
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_SEM+4)
    LD DE,(CC32_SEM+4+2)
    LD A,4
    CALL semantic32_edge
    RET C
    LD HL,CC32_JOIN
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+8+2)
    LD A,12
    CALL semantic32_edge
    RET C
    LD A,65
    CALL semantic32_setup
    LD A,4
    LD (CC32_NODE+2),A
    LD HL,CC32_SEM
    LD DE,CC32_NODE+4
    LD BC,4
    LDIR
    LD HL,CC32_SEM+8
    LD DE,CC32_NODE+8
    LD BC,4
    LDIR
    LD HL,CC32_JOIN
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    LD HL,CC32_JOIN
    LD DE,CC32_NODE+24
    LD BC,4
    LDIR
    CALL semantic32_make
    RET C
    LD HL,CC32_NEW_OP
    LD DE,CC32_LOOP_ENTER
    LD BC,4
    LDIR
    LD HL,CC32_LOOP_ENTER
    LD DE,CC32_SEM
    LD BC,4
    LDIR
    LD HL,CC32_JOIN
    LD DE,CC32_SEM+4
    LD BC,4
    LDIR
    LD HL,CC32_LOOP_ENTER
    LD DE,CC32_SEM+8
    LD BC,4
    LDIR
    LD HL,CC32_LOOP_ENTER
    LD DE,CC32_SEM+24
    LD BC,4
    LDIR
    LD HL,0
    LD (CC32_SEM+12),HL
    LD (CC32_SEM+14),HL
    LD (CC32_SEM+20),HL
    LD (CC32_SEM+22),HL
    XOR A
    RET
; A=branch flags. Mode0 is if/unless, mode1 is while/until.
semantic32_if:
    XOR A
    LD (CC32_CONTROL_FLAGS),A
    LD (CC32_CONTROL_MODE),A
    JR semantic32_if_parts
semantic32_unless:
    LD A,8
    LD (CC32_CONTROL_FLAGS),A
    XOR A
    LD (CC32_CONTROL_MODE),A
semantic32_if_parts:
    LD HL,5
    CALL semantic32_rhs
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_ELSE
    LD BC,28
    LDIR
    JR semantic32_common_parts
semantic32_while:
    LD A,4
    JR semantic32_while_flags
semantic32_until:
    LD A,12
semantic32_while_flags:
    LD (CC32_CONTROL_FLAGS),A
    LD A,1
    LD (CC32_CONTROL_MODE),A
semantic32_common_parts:
    LD HL,2
    CALL semantic32_rhs
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_CONDITION
    LD BC,28
    LDIR
    LD HL,4
    CALL semantic32_rhs
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_THEN
    LD BC,28
    LDIR
    JR semantic32_build_branch
semantic32_post_if:
    XOR A
    JR semantic32_post_flags
semantic32_post_unless:
    LD A,8
    JR semantic32_post_flags
semantic32_post_while:
    LD A,4
    JR semantic32_post_flags
semantic32_post_until:
    LD A,12
semantic32_post_flags:
    LD (CC32_CONTROL_FLAGS),A
    AND 4
    JR Z,semantic32_post_mode
    LD A,3
semantic32_post_mode:
    LD (CC32_CONTROL_MODE),A
    LD HL,2
    CALL semantic32_rhs
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_CONDITION
    LD BC,28
    LDIR
    LD HL,0
    CALL semantic32_rhs
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_THEN
    LD BC,28
    LDIR
    CALL semantic32_do_postcheck
    RET C
    LD HL,CC32_ELSE
    LD DE,CC32_ELSE+1
    LD BC,27
    LD (HL),0
    LDIR
semantic32_build_branch:
    CALL semantic47_loop_condition
    RET C
    LD HL,CC32_CONDITION
    LD DE,CC32_SEM
    LD BC,28
    LDIR
    LD A,23
    CALL semantic32_setup
    LD A,(CC32_CONTROL_FLAGS)
    LD (CC32_NODE+2),A
    LD HL,CC32_CONDITION+8
    LD DE,CC32_NODE+8
    LD BC,4
    LDIR
    CALL semantic32_make
    RET C
    LD HL,CC32_NEW_OP
    LD DE,CC32_BRANCH
    LD BC,4
    LDIR
    LD A,(CC32_CONTROL_MODE)
    AND 1
    LD A,24
    JR Z,semantic32_join_kind
    LD A,67
semantic32_join_kind:
    CALL semantic32_setup
    CALL semantic32_make
    RET C
    LD HL,CC32_NEW_OP
    LD DE,CC32_JOIN
    LD BC,4
    LDIR
    LD HL,CC32_BRANCH
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_CONDITION+4)
    LD DE,(CC32_CONDITION+4+2)
    LD A,4
    CALL semantic32_edge
    RET C
    LD HL,CC32_THEN
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_BRANCH)
    LD DE,(CC32_BRANCH+2)
    LD A,4
    CALL semantic32_edge
    RET C
    LD HL,CC32_THEN+8
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_CONDITION+8)
    LD DE,(CC32_CONDITION+8+2)
    LD A,12
    CALL semantic32_edge
    RET C
    LD A,(CC32_CONTROL_MODE)
    AND 1
    JP NZ,semantic32_while_links
    LD HL,CC32_JOIN
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_THEN+4)
    LD DE,(CC32_THEN+4+2)
    LD A,4
    CALL semantic32_edge
    RET C
    LD HL,(CC32_ELSE)
    LD DE,(CC32_ELSE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,semantic32_without_else
    LD HL,CC32_ELSE
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_BRANCH)
    LD DE,(CC32_BRANCH+2)
    LD A,16
    CALL semantic32_edge
    RET C
    LD HL,CC32_JOIN
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_ELSE+4)
    LD DE,(CC32_ELSE+4+2)
    LD A,4
    CALL semantic32_edge
    RET C
    LD HL,CC32_ELSE+8
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_THEN+8)
    LD DE,(CC32_THEN+8+2)
    LD A,12
    CALL semantic32_edge
    RET C
    LD HL,CC32_JOIN
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_ELSE+8)
    LD DE,(CC32_ELSE+8+2)
    LD A,12
    CALL semantic32_edge
    RET C
    JR semantic32_if_ready
semantic32_without_else:
    LD HL,CC32_JOIN
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_BRANCH)
    LD DE,(CC32_BRANCH+2)
    LD A,16
    CALL semantic32_edge
    RET C
    LD HL,CC32_JOIN
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_THEN+8)
    LD DE,(CC32_THEN+8+2)
    LD A,12
    CALL semantic32_edge
    RET C
semantic32_if_ready:
    LD HL,CC32_CONDITION
    LD DE,CC32_SEM
    LD BC,4
    LDIR
    LD HL,CC32_JOIN
    LD DE,CC32_SEM+4
    LD BC,4
    LDIR
    LD HL,CC32_BRANCH
    LD DE,CC32_SEM+8
    LD BC,4
    LDIR
    LD HL,CC32_BRANCH
    LD DE,CC32_SEM+24
    LD BC,4
    LDIR
    LD HL,0
    LD (CC32_SEM+12),HL
    LD (CC32_SEM+14),HL
    LD (CC32_SEM+20),HL
    LD (CC32_SEM+22),HL
    XOR A
    RET
semantic32_while_links:
    LD HL,CC32_CONDITION
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_THEN+4)
    LD DE,(CC32_THEN+4+2)
    LD A,4
    CALL semantic32_edge
    RET C
    LD HL,CC32_JOIN
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_BRANCH)
    LD DE,(CC32_BRANCH+2)
    LD A,16
    CALL semantic32_edge
    RET C
    LD HL,CC32_JOIN
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_THEN+8)
    LD DE,(CC32_THEN+8+2)
    LD A,12
    CALL semantic32_edge
    RET C
    LD A,65
    CALL semantic32_setup
    LD A,(CC32_CONTROL_MODE)
    AND 2
    LD (CC32_NODE+2),A
    LD A,(CC32_CONTROL_MODE)
    AND 8
    LD HL,CC32_CONDITION
    JR Z,semantic32_loop_initial_ready
    LD HL,CC32_THEN
semantic32_loop_initial_ready:
    LD DE,CC32_NODE+4
    LD BC,4
    LDIR
    LD HL,CC32_BRANCH
    LD DE,CC32_NODE+8
    LD BC,4
    LDIR
    LD A,(CC32_CONTROL_MODE)
    AND 4
    LD HL,CC32_CONDITION
    JR Z,semantic32_while_next_ready
    LD HL,CC32_CFOR_UPDATE
semantic32_while_next_ready:
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    LD HL,CC32_JOIN
    LD DE,CC32_NODE+24
    LD BC,4
    LDIR
    CALL semantic32_make
    RET C
    LD HL,CC32_NEW_OP
    LD DE,CC32_LOOP_ENTER
    LD BC,4
    LDIR
    LD HL,CC32_LOOP_ENTER
    LD DE,CC32_SEM
    LD BC,4
    LDIR
    LD HL,CC32_JOIN
    LD DE,CC32_SEM+4
    LD BC,4
    LDIR
    LD HL,CC32_LOOP_ENTER
    LD DE,CC32_SEM+8
    LD BC,4
    LDIR
    LD HL,CC32_LOOP_ENTER
    LD DE,CC32_SEM+24
    LD BC,4
    LDIR
    LD HL,0
    LD (CC32_SEM+12),HL
    LD (CC32_SEM+14),HL
    LD (CC32_SEM+20),HL
    LD (CC32_SEM+22),HL
    XOR A
    RET
semantic32_loop_control:
    LD (CC32_CONTROL_FLAGS),A
    CALL semantic32_first
    RET C
    LD A,68
    CALL semantic32_setup
    LD A,(CC32_CONTROL_FLAGS)
    LD (CC32_NODE+2),A
    JP semantic32_leaf
