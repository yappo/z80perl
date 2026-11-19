; Compiled-unit ownership, independent of an execution or parser context.
; A unit owns its OP/location records and a private AV of literal constants.
; OP edges and locations borrow from that unit. A runtime/closure must retain
; the unit while using its OPs. Main anonymous prototypes use conditional
; CV-to-unit owners; nested prototypes belong to their defining CV.
; Unit128: refcount0, OP-vector4, location-vector8, constants-AV12,
; binding-metadata-vector16, function-metadata-vector20, source-buffer24,
; source-name-buffer28, entry-OP32, root-OP36, flags40,
; last-completed-function44 (borrowed), pad-layout48, stash-registry SV52,
; range-state pad SV56, main anonymous-prototype pad SV60,
; non-CV owner count64, static-symbol AV68, module_true flag72:u8,
; owned prototype-text AV76; remainder reserved.
; OP32 follows the B0 layout, except +28 is the unit's owning vector slot.
; Location32: unit ID, line, byte position, byte column, hints (all u32),
; warning state20, hint hash24, version u16 at28, owned call package32,
; logical source-name BUF36 borrowed from the unit's constant pool (0=default).
; Byte40 marks a logical line directive; byte-position8 stays physical.
; Locations occupy64 bytes; OPs remain32 bytes.
; new -> owned unit ID; retain/release preserve DE:HL. new_op/new_location
; take a borrowed unit ID and return a record borrowed from that unit.
; op_delete takes OP ID plus U32_OWNER unit ID and clears its owning slot.

U32_NAMESPACE EQU 0xE3A0
O32_NAMESPACE EQU 0xE3B0
T32_NAMESPACE EQU 0xE3C0
U32_ID EQU 0xE3D0
U32_OPS EQU 0xE3D4
U32_LOCATIONS EQU 0xE3D8
U32_CONSTANTS EQU 0xE3DC
U32_ERRNO EQU 0xE3E0
U32_KIND EQU 0xE3E1
U32_VECTOR EQU 0xE3E4
U32_OBJECT EQU 0xE3E8
U32_SLOT EQU 0xE3EC
U32_OWNER EQU 0xE3F0
U32_DROP_ID EQU 0xE400
U32_DROP_VECTOR EQU 0xE404
U32_DROP_INDEX EQU 0xE408
U32_DROP_LENGTH EQU 0xE40C
U32_DROP_KIND EQU 0xE410
U32_VALUE EQU 0xE414
U32_CONST_RESULT EQU 0xE418
U32_CONST_AV EQU 0xE41C
U32_DROP_CACHE EQU 0xE420

unit32_init:
    PUSH IX
    LD IX,U32_NAMESPACE
    LD HL,128
    CALL record_init
    JR C,unit32_init_done
    LD IX,O32_NAMESPACE
    LD HL,32
    CALL record_init
    JR C,unit32_init_done
    LD IX,T32_NAMESPACE
    LD HL,64
    CALL record_init
    JR C,unit32_init_done
    CALL binding32_init
    JR C,unit32_init_done
    CALL function32_init
unit32_init_done:
    POP IX
    RET
unit32_view:
    PUSH IX
    LD IX,U32_NAMESPACE
    CALL record_view11
    POP IX
    RET
op32_view:
    PUSH IX
    LD IX,O32_NAMESPACE
    CALL record_view9
    POP IX
    RET
location32_view:
    PUSH IX
    LD IX,T32_NAMESPACE
    CALL record_view11
    POP IX
    RET
unit32_new:
    LD HL,0
    LD (U32_OPS),HL
    LD (U32_OPS+2),HL
    LD (U32_LOCATIONS),HL
    LD (U32_LOCATIONS+2),HL
    LD (U32_CONSTANTS),HL
    LD (U32_CONSTANTS+2),HL
    LD BC,4
    CALL vec_new
    RET C
    LD (U32_OPS),HL
    LD (U32_OPS+2),DE
    LD BC,4
    CALL vec_new
    JR C,unit32_new_rollback
    LD (U32_LOCATIONS),HL
    LD (U32_LOCATIONS+2),DE
    CALL av32_new
    JR C,unit32_new_rollback
    LD (U32_CONSTANTS),HL
    LD (U32_CONSTANTS+2),DE
    PUSH IX
    LD IX,U32_NAMESPACE
    CALL record_new
    POP IX
    JR C,unit32_new_rollback
    PUSH DE
    PUSH HL
    CALL unit32_view
    LD (HL),1
    PUSH HL
    LD DE,64
    ADD HL,DE
    LD (HL),1
    POP HL
    LD DE,4
    ADD HL,DE
    EX DE,HL
    LD HL,U32_OPS
    LD BC,12
    LDIR
    POP HL
    POP DE
    JP stash32_bind_unit
