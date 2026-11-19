; The foreach list is compiled before opening its iterator scope.
CC32_FOR_MODE EQU 0xC450
CC32_FOR_ITER EQU 0xC454
CC32_FOR_EXIT EQU 0xC458
semantic32_header_our:
LD A,3
LD HL,4
JR semantic32_for_header
semantic32_header_my:
LD A,1
LD HL,4
JR semantic32_for_header
semantic32_header_var:
LD A,2
LD HL,3
JR semantic32_for_header
semantic32_header_default:
XOR A
LD HL,2
semantic32_for_header:
LD (CC32_FOR_MODE),A
CALL semantic32_rhs
RET C
CALL semantic32_foreach_arguments
RET C
CALL scope32_enter
RET C
semantic32_for_scope_ready:
LD A,(CC32_FOR_MODE)
OR A
JR Z,semantic32_for_default
CP 2
LD HL,1
JR Z,semantic32_for_name
INC HL
semantic32_for_name:
CALL compile32_rhs
RET C
LD HL,(CC32_FRAME+4)
LD DE,(CC32_FRAME+6)
LD A,(CC32_FOR_MODE)
CP 3
JR Z,semantic32_for_our
CP 1
JR NZ,semantic32_for_existing
XOR A
CALL symbol32_declare
RET C
CALL binding32_view
RET C
LD DE,24
ADD HL,DE
LD (HL),1
JR semantic32_for_ready
semantic32_for_our:
XOR A
CALL symbol32_our
RET C
LD HL,(NS32_OUR_ALIAS)
LD DE,(NS32_OUR_ALIAS+2)
CALL binding32_view
RET C
LD DE,24
ADD HL,DE
LD (HL),1
JR semantic32_for_ready
semantic32_for_existing:
XOR A
CALL symbol32_resolve
RET C
JR semantic32_for_ready
semantic32_for_default:
CALL symbol32_default
RET C
semantic32_for_ready:
LD A,65
CALL semantic32_setup
LD A,1
LD (CC32_NODE+2),A
LD HL,CC32_SYMBOL_BINDING
LD DE,CC32_NODE+16
LD BC,4
LDIR
JP semantic32_append
semantic32_foreach_arguments:
LD A,7
semantic59_alias_arguments:
PUSH AF
LD A,3
CALL context32_sem
POP BC
RET C
LD A,B
CALL context32_sem
RET C
JP semantic32_prepend_mark
semantic32_for:
CALL scope32_leave
RET C
CALL semantic32_first
RET C
LD HL,CC32_SEM
LD DE,CC32_CONDITION
LD BC,28
LDIR
LD HL,1
CALL semantic32_rhs
RET C
LD HL,CC32_SEM
LD DE,CC32_THEN
LD BC,28
LDIR
JR semantic32_build_for
semantic32_post_for:
CALL semantic32_first
RET C
LD HL,CC32_SEM
LD DE,CC32_THEN
LD BC,28
LDIR
LD HL,2
CALL semantic32_rhs
RET C
CALL semantic32_foreach_arguments
RET C
CALL scope32_enter
RET C
CALL symbol32_default
RET C
CALL semantic32_for_ready
RET C
CALL scope32_leave
RET C
LD HL,CC32_SEM
LD DE,CC32_CONDITION
LD BC,28
LDIR
semantic32_build_for:
LD HL,CC32_CONDITION+4
LD DE,CC32_LOOP_ENTER
LD BC,4
LDIR
LD HL,CC32_CONDITION+16
LD DE,CC32_SEM+16
LD BC,4
LDIR
LD A,66
CALL semantic32_setup
LD HL,CC32_THEN
LD DE,CC32_NODE+8
LD BC,4
LDIR
CALL semantic32_make
RET C
LD HL,CC32_NEW_OP
LD DE,CC32_FOR_ITER
LD BC,4
LDIR
LD A,67
CALL semantic32_setup
CALL semantic32_make
RET C
LD HL,CC32_NEW_OP
LD DE,CC32_FOR_EXIT
LD BC,4
LDIR
LD HL,CC32_FOR_ITER
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_THEN+4)
LD DE,(CC32_THEN+4+2)
LD A,4
CALL semantic32_edge
RET C
LD HL,CC32_FOR_ITER
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_LOOP_ENTER)
LD DE,(CC32_LOOP_ENTER+2)
LD A,4
CALL semantic32_edge
RET C
LD HL,CC32_FOR_ITER
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_LOOP_ENTER)
LD DE,(CC32_LOOP_ENTER+2)
LD A,24
CALL semantic32_edge
RET C
LD HL,CC32_FOR_EXIT
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_FOR_ITER)
LD DE,(CC32_FOR_ITER+2)
LD A,4
CALL semantic32_edge
RET C
LD HL,(CC32_LOOP_ENTER)
LD DE,(CC32_LOOP_ENTER+2)
CALL op32_view
RET C
LD DE,8
ADD HL,DE
LD DE,CC32_TREE_ID
LD BC,4
LDIR
LD HL,CC32_FOR_ITER
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_TREE_ID)
LD DE,(CC32_TREE_ID+2)
LD A,12
CALL semantic32_edge
RET C
LD HL,CC32_FOR_EXIT
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_FOR_ITER)
LD DE,(CC32_FOR_ITER+2)
LD A,12
CALL semantic32_edge
RET C
LD HL,CC32_CONDITION
LD DE,CC32_SEM
LD BC,28
LDIR
LD HL,CC32_LOOP_ENTER
LD DE,CC32_SEM+8
LD BC,4
LDIR
LD HL,CC32_LOOP_ENTER
LD DE,CC32_SEM+24
LD BC,4
LDIR
LD HL,CC32_FOR_EXIT
LD DE,CC32_SEM+4
LD BC,4
LDIR
LD HL,0
LD (CC32_SEM+12),HL
LD (CC32_SEM+14),HL
LD (CC32_SEM+20),HL
LD (CC32_SEM+22),HL
XOR A
RET

semantic32_header_open_default:
XOR A
LD (CC32_FOR_MODE),A
LD HL,1
CALL semantic32_rhs
RET C
CALL semantic32_foreach_arguments
RET C
JP semantic32_for_scope_ready
