; MAP/GREP/SORT keep the input list and block tree apart from loop edges.
CC32_LIST_BODY EQU 0xC500
CC32_LIST_BIND_A EQU 0xC520
CC32_LIST_BIND_B EQU 0xC524
CC32_LIST_MODE EQU 0xC528
CC32_LIST_ENTER EQU 0xC52C
CC32_LIST_STEP EQU 0xC530
semantic32_map_call:
XOR A
JR semantic42_list_call
semantic32_grep_call:
LD A,1
semantic42_list_call:
LD (CC32_LIST_MODE),A
LD HL,4
LD A,(CC32_RULE_LENGTH)
CP 4
JR NZ,semantic42_list_call_index
LD HL,65535
semantic42_list_call_index:
LD (CC32_LIST_ENTER),HL
LD HL,2
CALL semantic32_rhs
RET C
JR semantic42_list_body_loaded
semantic32_list_operator:
LD (CC32_LIST_MODE),A
LD HL,2
LD (CC32_LIST_ENTER),HL
JR semantic36_list_body
semantic32_map_expression:
XOR A
JR semantic36_expression_mode
semantic32_grep_expression:
LD A,1
semantic36_expression_mode:
LD (CC32_LIST_MODE),A
LD HL,3
LD (CC32_LIST_ENTER),HL
semantic36_list_body:
CALL semantic32_second
RET C
semantic42_list_body_loaded:
LD HL,CC32_SEM
LD DE,CC32_LIST_BODY
LD BC,28
LDIR
LD HL,(CC32_LIST_ENTER)
BIT 7,H
JR NZ,semantic42_list_empty
CALL semantic32_rhs
RET C
JR semantic32_list_operator_build
semantic42_list_empty:
CALL semantic32_clear
CALL semantic32_first_location
RET C
CALL semantic32_empty
RET C
JR semantic32_list_operator_build
; Expression-form map/grep has an implicit scope for each evaluation,
; including match state and local values. Reuse the ordinary block tree.
semantic32_list_expression:
CALL semantic32_first
RET C
LD HL,CC32_SEM
LD DE,CC32_BLOCK_SCOPE
LD BC,4
LDIR
CALL semantic32_second
RET C
LD A,1
CALL context32_sem
RET C
CALL semantic32_discard_build
RET C
LD HL,CC32_SEM
LD DE,CC32_BLOCK_BODY
LD BC,28
LDIR
LD HL,1
LD (CC32_BLOCK_CLOSE),HL
JP semantic32_block_loaded
semantic32_sort:
LD A,2
LD (CC32_LIST_MODE),A
LD HL,CC32_LIST_BODY
LD DE,CC32_LIST_BODY+1
LD BC,27
LD (HL),0
LDIR
CALL semantic32_second
RET C
LD HL,(CC32_SEM+8)
LD DE,(CC32_SEM+10)
CALL op32_view
RET C
LD A,(HL)
CP 54
JR NZ,semantic32_list_operator_build
LD DE,8
ADD HL,DE
LD A,(HL)
INC HL
OR (HL)
INC HL
OR (HL)
INC HL
OR (HL)
JP Z,semantic32_syntax
semantic32_list_operator_build:
LD A,(CC32_LIST_MODE)
CP 2
LD A,7
JR NZ,semantic59_list_input
LD A,CTX59_SORT
semantic59_list_input:
CALL semantic59_alias_arguments
RET C
LD A,(CC32_LIST_MODE)
CP 2
JR NZ,semantic32_operator_tail
LD HL,(CC32_LIST_BODY)
LD DE,(CC32_LIST_BODY+2)
LD A,H
OR L
OR D
OR E
JR Z,semantic32_operator_tail
CALL op32_view
RET C
LD DE,8
ADD HL,DE
LD C,(HL)
INC HL
LD B,(HL)
INC HL
LD E,(HL)
INC HL
LD D,(HL)
LD H,B
LD L,C
CALL op32_view
RET C
LD A,(HL)
CP 16
JR NZ,semantic32_operator_tail
LD HL,CC32_LIST_BODY
LD DE,CC32_LIST_BODY+1
LD BC,27
LD (HL),0
LDIR
semantic32_operator_tail:
LD A,(CC32_LIST_MODE)
OR A
LD A,10
JR NZ,semantic32_operator_tail_mode
LD A,9
semantic32_operator_tail_mode:
LD HL,(CC32_LIST_BODY+8)
LD DE,(CC32_LIST_BODY+10)
CALL context32_set
RET C
LD A,(CC32_LIST_MODE)
CP 2
LD A,95
JR NZ,semantic32_list_name_a
LD A,97
semantic32_list_name_a:
CALL symbol32_literal_global
RET C
LD HL,CC32_SYMBOL_BINDING
LD DE,CC32_LIST_BIND_A
LD BC,4
LDIR
LD HL,0
LD (CC32_LIST_BIND_B),HL
LD (CC32_LIST_BIND_B+2),HL
LD A,(CC32_LIST_MODE)
CP 2
JR NZ,semantic32_list_bindings
LD A,98
CALL symbol32_literal_global
RET C
LD HL,CC32_SYMBOL_BINDING
LD DE,CC32_LIST_BIND_B
LD BC,4
LDIR
semantic32_list_bindings:
CALL compiler32_sort_mode
RET C
LD A,92
CALL semantic32_setup
LD A,(CC32_LIST_MODE)
LD (CC32_NODE+2),A
LD HL,CC32_LIST_BIND_A
LD DE,CC32_NODE+16
LD BC,4
LDIR
LD HL,CC32_LIST_BIND_B
LD DE,CC32_NODE+24
LD BC,4
LDIR
CALL semantic32_append
RET C
LD HL,CC32_SEM+8
LD DE,CC32_LIST_ENTER
LD BC,4
LDIR
LD A,93
CALL semantic32_setup
LD A,(CC32_SORT_MODE)
LD (CC32_NODE+16),A
OR A
JR NZ,semantic32_sort_body_ready
LD HL,CC32_LIST_BODY
LD DE,CC32_NODE+8
LD BC,4
LDIR
semantic32_sort_body_ready:
CALL semantic32_make
RET C
LD HL,CC32_NEW_OP
LD DE,CC32_LIST_STEP
LD BC,4
LDIR
LD HL,CC32_LIST_STEP
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_LIST_BODY+4)
LD DE,(CC32_LIST_BODY+4+2)
LD A,4
CALL semantic32_edge
RET C
LD HL,CC32_LIST_STEP
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_LIST_ENTER)
LD DE,(CC32_LIST_ENTER+2)
LD A,4
CALL semantic32_edge
RET C
LD HL,(CC32_LIST_ENTER)
LD DE,(CC32_LIST_ENTER+2)
CALL op32_view
RET C
LD DE,8
ADD HL,DE
LD DE,CC32_TREE_ID
LD BC,4
LDIR
LD HL,CC32_LIST_STEP
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_TREE_ID)
LD DE,(CC32_TREE_ID+2)
LD A,12
CALL semantic32_edge
RET C
LD HL,CC32_LIST_STEP
LD DE,CC32_SEM+4
LD BC,4
LDIR
XOR A
RET