unit32_new_rollback:
    LD (U32_ERRNO),A
    LD HL,(U32_OPS)
    LD DE,(U32_OPS+2)
    CALL unit32_delete_vector
    LD HL,(U32_LOCATIONS)
    LD DE,(U32_LOCATIONS+2)
    CALL unit32_delete_vector
    LD HL,(U32_CONSTANTS)
    LD DE,(U32_CONSTANTS+2)
    CALL sv32_release
    LD A,(U32_ERRNO)
    SCF
    RET
unit32_delete_vector:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP vec_delete

unit32_retain:
    CALL code42_root_retain
    RET C
unit32_retain_count:
    PUSH DE
    PUSH HL
    CALL unit32_view
    JR C,unit32_count_return
    LD A,(HL)
    INC HL
    AND (HL)
    INC HL
    AND (HL)
    INC HL
    AND (HL)
    CP 255
    JR Z,unit32_count_overflow
    DEC HL
    DEC HL
    DEC HL
    INC (HL)
    JR NZ,unit32_count_ok
    INC HL
    INC (HL)
    JR NZ,unit32_count_ok
    INC HL
    INC (HL)
    JR NZ,unit32_count_ok
    INC HL
    INC (HL)
unit32_count_ok:
    XOR A
unit32_count_return:
    POP HL
    POP DE
    RET
unit32_count_overflow:
    LD A,MM_E_OVERFLOW
    SCF
    JR unit32_count_return
unit32_release:
    PUSH DE
    PUSH HL
    CALL code42_root_release
    PUSH AF
    CALL unit32_release_count
    POP BC
    JR C,unit32_release_return
    LD A,B
    OR A
    JR Z,unit32_release_return
    SCF
unit32_release_return:
    POP HL
    POP DE
    RET
unit32_release_count:
    LD (U32_DROP_ID),HL
    LD (U32_DROP_ID+2),DE
    CALL unit32_view
    RET C
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    DEC HL
    DEC HL
    DEC HL
    LD A,B
    OR C
    DEC BC
    JR NZ,unit32_count_store
    DEC DE
unit32_count_store:
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    LD (HL),E
    INC HL
    LD (HL),D
    LD A,B
    OR C
    OR D
    OR E
    RET NZ
    DEC HL
    DEC HL
    DEC HL
    LD DE,U32_DROP_CACHE
    LD BC,64
    LDIR
    JP unit32_destroy

unit32_destroy:
    CALL prototype56_drop_unit
    RET C
    LD HL,(U32_DROP_CACHE+4)
    LD DE,(U32_DROP_CACHE+6)
    XOR A
    CALL unit32_destroy_records
    RET C
    LD HL,(U32_DROP_CACHE+8)
    LD DE,(U32_DROP_CACHE+10)
    LD A,1
    CALL unit32_destroy_records
    RET C
    LD HL,(U32_DROP_CACHE+12)
    LD DE,(U32_DROP_CACHE+14)
    CALL sv32_release
    RET C
    ; Binding records own persistent names, never live lexical values.
    LD HL,(U32_DROP_CACHE+16)
    LD DE,(U32_DROP_CACHE+18)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,unit32_destroy_functions
    LD A,2
    CALL unit32_destroy_records
    RET C
unit32_destroy_functions:
    LD HL,(U32_DROP_CACHE+20)
    LD DE,(U32_DROP_CACHE+22)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,unit32_destroy_source
    LD A,3
    CALL unit32_destroy_records
    RET C
