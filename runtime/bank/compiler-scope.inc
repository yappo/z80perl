; Compile scopes are monotonic u32 identities. Their parent stack is a
; managed vector. Closing a scope affects name lookup, not runtime SVs.
CC32_CLOSING_SCOPE EQU 0xC260
CC32_SCOPE_COUNT EQU 0xC264
CC32_HINTS EQU 0xCD70
scope32_enter:
    LD HL,(CC32_SCOPE_SERIAL)
    LD DE,(CC32_SCOPE_SERIAL+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,scope32_allocate
    LD HL,1
    LD (CC32_SCOPE_SERIAL),HL
    LD (CC32_SCOPE),HL
scope32_allocate:
    LD HL,CC32_SCOPE_SERIAL
    CALL source32_increment
    RET C
    CALL warning41_scope_enter
    RET C
    LD HL,CC32_SCOPE
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,NS32_PREFIX
    LD DE,VC_ITEM+4
    LD BC,8
    LDIR
    LD HL,CC32_HINTS
    LD DE,VC_ITEM+12
    LD BC,4
    LDIR
    LD HL,(CC40_VERSION)
    LD (VC_ITEM+24),HL
    CALL warning41_scope_row
    LD HL,(CC32_SCOPES)
    LD DE,(CC32_SCOPES+2)
    CALL vec_append
    JP C,warning41_scope_rollback
    CALL warning41_scope_published
    LD HL,CC32_HINTS+1
    RES 0,(HL)
    LD HL,CC32_SCOPE_SERIAL
    LD DE,CC32_SCOPE
    LD BC,4
    LDIR
    LD HL,(CC32_SCOPE)
    LD DE,(CC32_SCOPE+2)
    XOR A
    RET
scope32_leave:
    LD HL,CC32_SCOPE
    LD DE,CC32_CLOSING_SCOPE
    LD BC,4
    LDIR
    LD HL,(CC32_SCOPES)
    LD DE,(CC32_SCOPES+2)
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,mm_range
    LD A,H
    OR L
    JR NZ,scope32_parent_index
    DEC DE
scope32_parent_index:
    DEC HL
    LD (CC32_SCOPE_COUNT),HL
    LD (CC32_SCOPE_COUNT+2),DE
    CALL symbol32_vector
    RET C
scope32_close_binding:
    CALL symbol32_previous
    RET C
    OR A
    JR Z,scope32_restore_parent
    LD HL,(B32_CACHE+4)
    LD DE,(CC32_CLOSING_SCOPE)
    OR A
    SBC HL,DE
    JR NZ,scope32_close_binding
    LD HL,(B32_CACHE+6)
    LD DE,(CC32_CLOSING_SCOPE+2)
    OR A
    SBC HL,DE
    JR NZ,scope32_close_binding
    LD HL,(CC32_SYMBOL_BINDING)
    LD DE,(CC32_SYMBOL_BINDING+2)
    CALL binding32_view
    RET C
    LD DE,24
    ADD HL,DE
    LD (HL),3
    JR scope32_close_binding
scope32_restore_parent:
    LD HL,CC32_SCOPE_COUNT
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(CC32_SCOPES)
    LD DE,(CC32_SCOPES+2)
    CALL vec_read
    RET C
    LD A,(CC32_HINTS+2)
    LD (VC_ITEM+26),A
    LD A,(CC32_HINTS+1)
    AND 1
    LD B,A
    LD A,(VC_ITEM+13)
    OR B
    LD (VC_ITEM+13),A
    LD HL,VC_ITEM+12
    LD DE,CC32_HINTS
    LD BC,4
    LDIR
    LD HL,VC_ITEM
    LD DE,CC32_SCOPE
    LD BC,4
    LDIR
    LD HL,VC_ITEM+4
    LD DE,NS32_PREFIX
    LD BC,8
    LDIR
    LD HL,(VC_ITEM+24)
    LD (CC40_VERSION),HL
    CALL warning41_scope_leave
    RET C
    LD HL,CC32_SCOPE_COUNT
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(CC32_SCOPES)
    LD DE,(CC32_SCOPES+2)
    JP vec_resize
semantic32_scope_enter:
    CALL scope32_enter
    RET C
    LD (CC32_SEM),HL
    LD (CC32_SEM+2),DE
    XOR A
    RET

; Perl's HINT_BLOCK_SCOPE is compile-time state, saved by each lexical scope.
compiler32_hint_block:
    PUSH HL
    LD HL,CC32_HINTS+1
    SET 0,(HL)
    POP HL
    RET
compiler32_location_hints:
    LD HL,(CC32_NODE+20)
    LD DE,(CC32_NODE+22)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL location32_view
    RET C
    LD DE,16
    ADD HL,DE
    EX DE,HL
    LD HL,CC32_HINTS
    LD BC,4
    LDIR
    ; DE still points at location+20. No call has changed its mapped page.
    ; Store the version and compare the saved hash through the same view.
    EX DE,HL
    LD DE,8
    ADD HL,DE
    LD DE,(CC40_VERSION)
    LD (HL),E
    INC HL
    LD (HL),D
    LD DE,-5
    ADD HL,DE
    CALL hints40_location_owner
    RET C
    JP warning41_location
