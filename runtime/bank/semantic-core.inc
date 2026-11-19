; OP construction uses borrowed u32 IDs. Draft records are copied before a
; helper can remap their view. No host semantic action is used.
CC32_NODE EQU 0xC200
CC32_NEW_OP EQU 0xC220
CC32_EDGE_VALUE EQU 0xC224
CC32_EDGE_OFFSET EQU 0xC228
CC32_ACTION EQU 0xC22A
CC32_STARTED EQU 0xC22C

semantic32_none:
    XOR A
    RET
semantic32_first:
    LD HL,0
    JR semantic32_rhs
semantic32_second:
    LD HL,1
semantic32_rhs:
    LD DE,CC32_SEM
    JR semantic32_rhs_copy
semantic32_right:
    LD DE,CC32_RIGHT
; The first sixteen frames stay in the retained compiler page. Copy their
; semantic fields straight to the action's destination, before any helper.
; The paged fallback keeps the existing checked frame API. No CPU address
; escapes this synchronous copy and no ownership changes here.
semantic32_rhs_copy:
    PUSH DE
    LD A,(PS32_SPILLED)
    OR A
    JR NZ,semantic32_rhs_paged
    LD DE,(CC32_RULE_LENGTH)
    OR A
    SBC HL,DE
    JP NC,semantic32_rhs_bad_offset
    ADD HL,DE
    LD BC,(CC32_RHS)
    ADD HL,BC
    JR C,semantic32_rhs_bad_index
    LD DE,(CC32_RHS+2)
    LD A,D
    OR E
    JR NZ,semantic32_rhs_bad_index
    LD DE,(PS32_CACHE)
    OR A
    SBC HL,DE
    JR NC,semantic32_rhs_bad_index
    ADD HL,DE
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD DE,PS32_INLINE+4
    ADD HL,DE
    JR semantic32_rhs_copy_value
semantic32_rhs_paged:
    CALL compile32_rhs
    JR C,semantic32_rhs_failed
    LD HL,CC32_FRAME+4
semantic32_rhs_copy_value:
    POP DE
    LD BC,28
    ; Fixed semantic payload, copied before any helper changes a window.
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    XOR A
    RET
semantic32_rhs_bad_offset:
    LD A,MM_E_PARSE_STACK
    SCF
    JR semantic32_rhs_failed
semantic32_rhs_bad_index:
    LD A,MM_E_RANGE
    SCF
semantic32_rhs_failed:
    POP DE
    RET
semantic32_restore_right:
    LD HL,CC32_RIGHT
    LD DE,CC32_SEM
    LD BC,28
    LDIR
    XOR A
    RET
; Copy only the location of this production's first token. Its token value
; must not become an OP edge when constructing an implicit operand.
semantic32_first_location:
    LD HL,0
    CALL compile32_rhs
    RET C
    LD HL,CC32_FRAME+20
    LD DE,CC32_SEM+16
    LD BC,4
    LDIR
    XOR A
    RET
; A=kind; clear the rest of a fresh OP draft.
semantic32_setup:
    PUSH AF
    LD HL,0
    LD (CC32_NODE+0),HL
    LD (CC32_NODE+2),HL
    LD (CC32_NODE+4),HL
    LD (CC32_NODE+6),HL
    LD (CC32_NODE+8),HL
    LD (CC32_NODE+10),HL
    LD (CC32_NODE+12),HL
    LD (CC32_NODE+14),HL
    LD (CC32_NODE+16),HL
    LD (CC32_NODE+18),HL
    LD (CC32_NODE+20),HL
    LD (CC32_NODE+22),HL
    LD (CC32_NODE+24),HL
    LD (CC32_NODE+26),HL
    LD HL,CC32_SEM+16
    LD DE,CC32_NODE+20
    LD BC,4
    LDIR
    POP AF
    LD (CC32_NODE),A
    CP 57
    JR Z,semantic40_store_package
    CP 30
    JR Z,semantic32_call_package
    CP 34
    JR Z,semantic32_call_package
    CP 97
    JR Z,semantic32_call_package
    CP 99
    JR Z,semantic32_call_package
    CP 98
    JR NZ,semantic32_setup_done
semantic32_call_package:
    LD HL,(NS32_PACKAGE)
    LD DE,(NS32_PACKAGE+2)
    LD (CC32_NODE+24),HL
    LD (CC32_NODE+26),DE
    JR semantic32_setup_done
semantic40_store_package:
    LD HL,NS32_PREFIX
    LD DE,CC32_NODE+24
    LD BC,4
    LDIR