unit32_destroy_source:
    LD HL,(U32_DROP_CACHE+56)
    LD DE,(U32_DROP_CACHE+58)
    CALL sv32_release
    RET C
    LD HL,(U32_DROP_CACHE+52)
    LD DE,(U32_DROP_CACHE+54)
    CALL sv32_release
    RET C
    LD HL,(U32_DROP_CACHE+48)
    LD DE,(U32_DROP_CACHE+50)
    CALL unit32_release_vector
    RET C
    LD HL,(U32_DROP_CACHE+24)
    LD DE,(U32_DROP_CACHE+26)
    CALL unit32_release_buffer
    RET C
    LD HL,(U32_DROP_CACHE+28)
    LD DE,(U32_DROP_CACHE+30)
    CALL unit32_release_buffer
    RET C
    PUSH IX
    LD IX,U32_NAMESPACE
    LD HL,(U32_DROP_ID)
    LD DE,(U32_DROP_ID+2)
    CALL record_delete
    POP IX
    RET
unit32_release_buffer:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP buf_release
; DE:HL=owned record ID vector, A=0 OP/1 location/2 binding/3 function. Zero=tombstone.
unit32_destroy_records:
    LD (U32_DROP_KIND),A
    LD (U32_DROP_VECTOR),HL
    LD (U32_DROP_VECTOR+2),DE
    CALL vec_length
    RET C
    LD (U32_DROP_LENGTH),HL
    LD (U32_DROP_LENGTH+2),DE
    LD HL,0
    LD (U32_DROP_INDEX),HL
    LD (U32_DROP_INDEX+2),HL
unit32_destroy_record_loop:
    LD HL,(U32_DROP_INDEX)
    LD DE,(U32_DROP_LENGTH)
    OR A
    SBC HL,DE
    LD HL,(U32_DROP_INDEX+2)
    LD DE,(U32_DROP_LENGTH+2)
    SBC HL,DE
    JR NC,unit32_destroy_record_done
    LD HL,U32_DROP_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(U32_DROP_VECTOR)
    LD DE,(U32_DROP_VECTOR+2)
    CALL vec_chunk
    RET C
    PUSH HL
    LD HL,(U32_DROP_INDEX)
    ADD HL,BC
    LD (U32_DROP_INDEX),HL
    JR NC,unit32_destroy_chunk
    LD HL,(U32_DROP_INDEX+2)
    INC HL
    LD (U32_DROP_INDEX+2),HL
unit32_destroy_chunk:
    POP HL
unit32_destroy_chunk_record:
    PUSH BC
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH HL
    LD A,B
    OR C
    OR D
    OR E
    JR Z,unit32_destroy_chunk_next
    LD H,B
    LD L,C
    LD A,(U32_DROP_KIND)
    CP 3
    JR Z,unit32_destroy_function
    CP 2
    JR Z,unit32_destroy_binding
    CP 1
    JR NZ,unit40_delete_record
    CALL warning41_drop_location
    JR C,unit32_destroy_chunk_failed
unit40_delete_record:
    PUSH IX
    CALL unit32_drop_namespace
    CALL record_delete
    POP IX
    JR C,unit32_destroy_chunk_failed
    JR unit32_destroy_chunk_next
unit32_destroy_function:
    CALL function32_delete
    JR C,unit32_destroy_chunk_failed
    JR unit32_destroy_chunk_next
unit32_destroy_binding:
    CALL binding32_delete
    JR C,unit32_destroy_chunk_failed
unit32_destroy_chunk_next:
    POP HL
    POP BC
    DEC BC
    LD A,B
    OR C
    JR NZ,unit32_destroy_chunk_record
    JP unit32_destroy_record_loop
unit32_destroy_chunk_failed:
    POP HL
    POP BC
    RET
unit32_destroy_record_done:
    LD HL,(U32_DROP_VECTOR)
    LD DE,(U32_DROP_VECTOR+2)
    JP vec_delete
unit32_drop_namespace:
    LD IX,O32_NAMESPACE
    LD A,(U32_DROP_KIND)
    OR A
    RET Z
    LD IX,T32_NAMESPACE
    RET

unit32_new_op:
    XOR A
    JR unit32_new_record
unit32_new_location:
    LD A,1
unit32_new_record:
    LD (U32_KIND),A
    LD (U32_ID),HL
    LD (U32_ID+2),DE
    CALL unit32_view
    RET C
    LD DE,4
    LD A,(U32_KIND)
    OR A
    JR Z,unit32_record_vector
    LD DE,8
