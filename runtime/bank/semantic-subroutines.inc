; Function IDs and enclosing compile state travel in the parser's own
; semantic frames, so a nested definition cannot replace its parent's state.
CC32_CALLEE_SEM EQU 0xC4E0
semantic32_sub_begin:
LD HL,1
CALL compile32_previous
RET C
LD HL,CC32_FRAME+20
LD DE,CC32_SEM+16
LD BC,4
LDIR
LD HL,(CC32_FRAME+4)
LD DE,(CC32_FRAME+6)
LD A,1
CALL compiler32_function
RET C
JR semantic32_begin_function
semantic32_anon_begin:
CALL compiler32_anonymous
RET C
semantic32_begin_function:
LD HL,CC32_FUNCTION
LD DE,CC32_SEM+8
LD BC,4
LDIR
LD HL,CC32_FN_ID
LD DE,CC32_SEM
LD BC,4
LDIR
LD HL,CC32_FN_ID
LD DE,CC32_FUNCTION
LD BC,4
LDIR
LD HL,CC32_FN_PREVIOUS
LD DE,CC32_SEM+4
LD BC,4
LDIR
XOR A
RET
; HL=body frame, BC=begin frame.
semantic32_sub:
LD HL,3
LD BC,2
JR semantic32_sub_finish
semantic32_anon:
LD HL,2
LD BC,1
semantic32_sub_finish:
CALL compiler32_hint_block
LD (CC32_COLLECTION_INDEX),BC
CALL semantic32_rhs
RET C
LD HL,CC32_SEM
LD DE,CC32_SUB_BODY
LD BC,28
LDIR
LD HL,(CC32_COLLECTION_INDEX)
CALL compile32_rhs
RET C
LD HL,CC32_FRAME+4
LD DE,CC32_SUB_ID
LD BC,4
LDIR
LD HL,CC32_FRAME+8
LD DE,CC32_SUB_PREVIOUS
LD BC,4
LDIR
LD HL,CC32_FRAME+20
LD DE,CC32_SUB_LINE
LD BC,4
LDIR
LD HL,CC32_FRAME+12
LD DE,CC32_SUB_PARENT
LD BC,4
LDIR
CALL fold32_sub_body
RET C
CALL fold32_warn_redefinition
RET C
LD HL,(CC32_SUB_BODY+8)
LD DE,(CC32_SUB_BODY+10)
LD A,8
CALL context32_set
RET C
LD A,32
CALL semantic32_setup
LD HL,CC32_SUB_BODY+8
LD DE,CC32_NODE+8
LD BC,4
LDIR
CALL semantic32_make
RET C
LD HL,CC32_NEW_OP
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_SUB_BODY+4)
LD DE,(CC32_SUB_BODY+4+2)
LD A,4
CALL semantic32_edge
RET C
LD HL,CC32_SUB_BODY
LD DE,FN32_ENTRY
LD BC,4
LDIR
LD HL,CC32_NEW_OP
LD DE,FN32_ROOT
LD BC,4
LDIR
LD HL,CC32_SUB_BODY+16
LD DE,FN32_LOCATION
LD BC,4
LDIR
LD HL,(CC32_SUB_ID)
LD DE,(CC32_SUB_ID+2)
CALL function32_define
RET C
CALL module32_publish_sub
RET C
LD HL,CC32_SUB_PARENT
LD DE,CC32_FUNCTION
LD BC,4
LDIR
CALL semantic32_clear
LD HL,(CC32_SUB_ID)
LD DE,(CC32_SUB_ID+2)
CALL function32_read
RET C
LD A,(FN32_CACHE+24)
AND 1
RET Z
CALL semantic32_first_location
RET C
LD A,33
CALL semantic32_setup
LD HL,CC32_SUB_ID
LD DE,CC32_NODE+16
LD BC,4
LDIR
JP semantic32_leaf
semantic32_bare_arguments:
LD BC,1
JR semantic32_call_index
semantic32_call:
LD BC,2
semantic32_call_index:
PUSH BC
CALL semantic32_first
POP BC
RET C
PUSH BC
LD HL,(CC32_SEM)
LD DE,(CC32_SEM+2)
XOR A
CALL compiler32_function
POP BC
RET C
LD H,B
LD L,C
CALL semantic32_rhs
RET C
LD HL,0
CALL compile32_rhs
RET C
LD HL,CC32_FRAME+20
LD DE,CC32_SEM+16
LD BC,4
LDIR
semantic32_named_call_loaded:
CALL prototype51_native_conversion
RET C
RET NZ
CALL fold32_named_call
RET C
OR A
RET NZ
CALL fold32_materialize_name
RET C
CALL prototype42_arguments
RET C
LD A,30
CALL semantic32_setup
CALL code42_compile_call
RET C
LD HL,CC32_FN_ID
LD DE,CC32_NODE+16
LD BC,4
LDIR
JP semantic32_append
semantic32_arguments:
LD HL,(CC32_SEM+8)
LD DE,(CC32_SEM+10)
LD A,H
OR L
OR D
OR E
CALL Z,semantic32_empty
RET C
LD A,3
CALL context32_sem
RET C
LD A,6
CALL context32_sem
RET C
JP semantic32_prepend_mark
semantic32_coderef:
CALL semantic32_second
RET C
LD HL,(CC32_SEM)
LD DE,(CC32_SEM+2)
XOR A
CALL compiler32_function
RET C
CALL fold32_materialize_name
RET C
LD A,85
CALL semantic32_setup
CALL code42_compile_call
RET C
LD HL,CC32_FN_ID
LD DE,CC32_NODE+16
LD BC,4
LDIR
JP semantic32_leaf
semantic32_refcall:
CALL semantic32_first
RET C
JR semantic32_refcall_loaded
semantic32_callback:
CALL semantic32_first
RET C
LD HL,(CC32_SEM)
LD DE,(CC32_SEM+2)
XOR A
CALL compiler32_function
RET C
CALL semantic32_clear
CALL semantic32_first_location
RET C
CALL semantic32_named_call_loaded
RET C
semantic32_refcall_loaded:
LD HL,CC32_SEM
LD DE,CC32_CALLEE_SEM
LD BC,28
LDIR
LD HL,3
semantic32_refcall_rhs:
CALL semantic32_rhs
RET C
semantic32_refcall_arguments:
LD HL,CC32_CALLEE_SEM+16
LD DE,CC32_SEM+16
LD BC,4
LDIR
CALL semantic32_arguments
RET C
LD HL,CC32_SEM
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_CALLEE_SEM+4)
LD DE,(CC32_CALLEE_SEM+4+2)
LD A,4
CALL semantic32_edge
RET C
LD HL,CC32_SEM+8
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_CALLEE_SEM+8)
LD DE,(CC32_CALLEE_SEM+8+2)
LD A,12
CALL semantic32_edge
RET C
LD HL,CC32_CALLEE_SEM
LD DE,CC32_SEM
LD BC,4
LDIR
LD HL,CC32_CALLEE_SEM+8
LD DE,CC32_SEM+8
LD BC,4
LDIR
LD A,34
CALL semantic32_setup
LD HL,NS32_PREFIX
LD DE,CC32_NODE+24
LD BC,4
LDIR
JP semantic32_append
semantic32_return_empty:
CALL semantic32_clear
CALL semantic32_first_location
RET C
CALL semantic32_empty
RET C
LD A,3
CALL context32_sem
RET C
JR semantic32_return_ready
semantic32_return:
CALL semantic32_second
RET C
LD A,2
CALL context32_sem
RET C
semantic32_return_ready:
CALL semantic32_prepend_mark
RET C
LD A,31
CALL semantic32_setup
JP semantic32_append
semantic32_wantarray:
CALL semantic32_first
RET C
LD A,64
CALL semantic32_setup
JP semantic32_leaf
semantic32_default_pop:
LD (CC32_COLLECTION_FLAGS),A
CALL semantic32_first_location
RET C
LD HL,(CC32_FUNCTION)
LD DE,(CC32_FUNCTION+2)
LD A,H
OR L
OR D
OR E
JP Z,lexer32_unsupported
CALL symbol32_default_arguments
RET C
LD A,55
CALL semantic32_setup
LD HL,CC32_SYMBOL_BINDING
LD DE,CC32_NODE+16
LD BC,4
LDIR
CALL semantic32_leaf
RET C
JP semantic32_pop_loaded

semantic32_59_block_code:
LD HL,1
LD BC,0
JP semantic32_sub_finish
semantic32_59_block_args:
CALL semantic32_first
RET C
LD HL,1
CALL semantic32_right
RET C
JP semantic32_combine_list
