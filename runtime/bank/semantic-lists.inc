; Comma chains extend one LIST in place. Operand caches the last child;
; aux caches its execution tail. Both are full-width OP IDs.
CC32_LIST_CACHE EQU 0xC3A0
CC32_LIST_EXTENDING EQU 0xC3C1
semantic32_comma:
CALL semantic32_first
RET C
LD HL,2
CALL semantic32_right
RET C
semantic32_combine_list:
XOR A
LD (CC32_LIST_EXTENDING),A
LD HL,(CC32_SEM+8)
LD DE,(CC32_SEM+10)
CALL op32_view
RET C
LD DE,CC32_LIST_CACHE
LD BC,32
LDIR
LD A,(CC32_LIST_CACHE)
CP 54
JR NZ,semantic32_list_new
LD A,(CC32_LIST_CACHE+3)
AND 64
JR NZ,semantic32_list_new
LD HL,(CC32_LIST_CACHE+16)
LD DE,(CC32_LIST_CACHE+18)
LD A,H
OR L
OR D
OR E
JR NZ,semantic32_list_extend
semantic32_list_new:
LD HL,CC32_RIGHT
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_SEM+4)
LD DE,(CC32_SEM+4+2)
LD A,4
CALL semantic32_edge
RET C
LD HL,CC32_RIGHT+8
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_SEM+8)
LD DE,(CC32_SEM+8+2)
LD A,12
CALL semantic32_edge
RET C
LD HL,CC32_RIGHT+4
LD DE,CC32_SEM+4
LD BC,4
LDIR
CALL semantic32_wrap_list
RET C
JR semantic32_list_tail
semantic32_list_extend:
; Earlier children already have scalar-comma context. Only the previous
; last child changes to void and the new last child needs scalar context.
LD A,1
LD (CC32_LIST_EXTENDING),A
LD HL,(CC32_LIST_CACHE+16)
LD DE,(CC32_LIST_CACHE+18)
CALL context32_set
RET C
LD HL,(CC32_RIGHT+8)
LD DE,(CC32_RIGHT+10)
XOR A
CALL context32_set
RET C
LD HL,CC32_RIGHT
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_LIST_CACHE+24)
LD DE,(CC32_LIST_CACHE+24+2)
LD A,4
CALL semantic32_edge
RET C
LD HL,CC32_SEM+8
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_RIGHT+4)
LD DE,(CC32_RIGHT+4+2)
LD A,4
CALL semantic32_edge
RET C
LD HL,CC32_RIGHT+8
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_LIST_CACHE+16)
LD DE,(CC32_LIST_CACHE+16+2)
LD A,12
CALL semantic32_edge
RET C
semantic32_list_tail:
LD HL,CC32_RIGHT+8
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_SEM+8)
LD DE,(CC32_SEM+8+2)
LD A,16
CALL semantic32_edge
RET C
LD HL,CC32_RIGHT+4
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_SEM+8)
LD DE,(CC32_SEM+8+2)
LD A,24
CALL semantic32_edge
RET C
LD A,(CC32_LIST_EXTENDING)
OR A
RET NZ
XOR A
JP context32_sem
semantic32_wrap_list:
LD A,54
CALL semantic32_setup
CALL semantic32_append
RET C
JP semantic32_prepend_mark
semantic32_empty:
JP semantic32_wrap_list
semantic32_empty_expression:
CALL semantic32_first_location
RET C
CALL semantic32_empty
RET C
JP semantic42_parenthesis_flag
semantic32_scalar:
CALL semantic32_second
RET C
XOR A
CALL context32_sem
RET C
LD A,63
CALL semantic32_setup
JP semantic32_append
semantic32_diagnostic:
LD HL,1
JR semantic32_diagnostic_rhs
semantic32_diagnostic_call:
LD HL,2
semantic32_diagnostic_rhs:
CALL semantic32_rhs
RET C
JR semantic32_diagnostic_loaded
semantic32_diagnostic_empty:
CALL semantic32_empty_expression
RET C
semantic32_diagnostic_loaded:
LD A,3
CALL context32_sem
RET C
CALL semantic32_prepend_mark
RET C
; Diagnostic suffixes belong to the WARN/DIE keyword, even when argument
; tokens start on another line. Keep the arguments' own OP locations intact.
LD HL,0
CALL compile32_rhs
RET C
LD HL,CC32_FRAME+20
LD DE,CC32_SEM+16
LD BC,4
LDIR
LD A,(CC32_FRAME+4)
CALL semantic32_setup
LD A,20
LD (CC32_NODE+2),A
JP semantic32_append
semantic32_default:
CALL semantic32_first_location
RET C
CALL symbol32_default
RET C
LD A,4
CALL semantic32_setup
LD HL,CC32_SYMBOL_BINDING
LD DE,CC32_NODE+16
LD BC,4
LDIR
JP semantic32_leaf
semantic32_print_empty:
CALL semantic32_default
RET C
JP semantic32_print_arguments

semantic32_discard_build:
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    LD A,(HL)
    CP 165
    JP Z,semantic32_discard_marked
    CP 112
    JP Z,semantic32_discard_marked
    CP 111
    JP Z,semantic32_discard_marked
    CP 107
    JP Z,semantic32_discard_marked
    CP 109
    JP Z,semantic32_discard_marked
    CP 108
    JP Z,semantic32_discard_marked
    CP 105
    JR Z,semantic32_discard_marked
    CP 101
    JR Z,semantic32_discard_marked
    CP 30
    JR Z,semantic32_discard_marked
    CP 34
    JR Z,semantic32_discard_marked
    CP 35
    JR Z,semantic32_discard_marked
    CP 36
    JR Z,semantic32_discard_marked
    CP 37
    JR Z,semantic32_discard_marked
    CP 48
    JR Z,semantic32_discard_marked
    CP 50
    JR Z,semantic32_discard_marked
    CP 54
    JR Z,semantic32_discard_marked
    CP 58
    JR Z,semantic32_discard_marked
    CP 69
    JR Z,semantic32_discard_marked
    CP 72
    JR Z,semantic32_discard_marked
    CP 73
    JR Z,semantic32_discard_marked
    CP 77
    JR Z,semantic32_discard_marked
    CP 78
    JR Z,semantic32_discard_marked
    CP 92
    JP NZ,semantic32_discard_one
semantic32_discard_marked:
    CALL semantic32_prepend_mark
    RET C
    LD A,29
    CALL semantic32_setup
    LD A,16
    LD (CC32_NODE+2),A
    JP semantic32_append