unit32_record_vector:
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
    LD (U32_VECTOR),HL
    LD (U32_VECTOR+2),DE
    PUSH IX
    CALL unit32_new_namespace
    CALL record_new
    POP IX
    RET C
    LD (U32_OBJECT),HL
    LD (U32_OBJECT+2),DE
    LD HL,U32_OBJECT
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,(U32_VECTOR)
    LD DE,(U32_VECTOR+2)
    CALL vec_append
    JR C,unit32_record_rollback
    LD HL,VC_INDEX
    LD DE,U32_SLOT
    LD BC,4
    LDIR
unit32_record_owner:
    LD HL,(U32_OBJECT)
    LD DE,(U32_OBJECT+2)
    LD A,(U32_KIND)
    OR A
    JR NZ,unit32_location_owner
    CALL op32_view
    LD (U32_CHECK_VIEW),HL
    LD DE,28
    ADD HL,DE
    EX DE,HL
    LD HL,U32_SLOT
    JR unit32_write_owner
unit32_location_owner:
    CALL location32_view
    LD (U32_CHECK_VIEW),HL
    EX DE,HL
    LD HL,U32_ID
unit32_write_owner:
    LD BC,4
    LDIR
    LD HL,(U32_OBJECT)
    LD DE,(U32_OBJECT+2)
    XOR A
    RET
unit32_new_namespace:
    LD IX,O32_NAMESPACE
    LD A,(U32_KIND)
    OR A
    RET Z
    LD IX,T32_NAMESPACE
    RET
unit32_record_rollback:
    LD (U32_ERRNO),A
    PUSH IX
    CALL unit32_new_namespace
    LD HL,(U32_OBJECT)
    LD DE,(U32_OBJECT+2)
    CALL record_delete
    POP IX
    LD A,(U32_ERRNO)
    SCF
    RET

; Release an individual folded OP. Validate the claimed unit's slot before
; changing either owner or identity; other OP links must already be detached.
op32_delete:
    CALL unit32_check_op
    RET C
    LD HL,0
    LD (VC_ITEM),HL
    LD (VC_ITEM+2),HL
    LD HL,(U32_VECTOR)
    LD DE,(U32_VECTOR+2)
    CALL vec_write
    RET C
    PUSH IX
    LD IX,O32_NAMESPACE
    LD HL,(U32_OBJECT)
    LD DE,(U32_OBJECT+2)
    CALL record_delete
    POP IX
    RET
; DE:HL OP and U32_OWNER unit. Validate a borrowed OP edge without retaining.
U32_CHECK_VIEW EQU 0xE4BC
unit32_check_op:
    LD (U32_OBJECT),HL
    LD (U32_OBJECT+2),DE
    CALL op32_view
    RET C
    LD (U32_CHECK_VIEW),HL
    LD DE,28
    ADD HL,DE
    LD DE,U32_SLOT
    LD BC,4
    LDIR
    LD HL,(U32_OWNER)
    LD DE,(U32_OWNER+2)
    CALL unit32_view
    RET C
    LD DE,4
    ADD HL,DE
    LD DE,U32_VECTOR
    LD BC,4
    LDIR
    LD HL,U32_SLOT
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(U32_VECTOR)
    LD DE,(U32_VECTOR+2)
    CALL vec_read
    RET C
    LD HL,(VC_ITEM)
    LD DE,(U32_OBJECT)
    OR A
    SBC HL,DE
    JP NZ,mm_range
    LD HL,(VC_ITEM+2)
    LD DE,(U32_OBJECT+2)
    OR A
    SBC HL,DE
    JP NZ,mm_range
    LD HL,(U32_CHECK_VIEW)
    XOR A
    RET

; Clone a literal scalar as readonly; the unit and the returned token each
; own it. Restrict this pool to undef/IV/PV so it cannot own a CV back through
; an RV. OP operands borrow these constants while the unit remains alive.
; DE:HL unit, U32_VALUE source -> DE:HL owned constant, U32_SLOT pool index.
unit32_constant:
    CALL unit32_view
    RET C
    LD DE,12
    ADD HL,DE
    LD DE,U32_CONST_AV
    LD BC,4
    LDIR
    LD HL,(U32_VALUE)
    LD DE,(U32_VALUE+2)
    CALL sv32_view
    RET C
    CALL regex36_constant_type
    RET C
    LD HL,(U32_VALUE)
    LD DE,(U32_VALUE+2)
    CALL sv32_clone_readonly
    RET C
    LD (U32_CONST_RESULT),HL
    LD (U32_CONST_RESULT+2),DE
    LD (ST32_VALUE),HL
    LD (ST32_VALUE+2),DE
    LD HL,(U32_CONST_AV)
    LD DE,(U32_CONST_AV+2)
    CALL stack32_push
    JR C,unit32_constant_rollback
    LD HL,A32_INDEX
    LD DE,U32_SLOT
    LD BC,4
    LDIR
    LD HL,(U32_CONST_RESULT)
    LD DE,(U32_CONST_RESULT+2)
    XOR A
    RET
