; Compiler state lives in its own RAM page. Parser frames are managed 32-byte
; vector entries: state:u16, reserved:u16, then seven u32 semantic fields
; (first, last, tree, count, location, binding hint, spare). IDs borrow from
; the retained unit; the parser stack does not itself own SV/OP records.
; The compiler engine runs lexer/parser steps against this retained state.
CC32_NAMESPACE EQU 0xE760
CC32_ID EQU 0xE770
CC32_UNIT EQU 0xE774
CC32_PAGE EQU 0xE778
CC32_ERROR EQU 0xE77A
CC32_STACK EQU 0xE77C
CC32_SCOPE_VECTOR EQU 0xE780
CC32_SOURCE_OWNER EQU 0xE784
CC32_SOURCE_LENGTH EQU 0xE788
CC32_UNIT_ID EQU 0xC000
CC32_PARSER EQU 0xC004
CC32_SCOPES EQU 0xC008
CC32_STATUS EQU 0xC00C
CC32_ERRNO EQU 0xC00D
CC32_BUSY EQU 0xC00E
CC32_SOURCE EQU 0xC010
CC32_POSITION EQU 0xC014
CC32_LINE EQU 0xC018
CC32_COLUMN EQU 0xC01C
CC32_LENGTH EQU 0xC020
CC32_TOKEN EQU 0xC024
CC32_TOKEN_VALUE EQU 0xC028
CC32_TOKEN_LOCATION EQU 0xC02C
CC32_HAVE_TOKEN EQU 0xC030
CC32_STATE EQU 0xC032
CC32_RULE EQU 0xC034
CC32_RULE_LENGTH EQU 0xC036
CC32_RHS EQU 0xC038
CC32_NEW_STATE EQU 0xC03C
CC32_DIAGNOSTIC_KIND EQU 0xC44C
CC32_SEM EQU 0xC040
CC32_LEFT EQU 0xC060
CC32_RIGHT EQU 0xC080
CC32_FRAME EQU 0xC0A0
MM_E_PARSE_STACK EQU 28

compile32_init:
    PUSH IX
    LD IX,CC32_NAMESPACE
    LD HL,32
    CALL record_init
    POP IX
    RET
compile32_view:
    PUSH IX
    LD IX,CC32_NAMESPACE
    LD A,11
    CALL record_view
    POP IX
    RET C
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL exec32_map
    LD HL,0xC000
    XOR A
    RET