semantic32_setup_done:
    XOR A
    RET
semantic32_make:
    CALL compiler32_location_hints
    RET C
    CALL compiler32_new_op
    RET C
    LD (CC32_NEW_OP),HL
    LD (CC32_NEW_OP+2),DE
    LD HL,(U32_CHECK_VIEW)
    EX DE,HL
    LD HL,CC32_NODE
    LD BC,28
    LDIR
    LD HL,(CC32_NEW_OP)
    LD DE,(CC32_NEW_OP+2)
    XOR A
    RET
; DE:HL source OP, edge value in CC32_EDGE_VALUE, A=4/8/12/etc.
semantic32_edge:
    LD (CC32_EDGE_OFFSET),A
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL op32_view
    RET C
    LD A,(CC32_EDGE_OFFSET)
    LD E,A
    LD D,0
    ADD HL,DE
    EX DE,HL
    LD HL,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    XOR A
    RET
semantic32_copy_new_edge:
    LD HL,CC32_NEW_OP
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    RET
semantic32_leaf:
    CALL semantic32_make
    RET C
    LD HL,CC32_NEW_OP
    LD DE,CC32_SEM
    LD BC,4
    LDIR
semantic32_result:
    LD HL,CC32_NEW_OP
    LD DE,CC32_SEM+4
    LD BC,4
    LDIR
    LD HL,CC32_NEW_OP
    LD BC,4
    LDIR
    LD HL,CC32_NEW_OP
    LD DE,CC32_SEM+24
    LD BC,4
    LDIR
    LD HL,0
    LD (CC32_SEM+14),HL
    LD (CC32_SEM+20),HL
    LD (CC32_SEM+22),HL
    INC HL
    LD (CC32_SEM+12),HL
    XOR A
    RET
semantic32_append:
    LD HL,CC32_SEM+8
    LD DE,CC32_NODE+8
    LD BC,4
    LDIR
    CALL semantic32_make
    RET C
    CALL semantic32_copy_new_edge
    LD HL,(CC32_SEM)
    LD DE,(CC32_SEM+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,semantic32_append_empty
    LD HL,(CC32_SEM+4)
    LD DE,(CC32_SEM+6)
    LD A,4
    CALL semantic32_edge
    RET C
    JR semantic32_finish
semantic32_append_empty:
    LD HL,CC32_NEW_OP
    LD DE,CC32_SEM
    LD BC,4
    LDIR
    JR semantic32_finish
semantic32_finish:
    CALL semantic32_result
    JP fold32_fragment
semantic32_const:
    CALL semantic32_first
    RET C
    LD A,(CC32_SEM+24)
    OR A
    LD A,1
    JR Z,semantic32_const_setup
    LD A,O32_DRAFT_IV
semantic32_const_setup:
    CALL semantic32_setup
    LD HL,CC32_SEM
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    JP semantic32_leaf
semantic32_undef:
    CALL semantic32_first
    RET C
    LD A,1
    CALL semantic32_setup
    JP semantic32_leaf
; An omitted defined operand reads the ordinary package-independent $_ binding.
; Build the same LOAD / DEFINED pair as an explicit scalar operand.
semantic32_59_defined_default:
    CALL semantic32_default
    RET C
    LD A,39
    CALL semantic32_setup
    JP semantic32_append
semantic32_unary:
    LD (CC32_ACTION),A
    CALL semantic32_second
    RET C
    CALL semantic32_defined_code
    RET C
    OR A
    RET NZ
    LD A,(CC32_ACTION)
    CALL semantic32_setup
    JP semantic32_append
semantic32_binary:
    LD (CC32_ACTION),A
    CALL semantic32_first
    RET C
    LD HL,2
    CALL semantic32_right
    RET C
    CALL fold32_binary_draft
    RET C
    OR A
    RET NZ
    LD A,(CC32_ACTION)
    CALL semantic32_setup
    LD A,(CC32_ACTION)
    CP 57
    JR NZ,semantic32_binary_flags
    LD A,1
    LD (CC32_NODE+2),A
semantic32_binary_flags:
    LD HL,CC32_SEM+8
    LD DE,CC32_NODE+8
    LD BC,4
    LDIR
    CALL semantic32_make
    RET C
    LD HL,CC32_RIGHT
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_SEM+4)
    LD DE,(CC32_SEM+6)
    LD A,4
    CALL semantic32_edge
    RET C
    LD HL,CC32_RIGHT+8
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    LD A,12
    CALL semantic32_edge
    RET C
    CALL semantic32_copy_new_edge
    LD HL,(CC32_RIGHT+4)
    LD DE,(CC32_RIGHT+6)
    LD A,4
    CALL semantic32_edge
    RET C
    JP semantic32_finish