unit32_constant_rollback:
    LD (U32_ERRNO),A
    LD HL,(U32_CONST_RESULT)
    LD DE,(U32_CONST_RESULT+2)
    CALL sv32_release
    LD A,(U32_ERRNO)
    SCF
    RET
; Transfer an exclusive temporary literal into the unit without cloning it.
; DE:HL unit, U32_VALUE sole owned undef/IV/PV -> borrowed constant ID.
; Success transfers the caller's owner to the pool; failure changes neither
; its flags nor its refcount. All checks precede the append. No call between
; successful append and flag publication can release or remap this SV.
unit32_adopt_constant:
    CALL unit32_view
    RET C
    LD DE,12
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
    CALL av32_mutable
    RET C
    LD HL,(U32_VALUE)
    LD DE,(U32_VALUE+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,mm_range
    CALL sv32_view
    RET C
    CALL regex36_constant_type
    RET C
    PUSH HL
    LD DE,4
    ADD HL,DE
    LD A,(HL)
    DEC A
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    POP HL
    JP NZ,mm_range
    ; vec_append maps only windows 5 and D, leaving this window-A view live.
    INC HL
    PUSH HL
    LD HL,U32_VALUE
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,(A32_VECTOR)
    LD DE,(A32_VECTOR+2)
    CALL vec_append
    POP HL
    RET C
    LD A,(HL)
    AND 63
    OR 128
    LD (HL),A
    LD HL,VC_INDEX
    LD DE,U32_SLOT
    LD BC,4
    LDIR
    LD HL,(U32_VALUE)
    LD DE,(U32_VALUE+2)
    XOR A
    RET
; Compiler calls this only after removing every borrowed OP/parser reference.
; DE:HL unit, U32_SLOT -> release that pool owner without growing the AV.
unit32_forget_constant:
    CALL unit32_view
    RET C
    LD DE,12
    ADD HL,DE
    LD DE,U32_CONST_AV
    LD BC,4
    LDIR
    LD HL,U32_SLOT
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(U32_CONST_AV)
    LD DE,(U32_CONST_AV+2)
    CALL av32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,unit32_constant_absent
    LD HL,0
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),HL
    LD HL,(U32_CONST_AV)
    LD DE,(U32_CONST_AV+2)
    JP av32_set
unit32_constant_absent:
    LD A,MM_E_ABSENT
    SCF
    RET

; DE:HL unit. Remove just the unit's source owner. Active compilers retain
; their independent source owner; names, locations and OPs remain valid.
unit32_drop_source:
    CALL unit32_view
    RET C
    LD DE,24
    ADD HL,DE
    LD C,(HL)
    LD (HL),0
    INC HL
    LD B,(HL)
    LD (HL),0
    INC HL
    LD E,(HL)
    LD (HL),0
    INC HL
    LD D,(HL)
    LD (HL),0
    LD H,B
    LD L,C
    JP unit32_release_buffer

unit32_release_vector:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP vec_delete

; Cache teardown is needed only at the final external unit release.
cv35_maybe_detach:
    PUSH DE
    PUSH HL
    CALL unit32_view
    JR C,cv35_detach_check_done
    LD A,(HL)
    DEC A
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    JR NZ,cv35_detach_check_ok
    LD DE,37
    ADD HL,DE
    BIT 7,(HL)
    JR NZ,cv35_detach_check_ok
    LD DE,20
    ADD HL,DE
    LD A,(HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    JR Z,cv35_detach_check_ok
    POP HL
    POP DE
    JP cv35_detach_unit
cv35_detach_check_ok:
    XOR A
cv35_detach_check_done:
    POP HL
    POP DE
    RET