compile32_new:
    LD (CC32_UNIT),HL
    LD (CC32_UNIT+2),DE
    CALL unit32_retain
    RET C
    CALL unit32_view
    LD DE,24
    ADD HL,DE
    LD DE,CC32_SOURCE_OWNER
    LD BC,4
    LDIR
    LD HL,0
    LD (CC32_SOURCE_LENGTH),HL
    LD (CC32_SOURCE_LENGTH+2),HL
    LD HL,(CC32_SOURCE_OWNER)
    LD DE,(CC32_SOURCE_OWNER+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,compile32_source_ready
    CALL buf_length
    JP C,compile32_unit_rollback
    LD (CC32_SOURCE_LENGTH),HL
    LD (CC32_SOURCE_LENGTH+2),DE
    LD HL,(CC32_SOURCE_OWNER)
    LD DE,(CC32_SOURCE_OWNER+2)
    CALL buf_retain
    JP C,compile32_unit_rollback
compile32_source_ready:
    LD BC,32
    CALL vec_new
    JP C,compile32_source_rollback
    LD (CC32_STACK),HL
    LD (CC32_STACK+2),DE
    ; Initial Bison state 0 is the bottom frame and cannot be reduced away.
    LD HL,VC_ITEM
    LD DE,VC_ITEM+1
    LD BC,31
    LD (HL),0
    LDIR
    LD HL,(CC32_STACK)
    LD DE,(CC32_STACK+2)
    CALL vec_append
    JP C,compile32_stack_rollback
    LD BC,4
    CALL vec_new
    JP C,compile32_stack_rollback
    LD (CC32_SCOPE_VECTOR),HL
    LD (CC32_SCOPE_VECTOR+2),DE
    CALL mm_page_alloc
    JP C,compile32_scopes_rollback
    LD (CC32_PAGE),HL
    PUSH IX
    LD IX,CC32_NAMESPACE
    CALL record_new
    POP IX
    JP C,compile32_page_rollback
    LD (CC32_ID),HL
    LD (CC32_ID+2),DE
    PUSH IX
    LD IX,CC32_NAMESPACE
    LD A,11
    CALL record_view
    POP IX
    LD DE,(CC32_PAGE)
    LD (HL),E
    INC HL
    LD (HL),D
    LD DE,3
    ADD HL,DE
    EX DE,HL
    LD HL,CC32_UNIT
    LD BC,4
    LDIR
    LD HL,CC32_STACK
    LD BC,8
    LDIR
    LD HL,CC32_SOURCE_OWNER
    LD BC,4
    LDIR
    CALL exec32_mapping
    PUSH HL
    LD HL,(CC32_PAGE)
    CALL exec32_map
    LD HL,0xC000
    LD DE,0xC001
    LD BC,4095
    LD (HL),0
    LDIR
    LD HL,CC32_UNIT
    LD DE,CC32_UNIT_ID
    LD BC,4
    LDIR
    LD HL,CC32_STACK
    LD BC,8
    LDIR
    LD HL,1
    LD (CC32_LINE),HL
    LD (CC32_COLUMN),HL
    LD HL,CC32_SOURCE_OWNER
    LD DE,CC32_SOURCE
    LD BC,4
    LDIR
    LD HL,CC32_SOURCE_LENGTH
    LD DE,CC32_LENGTH
    LD BC,4
    LDIR
    POP HL
    CALL exec32_map
    LD HL,(CC32_ID)
    LD DE,(CC32_ID+2)
    XOR A
    RET
compile32_page_rollback:
    LD (CC32_ERROR),A
    LD HL,(CC32_PAGE)
    CALL mm_page_free
    LD A,(CC32_ERROR)
compile32_scopes_rollback:
    LD (CC32_ERROR),A
    LD HL,(CC32_SCOPE_VECTOR)
    LD DE,(CC32_SCOPE_VECTOR+2)
    CALL vec_delete
    LD A,(CC32_ERROR)
compile32_stack_rollback:
    LD (CC32_ERROR),A
    LD HL,(CC32_STACK)
    LD DE,(CC32_STACK+2)
    CALL vec_delete
    LD A,(CC32_ERROR)
compile32_source_rollback:
    LD (CC32_ERROR),A
    CALL compile32_release_source
    LD A,(CC32_ERROR)
compile32_unit_rollback:
    LD (CC32_ERROR),A
    LD HL,(CC32_UNIT)
    LD DE,(CC32_UNIT+2)
    CALL unit32_release
    LD A,(CC32_ERROR)
    SCF
    RET

compile32_delete:
    LD (CC32_ID),HL
    LD (CC32_ID+2),DE
    CALL exec32_mapping
    PUSH HL
    LD HL,(CC32_ID)
    LD DE,(CC32_ID+2)
    CALL compile32_view
    JP C,compile32_delete_return
    LD A,(CC32_BUSY)
    OR A
    JR Z,compile32_delete_ready
    LD A,MM_E_BUSY
    SCF
    JP compile32_delete_return
compile32_delete_ready:
    CALL collect32_destroy
    JP C,compile32_delete_return
    CALL fold32_destroy
    JP C,compile32_delete_return
    CALL context32_destroy
    JP C,compile32_delete_return
    CALL tree32_destroy
    JP C,compile32_delete_return
    CALL lexer32_destroy
    JP C,compile32_delete_return
    CALL exec32_mapping
    LD (CC32_PAGE),HL
    LD HL,CC32_UNIT_ID
    LD DE,CC32_UNIT
    LD BC,4
    LDIR
    LD DE,CC32_STACK
    LD BC,8
    LDIR
    LD HL,CC32_SOURCE
    LD DE,CC32_SOURCE_OWNER
    LD BC,4
    LDIR
    LD HL,(CC32_STACK)
    LD DE,(CC32_STACK+2)
    CALL vec_delete
    JP C,compile32_delete_return
    LD HL,(CC32_SCOPE_VECTOR)
    LD DE,(CC32_SCOPE_VECTOR+2)
    CALL vec_delete
    JP C,compile32_delete_return
    CALL compile32_release_source
    JP C,compile32_delete_return
    LD HL,(CC32_UNIT)
    LD DE,(CC32_UNIT+2)
    CALL unit32_release
    JP C,compile32_delete_return
    LD HL,(CC32_PAGE)
    CALL mm_page_free
    JP C,compile32_delete_return
    LD HL,(CC32_ID)
    LD DE,(CC32_ID+2)
    PUSH IX
    LD IX,CC32_NAMESPACE
    CALL record_delete
    POP IX
compile32_delete_return:
    PUSH AF
    POP BC
    POP HL
    CALL exec32_map
    PUSH BC
    POP AF
    RET

compile32_release_source:
    LD HL,(CC32_SOURCE_OWNER)
    LD DE,(CC32_SOURCE_OWNER+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP buf_release

compile32_clear_sem:
    LD HL,CC32_SEM
    LD DE,CC32_SEM+1
    LD BC,27
    LD (HL),0
    LDIR
    XOR A
    RET
; HL=new Bison state. State changes only after successful frame publication.
compile32_push:
    LD (CC32_NEW_STATE),HL
    LD (VC_ITEM),HL
    LD HL,0
    LD (VC_ITEM+2),HL
    LD HL,CC32_SEM
    LD DE,VC_ITEM+4
    LD BC,28
    LDIR
    LD HL,(CC32_PARSER)
    LD DE,(CC32_PARSER+2)
    CALL vec_append
    RET C
    LD HL,(CC32_NEW_STATE)
    LD (CC32_STATE),HL
    XOR A
    RET
; HL=number of RHS frames. A reduction may be empty, but not remove state0.
compile32_reduce_begin:
    LD (CC32_RULE_LENGTH),HL
    LD HL,(CC32_PARSER)
    LD DE,(CC32_PARSER+2)
    CALL vec_length
    RET C
    LD BC,(CC32_RULE_LENGTH)
    OR A
    SBC HL,BC
    JR NC,compile32_reduce_difference
    DEC DE
    LD A,D
    AND E
    CP 255
    JR Z,compile32_stack_error
compile32_reduce_difference:
    LD A,H
    OR L
    OR D
    OR E
    JR Z,compile32_stack_error
    LD (CC32_RHS),HL
    LD (CC32_RHS+2),DE
    XOR A
    RET
; HL=zero-based RHS offset -> copied frame at CC32_FRAME. Never expose a
; pointer into a vector page to a semantic action which calls other helpers.
compile32_rhs:
    LD DE,(CC32_RULE_LENGTH)
    OR A
    SBC HL,DE
    JR NC,compile32_stack_error
    ADD HL,DE
    LD BC,(CC32_RHS)
    ADD HL,BC
    LD DE,(CC32_RHS+2)
    JR NC,compile32_rhs_index
    INC DE
compile32_rhs_index:
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(CC32_PARSER)
    LD DE,(CC32_PARSER+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,CC32_FRAME
    LD BC,32
    LDIR
    LD HL,CC32_FRAME
    XOR A
    RET
; Empty mid-rule actions inspect an already shifted predecessor. Distance
; must be positive and cannot address the initial parser state frame.
compile32_previous:
    LD A,H
    OR L
    JR Z,compile32_stack_error
    LD B,H
    LD C,L
    LD HL,(CC32_RHS)
    LD DE,(CC32_RHS+2)
    OR A
    SBC HL,BC
    JR NC,compile32_previous_ready
    LD A,D
    OR E
    JR Z,compile32_stack_error
    DEC DE
compile32_previous_ready:
    LD A,H
    OR L
    OR D
    OR E
    JR Z,compile32_stack_error
    JP compile32_rhs_index
; Semantic action has succeeded. Remove its RHS and recover the state for
; Bison's goto lookup; CC32_SEM remains the result to push after that lookup.
compile32_reduce_end:
    LD HL,(CC32_RHS)
    LD DE,(CC32_RHS+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,compile32_stack_error
    LD HL,(CC32_PARSER)
    LD DE,(CC32_PARSER+2)
    CALL vec_length
    RET C
    LD BC,(CC32_RHS)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(CC32_RHS+2)
    SBC HL,BC
    JP C,compile32_stack_error
    LD HL,CC32_RHS
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(CC32_PARSER)
    LD DE,(CC32_PARSER+2)
    CALL vec_resize
    RET C
    LD HL,(CC32_RHS)
    LD DE,(CC32_RHS+2)
    LD A,H
    OR L
    DEC HL
    JR NZ,compile32_predecessor
    DEC DE
compile32_predecessor:
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(CC32_PARSER)
    LD DE,(CC32_PARSER+2)
    CALL vec_read
    RET C
    LD HL,(VC_ITEM)
    LD (CC32_STATE),HL
    XOR A
    RET
compile32_stack_error:
    LD A,MM_E_PARSE_STACK
    SCF
    RET