semantic32_sequence:
    CALL semantic32_first
    RET C
    CALL warning56_statement
    RET C
    LD HL,1
    CALL semantic32_right
    RET C
semantic32_combine:
    LD HL,(CC32_SEM)
    LD DE,(CC32_SEM+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,semantic32_restore_right
    LD HL,(CC32_RIGHT)
    LD DE,(CC32_RIGHT+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,CC32_RIGHT
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_SEM+4)
    LD DE,(CC32_SEM+6)
    LD A,4
    CALL semantic32_edge
    RET C
    LD HL,CC32_RIGHT+8
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_SEM+24)
    LD DE,(CC32_SEM+26)
    LD A,12
    CALL semantic32_edge
    RET C
    LD HL,CC32_RIGHT+4
    LD DE,CC32_SEM+4
    LD BC,4
    LDIR
    LD HL,CC32_RIGHT+24
    LD DE,CC32_SEM+24
    LD BC,4
    LDIR
    XOR A
    RET
semantic32_program:
    CALL semantic32_first
    RET C
    LD A,(CC32_MODULE)
    OR A
    JR NZ,semantic56_module_result
    CALL warning56_statement
    RET C
    JR semantic32_program_ready
semantic56_module_result:
    LD HL,(CC32_SEM+24)
    LD DE,(CC32_SEM+26)
    LD A,8
    CALL context32_set
    RET C
semantic32_program_ready:
    CALL warning56_once_finish
    RET C
    CALL module51_compile
    RET C
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_view
    RET C
    LD DE,32
    ADD HL,DE
    EX DE,HL
    LD HL,CC32_SEM
    LD BC,4
    LDIR
    LD HL,CC32_SEM+8
    LD BC,4
    LDIR
    XOR A
    RET
semantic32_prepend_mark:
    LD A,53
    CALL semantic32_setup
    LD HL,CC32_SEM
    LD DE,CC32_NODE+4
    LD BC,4
    LDIR
    CALL semantic32_make
    RET C
    LD HL,CC32_NEW_OP
    LD DE,CC32_SEM
    LD BC,4
    LDIR
    XOR A
    RET
semantic32_print:
    CALL semantic32_second
    RET C
    JR semantic32_print_loaded
semantic32_print_call:
    LD HL,2
    CALL semantic32_rhs
    RET C
semantic32_print_loaded:
    LD HL,(CC32_SEM+12)
    LD DE,(CC32_SEM+14)
    LD A,H
    OR L
    OR D
    OR E
    CALL Z,semantic32_default
    RET C
semantic32_print_arguments:
    LD A,3
    CALL context32_sem
    RET C
    CALL semantic32_prepend_mark
    RET C
    LD A,2
    CALL semantic32_setup
    LD A,16
    LD (CC32_NODE+2),A
    JP semantic32_append
semantic32_discard:
    CALL semantic32_first
    RET C
    LD A,1
    CALL context32_sem
    RET C
    JP semantic32_discard_build
semantic32_discard_one:
    LD A,29
    CALL semantic32_setup
    JP semantic32_append
semantic32_quote_parts:
    CALL semantic32_first
    RET C
    LD HL,1
    CALL semantic32_right
    RET C
    LD HL,(CC32_SEM)
    LD DE,(CC32_SEM+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,semantic32_restore_right
    LD HL,CC32_SEM+12
    CALL source32_increment
    RET C
    JP semantic32_combine
semantic32_quoted:
    CALL quote59_build
    RET C
    LD HL,0
    CALL compile32_rhs
    RET C
    LD A,(CC32_FRAME+4)
    OR A
    RET Z
    CALL semantic32_setup
    JP semantic32_append
quote59_build:
    CALL semantic32_second
    RET C
    LD HL,(CC32_SEM+14)
    LD A,H
    OR L
    JR NZ,semantic32_interpolation
    LD HL,(CC32_SEM+12)
    DEC HL
    LD A,H
    OR L
    JR NZ,semantic32_interpolation
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    LD A,(HL)
    CP 1
    RET Z
semantic32_interpolation:
    CALL semantic32_first_location
    RET C
    LD A,28
    CALL semantic32_setup
    LD HL,CC32_SEM+12
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    JP semantic32_append
