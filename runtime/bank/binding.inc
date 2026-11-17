; Compile-time bindings are managed records owned by their unit, not live SVs.
; Binding32: name buffer:u32, scope:u32, function:u32, flags:u8+reserved3,
; borrowed unit:u32, unit owning-vector slot:u32, reserved8. Name includes sigil.
; flags bit0=global, bits1/2=array/hash, bit4=our alias. Alias+28 borrows
; a global binding in the same unit; +24 is compiler visibility. Only the
; target appears in runtime OPs. Runtime creation is separate.
; +25 marks a global created solely for strict-error recovery. It must not
; cause a later occurrence to be diagnosed as an existing unimported name.
; new(DE:HL unit; B32_NAME/SCOPE/FUNCTION/FLAGS) returns a borrowed binding ID.
B32_NAMESPACE EQU 0xE560
B32_UNIT EQU 0xE570
B32_NAME EQU 0xE574
B32_SCOPE EQU 0xE578
B32_FUNCTION EQU 0xE57C
B32_FLAGS EQU 0xE580
B32_CREATED EQU 0xE581
B32_ERRNO EQU 0xE582
B32_VECTOR EQU 0xE584
B32_OBJECT EQU 0xE588
B32_SLOT EQU 0xE58C
B32_CACHE EQU 0xE590
B32_DROP_ID EQU 0xE5B0
B32_DROP_NAME EQU 0xE5B4

binding32_init:
    PUSH IX
    LD IX,B32_NAMESPACE
    LD HL,32
    CALL record_init
    POP IX
    RET
binding32_view:
    PUSH IX
    LD IX,B32_NAMESPACE
    CALL record_view11
    POP IX
    RET
binding32_read:
    CALL binding32_view
    RET C
    LD DE,B32_CACHE
    LD BC,32
    LDIR
    XOR A
    RET
binding32_new:
    LD (B32_UNIT),HL
    LD (B32_UNIT+2),DE
    XOR A
    LD (B32_CREATED),A
    CALL unit32_view
    RET C
    LD DE,16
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
    JR NZ,binding32_vector_ready
    LD BC,4
    CALL vec_new
    RET C
    LD A,1
    LD (B32_CREATED),A
binding32_vector_ready:
    LD (B32_VECTOR),HL
    LD (B32_VECTOR+2),DE
    CALL vec_length
    JP C,binding32_failed_vector
    LD (B32_SLOT),HL
    LD (B32_SLOT+2),DE
    LD HL,(B32_NAME)
    LD DE,(B32_NAME+2)
    CALL buf_retain
    JP C,binding32_failed_vector
    PUSH IX
    LD IX,B32_NAMESPACE
    CALL record_new
    POP IX
    JP C,binding32_failed_name
    LD (B32_OBJECT),HL
    LD (B32_OBJECT+2),DE
    CALL binding32_view
    EX DE,HL
    LD HL,B32_NAME
    LD BC,12
    LDIR
    LD A,(B32_FLAGS)
    LD (DE),A
    EX DE,HL
    LD DE,4
    ADD HL,DE
    EX DE,HL
    LD HL,B32_UNIT
    LD BC,4
    LDIR
    LD HL,B32_SLOT
    LD BC,4
    LDIR
    LD HL,(B32_SLOT)
    LD DE,(B32_SLOT+2)
    INC HL
    LD A,H
    OR L
    JR NZ,binding32_count
    INC DE
    LD A,D
    OR E
    JR Z,binding32_overflow
binding32_count:
    LD (VC_COUNT),HL
    LD (VC_COUNT+2),DE
    LD HL,(B32_VECTOR)
    LD DE,(B32_VECTOR+2)
    CALL vec_resize
    JR C,binding32_failed_record
    LD HL,B32_SLOT
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,B32_OBJECT
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,(B32_VECTOR)
    LD DE,(B32_VECTOR+2)
    CALL vec_write
    JR C,binding32_failed_record
    LD A,(B32_CREATED)
    OR A
    JR Z,binding32_published
    LD HL,(B32_UNIT)
    LD DE,(B32_UNIT+2)
    CALL unit32_view
    LD DE,16
    ADD HL,DE
    EX DE,HL
    LD HL,B32_VECTOR
    LD BC,4
    LDIR
binding32_published:
    LD HL,(B32_OBJECT)
    LD DE,(B32_OBJECT+2)
    XOR A
    RET
binding32_overflow:
    LD A,MM_E_OVERFLOW
binding32_failed_record:
    LD (B32_ERRNO),A
    PUSH IX
    LD IX,B32_NAMESPACE
    LD HL,(B32_OBJECT)
    LD DE,(B32_OBJECT+2)
    CALL record_delete
    POP IX
    LD A,(B32_ERRNO)
binding32_failed_name:
    LD (B32_ERRNO),A
    LD HL,(B32_NAME)
    LD DE,(B32_NAME+2)
    CALL buf_release
    LD A,(B32_ERRNO)
binding32_failed_vector:
    LD (B32_ERRNO),A
    LD A,(B32_CREATED)
    OR A
    JR Z,binding32_failed
    LD HL,(B32_VECTOR)
    LD DE,(B32_VECTOR+2)
    CALL vec_delete
binding32_failed:
    LD A,(B32_ERRNO)
    SCF
    RET

; Private unit destructor. Caller owns the unit's binding vector and is
; removing all entries. Buffer/record helpers preserve its window D view.
binding32_delete:
    LD (B32_DROP_ID),HL
    LD (B32_DROP_ID+2),DE
    CALL binding32_view
    RET C
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD H,B
    LD L,C
    CALL buf_release
    RET C
    PUSH IX
    LD IX,B32_NAMESPACE
    LD HL,(B32_DROP_ID)
    LD DE,(B32_DROP_ID+2)
    CALL record_delete
    POP IX
    RET
