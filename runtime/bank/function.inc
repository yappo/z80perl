; Compile-time function definitions. The unit owns these records and their
; capture-binding vectors. CV prototypes are owned by runtime tables, not
; by these metadata records; their conditional unit ownership is in code.inc.
; Function64: unit0 (borrowed), name-buffer4 (owned, zero for anonymous),
; parent-function8 (borrowed), entry OP12, root OP16, captures-vector20,
; flags24 (anonymous1, empty prototype2, constant4, body complete8,
; full named CV required16, scalar prototype32),
; unit-vector slot28, folded literal ID32, definition location36,
; previous completed function40 (borrowed), pad-layout vector44 (owned),
; definition-package PV48 (borrowed unit constant), phase kind52:u8, reserved53,
; prototype min54:u16, code-roots AV56 (conditional owner; code-roots.inc),
; prototype max60:u16, prototype flags62:u8, reserved63.
; OP/location/literal/binding IDs borrow from the same unit. A record remains
; distinct from its runtime CV and from the named-sub lookup environment.
; new(DE:HL unit, FN32_NAME/PARENT/FLAGS) -> unit-borrowed function ID.
; define(DE:HL function, FN32_ENTRY/ROOT/LOCATION) checks all OP ownership.
; capture_add(DE:HL function, FN32_BINDING) appends a unique lexical binding.
FN32_NAMESPACE EQU 0xE6B0
FN32_UNIT EQU 0xE6C0
FN32_NAME EQU 0xE6C4
FN32_PARENT EQU 0xE6C8
FN32_FLAGS EQU 0xE6CC
FN32_ENTRY EQU 0xE6D0
FN32_ROOT EQU 0xE6D4
FN32_LOCATION EQU 0xE6D8
FN32_CONSTANT EQU 0xE6DC
FN32_ID EQU 0xE6E0
FN32_VECTOR EQU 0xE6E4
FN32_CAPTURES EQU 0xE6E8
FN32_SLOT EQU 0xE6EC
FN32_ERRNO EQU 0xE6F0
FN32_CREATED EQU 0xE6F1
FN32_BINDING EQU 0xE6F4
FN32_INDEX EQU 0xE6F8
FN32_LENGTH EQU 0xE6FC
FN32_CACHE EQU 0xE700
FN32_DROP_ID EQU 0xE740
FN32_DROP_NAME EQU 0xE744
FN32_DROP_CAPTURES EQU 0xE748

function32_init:
    PUSH IX
    LD IX,FN32_NAMESPACE
    LD HL,64
    CALL record_init
    POP IX
    RET
function32_view:
    PUSH IX
    LD IX,FN32_NAMESPACE
    CALL record_view11
    POP IX
    RET
function32_read:
    CALL function32_view
    RET C
    LD DE,FN32_CACHE
    LD BC,64
    LDIR
    XOR A
    RET
; Compare the record owner in FN32_CACHE with FN32_UNIT.
function32_check_owner:
    LD HL,(FN32_CACHE)
    LD DE,(FN32_UNIT)
    OR A
    SBC HL,DE
    JP NZ,mm_range
    LD HL,(FN32_CACHE+2)
    LD DE,(FN32_UNIT+2)
    OR A
    SBC HL,DE
    JP NZ,mm_range
    XOR A
    RET
