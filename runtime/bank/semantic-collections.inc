; Collection expressions borrow managed binding IDs. List assignment
; freezes RHS values after evaluating targets, immediately before writes.
CC32_ASSIGN_LEFT EQU 0xC400
CC32_ASSIGN_RIGHT EQU 0xC420
CC32_COLLECTION_KIND EQU 0xC440
CC32_COLLECTION_SIGIL EQU 0xC441
CC32_COLLECTION_FLAGS EQU 0xC442
CC32_COLLECTION_INDEX EQU 0xC444
semantic32_collection:
LD (CC32_COLLECTION_KIND),A
LD A,B
LD (CC32_COLLECTION_SIGIL),A
CALL semantic32_first
RET C
LD HL,(CC32_SEM)
LD DE,(CC32_SEM+2)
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
JP semantic32_leaf
semantic32_element:
LD (CC32_COLLECTION_KIND),A
LD A,B
LD (CC32_COLLECTION_SIGIL),A
LD HL,2
CALL semantic32_rhs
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
semantic32_my_collection:
LD (CC32_COLLECTION_KIND),A
LD A,B
LD (CC32_COLLECTION_SIGIL),A
LD HL,1
CALL semantic32_rhs
RET C
LD HL,(CC32_SEM)
LD DE,(CC32_SEM+2)
LD A,(CC32_COLLECTION_SIGIL)
CALL symbol32_declare
RET C
LD A,(CC32_COLLECTION_KIND)
CALL semantic32_setup
LD A,4
LD (CC32_NODE+2),A
LD HL,CC32_SYMBOL_BINDING
LD DE,CC32_NODE+16
LD BC,4
LDIR
CALL compiler32_pad_slot
RET C
CALL semantic32_leaf
RET C
LD HL,CC32_SEM
LD DE,CC32_ASSIGN_LEFT
LD BC,28
LDIR
LD HL,2
CALL semantic32_rhs
RET C
LD HL,(CC32_SEM)
LD DE,(CC32_SEM+2)
LD A,H
OR L
OR D
OR E
JR Z,semantic32_my_collection_empty
JP semantic32_list_assignment
; Uninitialized my @a / my %h remains a declaration result, so it can
; become a target inside another list. Read contexts create the collection
; then enumerate it; mode 5 converts the same node to AVREF/HVREF.
semantic32_my_collection_empty:
LD HL,CC32_ASSIGN_LEFT
LD DE,CC32_SEM
LD BC,28
LDIR
LD HL,(CC32_SEM+8)
LD DE,(CC32_SEM+10)
CALL op32_view
RET C
LD A,(HL)
CP 55
LD A,50
JR Z,semantic32_my_collection_read
LD A,69
semantic32_my_collection_read:
LD (HL),A
XOR A
RET
semantic32_parent_assign:
CALL semantic32_first
RET C
LD HL,(CC32_SEM+8)
LD DE,(CC32_SEM+10)
CALL op32_view
RET C
LD A,(HL)
CP 54
CALL NZ,semantic32_wrap_list
RET C
JR semantic32_assign_list
semantic32_assignment:
CALL compiler32_hint_block
LD HL,(CC32_SEM+8)
LD DE,(CC32_SEM+10)
CALL op32_view
RET C
LD A,(HL)
CP 107
JR Z,semantic32_assign_list
CP 108
JR Z,semantic32_assign_list
CP 50
JR Z,semantic32_assign_list
CP 54
JR Z,semantic32_assign_list
CP 55
JR Z,semantic32_assign_list
CP 69
JR Z,semantic32_assign_list
CP 71
JR Z,semantic32_assign_list
CP 77
JR Z,semantic32_assign_list
CP 78
JR Z,semantic32_assign_list
CALL semantic32_check_assignment
RET C
CALL semantic32_lvalue
RET C
LD HL,CC32_SEM
LD DE,CC32_ASSIGN_LEFT
LD BC,28
LDIR
LD HL,2
CALL semantic32_rhs
RET C
LD HL,CC32_ASSIGN_LEFT
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_SEM+4)
LD DE,(CC32_SEM+4+2)
LD A,4
CALL semantic32_edge
RET C
LD HL,CC32_ASSIGN_LEFT+8
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_SEM+8)
LD DE,(CC32_SEM+8+2)
LD A,12
CALL semantic32_edge
RET C
LD HL,CC32_ASSIGN_LEFT+4
LD DE,CC32_SEM+4
LD BC,4
LDIR
LD A,57
CALL semantic32_setup
LD HL,(CC32_ASSIGN_LEFT+8)
LD DE,(CC32_ASSIGN_LEFT+10)
CALL op32_view
RET C
LD A,(HL)
CP 96
JR Z,semantic42_store_glob
CP 70
JR Z,semantic42_store_glob
CP 84
JR NZ,semantic32_store_ready
semantic42_store_glob:
LD A,2
LD (CC32_NODE+2),A
semantic32_store_ready:
JP semantic32_append
semantic32_assign_list:
LD HL,CC32_SEM
LD DE,CC32_ASSIGN_LEFT
LD BC,28
LDIR
LD HL,2
CALL semantic32_rhs
RET C
semantic32_list_assignment:
LD A,3
CALL context32_sem
RET C
CALL semantic32_prepend_mark
RET C
LD A,59
CALL semantic32_setup
CALL semantic32_append
RET C
LD HL,CC32_SEM
LD DE,CC32_ASSIGN_RIGHT
LD BC,28
LDIR
LD HL,CC32_ASSIGN_LEFT
LD DE,CC32_SEM
LD BC,28
LDIR
LD HL,(CC32_SEM+8)
LD DE,(CC32_SEM+10)
CALL context32_list_target
RET C
; FREEZE keeps an extra original RHS range only when a placeholder may
; return a borrowed value. The value stack owns both ranges across calls.
LD HL,(CC32_ASSIGN_RIGHT+8)
LD DE,(CC32_ASSIGN_RIGHT+10)
CALL op32_view
RET C
INC HL
INC HL
LD A,(CC32_HAS_DISCARD)
OR 2
LD (HL),A
CALL semantic32_prepend_mark
RET C
LD HL,CC32_SEM
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_ASSIGN_RIGHT+4)
LD DE,(CC32_ASSIGN_RIGHT+4+2)
LD A,4
CALL semantic32_edge
RET C
LD HL,CC32_SEM+8
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_ASSIGN_RIGHT+8)
LD DE,(CC32_ASSIGN_RIGHT+8+2)
LD A,12
CALL semantic32_edge
RET C
LD HL,CC32_ASSIGN_RIGHT
LD DE,CC32_SEM
LD BC,4
LDIR
LD HL,CC32_ASSIGN_RIGHT+8
LD DE,CC32_SEM+8
LD BC,4
LDIR
LD A,58
CALL semantic32_setup
LD A,(CC32_HAS_DISCARD)
OR 2
LD (CC32_NODE+2),A
JP semantic32_append
semantic32_my_item:
CALL semantic32_first
RET C
semantic32_my_item_loaded:
XOR A
JR semantic32_my_typed_item
; A list declaration begins as an array/hash read. Assignment context
; later converts it to AVREF/HVREF, as with an individual declaration.
; B is the sigil (2 array, 4 hash), A the read OP kind.
semantic32_my_collection_item:
LD (CC32_COLLECTION_KIND),A
LD A,B
LD (CC32_COLLECTION_SIGIL),A
CALL semantic32_first
RET C
LD A,(CC32_COLLECTION_SIGIL)
JR semantic32_my_typed_item_declare
semantic32_my_typed_item:
LD (CC32_COLLECTION_SIGIL),A
LD A,5
LD (CC32_COLLECTION_KIND),A
XOR A
semantic32_my_typed_item_declare:
PUSH AF
LD HL,(CC32_SEM)
LD DE,(CC32_SEM+2)
POP AF
CALL symbol32_declare
RET C
LD A,(CC32_COLLECTION_KIND)
CALL semantic32_setup
LD A,4
LD (CC32_NODE+2),A
LD HL,CC32_SYMBOL_BINDING
LD DE,CC32_NODE+16
LD BC,4
LDIR
CALL compiler32_pad_slot
RET C
JP semantic32_leaf
semantic32_my_more:
CALL semantic32_first
RET C
LD HL,CC32_SEM
LD DE,CC32_ASSIGN_LEFT
LD BC,28
LDIR
LD HL,2
CALL semantic32_rhs
RET C
CALL semantic32_my_item_loaded
RET C
LD HL,CC32_SEM
LD DE,CC32_RIGHT
LD BC,28
LDIR
LD HL,CC32_ASSIGN_LEFT
LD DE,CC32_SEM
LD BC,28
LDIR
JP semantic32_combine_list
semantic32_my_list:
LD HL,2
CALL semantic32_rhs
RET C
LD HL,(CC32_SEM+8)
LD DE,(CC32_SEM+10)
CALL op32_view
RET C
LD A,(HL)
CP 54
RET Z
JP semantic32_wrap_list
; A=new root kind, HL=grammar RHS index.
semantic32_hash_builtin:
LD (CC32_COLLECTION_KIND),A
CALL semantic32_rhs
RET C
LD HL,(CC32_SEM+8)
LD DE,(CC32_SEM+10)
CALL op32_view
RET C
LD A,(HL)
LD B,A
LD A,(CC32_COLLECTION_KIND)
CP 74
LD A,B
JR NC,semantic32_hash_element_builtin
CP 69
JR Z,semantic32_hash_rekind
CP 78
JR Z,semantic32_deref_hash_builtin
JP lexer32_unsupported
semantic32_hash_element_builtin:
CP 108
JP Z,semantic32_delete_slice
CP 70
JR Z,semantic32_hash_rekind
CP 84
JP NZ,lexer32_unsupported
LD A,(CC32_COLLECTION_KIND)
ADD A,12
LD (HL),A
XOR A
RET
semantic32_deref_hash_builtin:
LD DE,16
ADD HL,DE
LD A,(CC32_COLLECTION_KIND)
SUB 71
LD (HL),A
XOR A
RET
semantic32_hash_rekind:
LD A,(CC32_COLLECTION_KIND)
LD (HL),A
XOR A
RET