function32_new:
    LD (FN32_UNIT),HL
    LD (FN32_UNIT+2),DE
    XOR A
    LD (FN32_CREATED),A
    LD HL,(FN32_PARENT)
    LD DE,(FN32_PARENT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,function32_new_parent_ready
    CALL function32_read
    RET C
    CALL function32_check_owner
    RET C
function32_new_parent_ready:
    LD HL,(FN32_NAME)
    LD DE,(FN32_NAME+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,function32_new_named
    LD A,(FN32_FLAGS)
    AND 1
    JP Z,mm_range
    JR function32_new_name_ready
function32_new_named:
    LD A,(FN32_FLAGS)
    AND 1
    JP NZ,mm_range
function32_new_name_ready:
    LD HL,(FN32_UNIT)
    LD DE,(FN32_UNIT+2)
    CALL unit32_view
    RET C
    LD DE,20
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
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,function32_new_vector_ready
    LD BC,4
    CALL vec_new
    RET C
    LD A,1
    LD (FN32_CREATED),A
function32_new_vector_ready:
    LD (FN32_VECTOR),HL
    LD (FN32_VECTOR+2),DE
    CALL vec_length
    JP C,function32_failed_vector
    LD (FN32_SLOT),HL
    LD (FN32_SLOT+2),DE
    LD HL,(FN32_NAME)
    LD DE,(FN32_NAME+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,function32_new_retained
    CALL buf_retain
    JP C,function32_failed_vector
function32_new_retained:
    LD BC,4
    CALL vec_new
    JP C,function32_failed_name
    LD (FN32_CAPTURES),HL
    LD (FN32_CAPTURES+2),DE
    PUSH IX
    LD IX,FN32_NAMESPACE
    CALL record_new
    POP IX
    JP C,function32_failed_captures
    LD (FN32_ID),HL
    LD (FN32_ID+2),DE
    CALL function32_view
    EX DE,HL
    LD HL,FN32_UNIT
    LD BC,12
    LDIR
    EX DE,HL
    LD DE,8
    ADD HL,DE
    EX DE,HL
    LD HL,FN32_CAPTURES
    LD BC,4
    LDIR
    LD A,(FN32_FLAGS)
    AND 19
    LD (DE),A
    EX DE,HL
    LD DE,4
    ADD HL,DE
    EX DE,HL
    LD HL,FN32_SLOT
    LD BC,4
    LDIR
    LD HL,(FN32_SLOT)
    LD DE,(FN32_SLOT+2)
    INC HL
    LD A,H
    OR L
    JR NZ,function32_new_count
    INC DE
    LD A,D
    OR E
    JR Z,function32_new_overflow
function32_new_count:
    LD (VC_COUNT),HL
    LD (VC_COUNT+2),DE
    LD HL,(FN32_VECTOR)
    LD DE,(FN32_VECTOR+2)
    CALL vec_resize
    JP C,function32_failed_record
    LD HL,FN32_SLOT
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,FN32_ID
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,(FN32_VECTOR)
    LD DE,(FN32_VECTOR+2)
    CALL vec_write
    JP C,function32_failed_record
    LD A,(FN32_CREATED)
    OR A
    JR Z,function32_result
    LD HL,(FN32_UNIT)
    LD DE,(FN32_UNIT+2)
    CALL unit32_view
    LD DE,20
    ADD HL,DE
    EX DE,HL
    LD HL,FN32_VECTOR
    LD BC,4
    LDIR
function32_result:
    LD HL,(FN32_ID)
    LD DE,(FN32_ID+2)
    XOR A
    RET
function32_new_overflow:
    LD A,MM_E_OVERFLOW
function32_failed_record:
    LD (FN32_ERRNO),A
    PUSH IX
    LD IX,FN32_NAMESPACE
    LD HL,(FN32_ID)
    LD DE,(FN32_ID+2)
    CALL record_delete
    POP IX
    LD A,(FN32_ERRNO)
function32_failed_captures:
    LD (FN32_ERRNO),A
    LD HL,(FN32_CAPTURES)
    LD DE,(FN32_CAPTURES+2)
    CALL vec_delete
    LD A,(FN32_ERRNO)
function32_failed_name:
    LD (FN32_ERRNO),A
    LD HL,(FN32_NAME)
    LD DE,(FN32_NAME+2)
    CALL unit32_release_buffer
    LD A,(FN32_ERRNO)
function32_failed_vector:
    LD (FN32_ERRNO),A
    LD A,(FN32_CREATED)
    OR A
    JR Z,function32_failed
    LD HL,(FN32_VECTOR)
    LD DE,(FN32_VECTOR+2)
    CALL vec_delete
function32_failed:
    LD A,(FN32_ERRNO)
    SCF
    RET

function32_define:
    LD (FN32_ID),HL
    LD (FN32_ID+2),DE
    CALL function32_read
    RET C
    LD HL,FN32_CACHE
    LD DE,U32_OWNER
    LD BC,4
    LDIR
    LD HL,(FN32_ENTRY)
    LD DE,(FN32_ENTRY+2)
    CALL unit32_check_op
    RET C
    LD HL,(FN32_ROOT)
    LD DE,(FN32_ROOT+2)
    CALL unit32_check_op
    RET C
    LD HL,(FN32_LOCATION)
    LD DE,(FN32_LOCATION+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,function32_define_publish
    CALL location32_view
    RET C
    LD B,4
    LD DE,FN32_CACHE
function32_location_owner:
    LD A,(DE)
    CP (HL)
    JP NZ,mm_range
    INC DE
    INC HL
    DJNZ function32_location_owner
    JR function32_define_publish
function59_declare:
    LD (FN32_ID),HL
    LD (FN32_ID+2),DE
    CALL function32_read
    RET C
function32_define_publish:
    ; Keep publication order distinct from allocation order: an enclosing
    ; definition finishes after its nested definitions. The unit owns every
    ; record through its vector; this newest-first chain only borrows IDs.
    LD HL,(FN32_CACHE)
    LD DE,(FN32_CACHE+2)
    CALL unit32_view
    RET C
    LD DE,44
    ADD HL,DE
    LD DE,FN32_CACHE+44
    LD BC,4
    LDIR
    LD HL,(FN32_ID)
    LD DE,(FN32_ID+2)
    CALL function32_view
    LD DE,12
    ADD HL,DE
    EX DE,HL
    LD HL,FN32_ENTRY
    LD BC,8
    LDIR
    EX DE,HL
    LD DE,4
    ADD HL,DE
    SET 3,(HL)
    LD DE,12
    ADD HL,DE
    EX DE,HL
    LD HL,FN32_LOCATION
    LD BC,4
    LDIR
    LD A,(FN32_CACHE+24)
    BIT 3,A
    JP NZ,function32_result
    LD HL,FN32_CACHE+44
    LD BC,4
    LDIR
    LD HL,(FN32_CACHE)
    LD DE,(FN32_CACHE+2)
    CALL unit32_view
    RET C
    LD DE,44
    ADD HL,DE
    EX DE,HL
    LD HL,FN32_ID
    LD BC,4
    LDIR
    LD HL,(FN32_ID)
    LD DE,(FN32_ID+2)
    JP code42_function_roots

; FN32_UNIT / FN32_NAME -> last completed definition with this name, or 0.
; Incomplete declarations are not visible prototypes. FN32_CACHE is the
; selected record on a hit. This does not create a forward declaration.
function32_visible:
    LD HL,(FN32_NAME)
    LD DE,(FN32_NAME+2)
    CALL buf_length
    RET C
    LD (FN32_LENGTH),HL
    LD (FN32_LENGTH+2),DE
    LD HL,(FN32_UNIT)
    LD DE,(FN32_UNIT+2)
    CALL unit32_view
    RET C
    LD DE,44
    ADD HL,DE
    LD DE,FN32_INDEX
    LD BC,4
    LDIR
function32_visible_next:
    LD HL,(FN32_INDEX)
    LD DE,(FN32_INDEX+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    PUSH DE
    PUSH HL
    CALL function32_read
    JR C,function32_visible_return
    LD HL,FN32_CACHE+40
    LD DE,FN32_INDEX
    LD BC,4
    LDIR
    LD HL,(FN32_CACHE+4)
    LD DE,(FN32_CACHE+6)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,function32_visible_skip
    CALL buf_length
    JR C,function32_visible_return
    LD BC,(FN32_LENGTH)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    JR NZ,function32_visible_skip
    EX DE,HL
    LD BC,(FN32_LENGTH+2)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    JR NZ,function32_visible_skip
    LD HL,FN32_CACHE+4
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,FN32_NAME
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,FN32_LENGTH
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_SRC_POS),HL
    LD (BF_SRC_POS+2),HL
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    CALL buf_compare
    JR C,function32_visible_return
    OR A
    JR Z,function32_visible_return
function32_visible_skip:
    POP HL
    POP DE
    JP function32_visible_next
function32_visible_return:
    POP HL
    POP DE
    RET

function32_capture_add:
    LD (FN32_ID),HL
    LD (FN32_ID+2),DE
    CALL function32_read
    RET C
    LD HL,(FN32_BINDING)
    LD DE,(FN32_BINDING+2)
    CALL binding32_read
    RET C
    LD A,(B32_CACHE+12)
    AND 9
    JP NZ,mm_range
    LD HL,FN32_CACHE
    LD DE,FN32_UNIT
    LD BC,4
    LDIR
    LD HL,B32_CACHE+16
    LD DE,FN32_CACHE
    LD BC,4
    LDIR
    CALL function32_check_owner
    RET C
    LD HL,(FN32_CACHE+20)
    LD DE,(FN32_CACHE+22)
    LD (FN32_CAPTURES),HL
    LD (FN32_CAPTURES+2),DE
    CALL vec_length
    RET C
    LD (FN32_LENGTH),HL
    LD (FN32_LENGTH+2),DE
    LD HL,0
    LD (FN32_INDEX),HL
    LD (FN32_INDEX+2),HL
function32_capture_scan:
    LD HL,(FN32_INDEX)
    LD BC,(FN32_LENGTH)
    OR A
    SBC HL,BC
    LD HL,(FN32_INDEX+2)
    LD BC,(FN32_LENGTH+2)
    SBC HL,BC
    JR NC,function32_capture_append
    LD HL,FN32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(FN32_CAPTURES)
    LD DE,(FN32_CAPTURES+2)
    CALL vec_read
    RET C
    LD HL,(VC_ITEM)
    LD BC,(FN32_BINDING)
    OR A
    SBC HL,BC
    JR NZ,function32_capture_next
    LD HL,(VC_ITEM+2)
    LD BC,(FN32_BINDING+2)
    OR A
    SBC HL,BC
    JR Z,function32_capture_exists
function32_capture_next:
    LD HL,FN32_INDEX
    INC (HL)
    JR NZ,function32_capture_scan
    INC HL
    INC (HL)
    JR NZ,function32_capture_scan
    INC HL
    INC (HL)
    JR NZ,function32_capture_scan
    INC HL
    INC (HL)
    JR function32_capture_scan
function32_capture_exists:
    LD A,MM_E_EXISTS
    SCF
    RET
function32_capture_append:
    LD HL,FN32_BINDING
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,(FN32_CAPTURES)
    LD DE,(FN32_CAPTURES+2)
    CALL vec_append
    RET C
    JP function32_result

; Unit-only destructor. It never releases a live CV or the unit itself.
; The unit traversal has a borrowed D-window cursor. Delete uses only the
; record/name/vector descriptors (windows 5 and B), not vec_get on window D.
function32_delete:
    LD (FN32_DROP_ID),HL
    LD (FN32_DROP_ID+2),DE
    CALL function32_view
    RET C
    LD DE,4
    ADD HL,DE
    LD DE,FN32_DROP_NAME
    LD BC,4
    LDIR
    LD DE,12
    ADD HL,DE
    LD DE,FN32_DROP_CAPTURES
    LD BC,4
    LDIR
    LD HL,(FN32_DROP_NAME)
    LD DE,(FN32_DROP_NAME+2)
    CALL unit32_release_buffer
    RET C
    LD HL,(FN32_DROP_CAPTURES)
    LD DE,(FN32_DROP_CAPTURES+2)
    CALL vec_delete
    RET C
    LD HL,(FN32_DROP_ID)
    LD DE,(FN32_DROP_ID+2)
    CALL function32_view
    RET C
    LD DE,44
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    EX DE,HL
    LD D,B
    LD E,C
    CALL unit32_release_vector
    RET C
    PUSH IX
    LD IX,FN32_NAMESPACE
    LD HL,(FN32_DROP_ID)
    LD DE,(FN32_DROP_ID+2)
    CALL record_delete
    POP IX
    RET

; Build the runtime CV from a completed definition. Captures are installed
; separately from the current pad or first-activation seed by the caller.
cv32_from_function:
    LD (C32_FUNCTION),HL
    LD (C32_FUNCTION+2),DE
    CALL function32_read
    RET C
    LD A,(FN32_CACHE+24)
    AND 8
    JR Z,function32_incomplete
    LD HL,FN32_CACHE+12
    LD DE,C32_ENTRY
    LD BC,4
    LDIR
    LD HL,(FN32_CACHE)
    LD DE,(FN32_CACHE+2)
    JP cv32_new
function32_incomplete:
    LD A,MM_E_ABSENT
    SCF
    RET