; A=front flag, HL=target RHS index, BC=list RHS index (FFFF empty).
semantic32_push:
LD (CC32_COLLECTION_FLAGS),A
LD (CC32_COLLECTION_INDEX),BC
CALL semantic32_rhs
RET C
CALL semantic32_lvalue
RET C
LD HL,CC32_SEM
LD DE,CC32_ASSIGN_LEFT
LD BC,28
LDIR
LD HL,(CC32_COLLECTION_INDEX)
LD DE,65535
OR A
SBC HL,DE
JR Z,semantic32_push_empty
LD HL,(CC32_COLLECTION_INDEX)
CALL semantic32_rhs
RET C
JR semantic32_push_values
semantic32_push_empty:
CALL semantic32_clear
CALL semantic32_first_location
RET C
CALL semantic32_empty
RET C
semantic32_push_values:
LD A,3
CALL context32_sem
RET C
CALL semantic32_prepend_mark
RET C
LD HL,CC32_ASSIGN_LEFT
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_SEM+4)
LD DE,(CC32_SEM+4+2)
LD A,4
CALL semantic32_edge
RET C
LD HL,CC32_ASSIGN_LEFT+8
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_SEM+8)
LD DE,(CC32_SEM+8+2)
LD A,12
CALL semantic32_edge
RET C
LD HL,CC32_ASSIGN_LEFT+4
LD DE,CC32_SEM+4
LD BC,4
LDIR
LD A,60
CALL semantic32_setup
LD A,(CC32_COLLECTION_FLAGS)
LD (CC32_NODE+2),A
JP semantic32_append
semantic32_pop:
LD (CC32_COLLECTION_FLAGS),A
CALL semantic32_rhs
RET C
CALL semantic32_lvalue
RET C
semantic32_pop_loaded:
LD A,61
CALL semantic32_setup
LD A,(CC32_COLLECTION_FLAGS)
LD (CC32_NODE+2),A
JP semantic32_append
semantic32_clear:
LD HL,CC32_SEM
LD DE,CC32_SEM+1
LD BC,27
LD (HL),0
LDIR
XOR A
RET
