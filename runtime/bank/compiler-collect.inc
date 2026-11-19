; Compilation-only sweep. The unit owns all nodes while Bison frames borrow
; them. After acceptance, retain the program/function graphs and their scalar
; constants; discard lexer text values and disconnected folded OPs. This is
; not a cyclic runtime GC. Reachability uses a managed work vector, not SP.
CC32_GC_WORK EQU 0xCA00
CC32_GC_OPS EQU 0xC664
CC32_GC_FUNCTIONS EQU 0xC668
CC32_GC_CONSTANTS EQU 0xC66C
CC32_GC_INDEX EQU 0xC670
CC32_GC_LENGTH EQU 0xC674
CC32_GC_OP EQU 0xC678
CC32_GC_COUNT EQU 0xC67C
CC32_GC_CACHE EQU 0xC680
CC32_GC_DONE EQU 0xC6A0
CC32_GC_ERROR EQU 0xC6A1
CC32_GC_ROOTS EQU 0xC6A4

collect32_finish:
    LD A,(CC32_GC_DONE)
    OR A
    RET NZ
    CALL fold32_destroy
    RET C
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_view
    RET C
    PUSH HL
    LD DE,4
    ADD HL,DE
    LD DE,CC32_GC_OPS
    LD BC,4
    LDIR
    LD DE,4
    ADD HL,DE
    LD DE,CC32_GC_CONSTANTS
    LD BC,4
    LDIR
    LD DE,4
    ADD HL,DE
    LD DE,CC32_GC_FUNCTIONS
    LD BC,4
    LDIR
    POP HL
    LD DE,32
    ADD HL,DE
    LD DE,CC32_GC_ROOTS
    LD BC,8
    LDIR
    LD HL,(CC32_GC_ROOTS)
    LD DE,(CC32_GC_ROOTS+2)
    CALL collect32_push
    RET C
    LD HL,(CC32_GC_ROOTS+4)
    LD DE,(CC32_GC_ROOTS+6)
    CALL collect32_push
    RET C
    LD HL,(CC32_GC_FUNCTIONS)
    LD DE,(CC32_GC_FUNCTIONS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,collect32_walk
    CALL collect32_begin_vector
    RET C
collect32_function_next:
    CALL collect32_has_next
    JR Z,collect32_walk
    LD HL,(CC32_GC_FUNCTIONS)
    LD DE,(CC32_GC_FUNCTIONS+2)
    CALL collect32_read_vector
    RET C
    CALL function32_read
    RET C
    LD HL,(FN32_CACHE+12)
    LD DE,(FN32_CACHE+14)
    CALL collect32_push
    RET C
    LD HL,(FN32_CACHE+16)
    LD DE,(FN32_CACHE+18)
    CALL collect32_push
    RET C
    LD HL,(FN32_CACHE+32)
    LD DE,(FN32_CACHE+34)
    CALL collect32_constant
    RET C
    LD HL,(FN32_CACHE+48)
    LD DE,(FN32_CACHE+50)
    CALL collect32_constant
    RET C
    JR collect32_function_next
collect32_walk:
    PUSH IY
    LD IY,CC32_GC_WORK
    CALL compiler_work32_pop
    POP IY
    RET C
    OR A
    JP Z,collect32_sweep_ops
    LD HL,VC_ITEM
    LD DE,CC32_GC_OP
    LD BC,4
    LDIR
    LD HL,(CC32_GC_OP)
    LD DE,(CC32_GC_OP+2)
    CALL draft32_view
    RET C
    INC HL
    INC HL
    INC HL
    BIT 7,(HL)
    JR NZ,collect32_walk
    SET 7,(HL)
    DEC HL
    DEC HL
    DEC HL
    LD DE,CC32_GC_CACHE
    LD BC,32
    LDIR
    LD HL,(CC32_GC_CACHE+4)
    LD DE,(CC32_GC_CACHE+6)
    CALL collect32_push
    RET C
    LD HL,(CC32_GC_CACHE+8)
    LD DE,(CC32_GC_CACHE+10)
    CALL collect32_push
    RET C
    LD HL,(CC32_GC_CACHE+12)
    LD DE,(CC32_GC_CACHE+14)
    CALL collect32_push
    RET C
    LD A,(CC32_GC_CACHE)
    CP 143
    JR C,collect48_before_io
    CP 154
    JP C,collect32_package
collect48_before_io:
    CP 140
    JP Z,collect38_eval
    CP 137
    JP Z,collect37_replacement
    CP 57
    JR Z,collect32_package
    CP 127
    JR Z,collect32_package
    CP 128
    JR Z,collect32_package
    CP 129
    JR Z,collect32_package
    CP 76
    JR Z,collect32_package
    CP 77
    JR Z,collect32_package
    CP 78
    JR Z,collect32_package
    CP 113
    JR Z,collect32_package
    CP 114
    JR Z,collect32_package
    CP 30
    JR Z,collect32_walk
    CP 34
    JR Z,collect32_package
    CP 100
    JR Z,collect32_package
    CP 97
    JR Z,collect32_package
    CP 98
    JR Z,collect32_package
    CP 99
    JR Z,collect32_package
    CP 155
    JR Z,collect32_literal
    CP 156
    JR Z,collect32_literal
    CP 68
    JR Z,collect32_literal
    CP 96
    JR Z,collect32_literal
    CP 1
    JR Z,collect32_literal
    CP 23
    JR Z,collect32_alternate
    CP 48
    JR Z,collect32_alternate
    CP 35
    JR C,collect32_walk
    CP 38
    JR C,collect32_alternate
    CP 65
    JR NZ,collect32_walk
    LD HL,(CC32_GC_CACHE+24)
    LD DE,(CC32_GC_CACHE+26)
    CALL collect32_push
    RET C
    LD A,(CC32_GC_CACHE+2)
    AND 1
    JR NZ,collect32_walk
collect32_alternate:
    LD HL,(CC32_GC_CACHE+16)
    LD DE,(CC32_GC_CACHE+18)
    CALL collect32_push
    RET C
    JP collect32_walk
collect32_literal:
    LD HL,(CC32_GC_CACHE+16)
    LD DE,(CC32_GC_CACHE+18)
    CALL collect32_constant
    RET C
    JP collect32_walk
collect32_package:
    LD HL,(CC32_GC_CACHE+24)
    LD DE,(CC32_GC_CACHE+26)
    CALL collect32_constant
    RET C
    JP collect32_walk
collect32_push:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD (VC_ITEM),HL
    LD (VC_ITEM+2),DE
    PUSH IY
    LD IY,CC32_GC_WORK
    LD A,4
    CALL compiler_work32_push
    POP IY
    RET
collect32_constant:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL sv32_view
    RET C
    INC HL
    SET 5,(HL)
    XOR A
    RET
collect32_begin_vector:
    CALL vec_length
    RET C
collect32_begin:
    LD (CC32_GC_LENGTH),HL
    LD (CC32_GC_LENGTH+2),DE
    LD HL,0
    LD (CC32_GC_INDEX),HL
    LD (CC32_GC_INDEX+2),HL
    XOR A
    RET
collect32_has_next:
    LD HL,(CC32_GC_INDEX)
    LD DE,(CC32_GC_LENGTH)
    OR A
    SBC HL,DE
    RET NZ
    LD HL,(CC32_GC_INDEX+2)
    LD DE,(CC32_GC_LENGTH+2)
    OR A
    SBC HL,DE
    RET
collect32_read_vector:
    PUSH DE
    PUSH HL
    LD HL,CC32_GC_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    POP HL
    POP DE
    CALL vec_read
    RET C
    LD HL,CC32_GC_INDEX
    CALL source32_increment
    RET C
    LD HL,(VC_ITEM)
    LD DE,(VC_ITEM+2)
    XOR A
    RET
collect32_sweep_ops:
    LD HL,(CC32_GC_OPS)
    LD DE,(CC32_GC_OPS+2)
    CALL collect32_sweep_begin
    RET C
collect32_sweep_next:
    CALL collect32_has_next
    JR Z,collect32_sweep_constants
    CALL collect32_sweep_item
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,collect32_sweep_next
    LD (CC32_GC_OP),HL
    LD (CC32_GC_OP+2),DE
    CALL op32_view
    RET C
    INC HL
    INC HL
    INC HL
    BIT 7,(HL)
    RES 7,(HL)
    JR NZ,collect32_sweep_next
    ; The vector owns this ID. Check the record's recorded slot before
    ; clearing that owner; avoid looking up the same unit/vector again.
    LD DE,25
    ADD HL,DE
    LD DE,CC32_GC_SLOT
    LD B,4
collect32_check_slot:
    LD A,(DE)
    CP (HL)
    JP NZ,mm_range
    INC HL
    INC DE
    DJNZ collect32_check_slot
    CALL collect32_clear_slot
    PUSH IX
    LD IX,O32_NAMESPACE
    LD HL,(CC32_GC_OP)
    LD DE,(CC32_GC_OP+2)
    CALL record_delete
    POP IX
    RET C
    JR collect32_sweep_next
collect32_sweep_constants:
    LD HL,(CC32_GC_CONSTANTS)
    LD DE,(CC32_GC_CONSTANTS+2)
    CALL av32_load
    RET C
    LD HL,(A32_VECTOR)
    LD DE,(A32_VECTOR+2)
    CALL collect32_sweep_begin
    RET C
collect32_constant_next:
    CALL collect32_has_next
    JR Z,collect32_done
    CALL collect32_sweep_item
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,collect32_constant_next
    LD (CC32_GC_OP),HL
    LD (CC32_GC_OP+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_PAD
    CALL NZ,regex36_constant_type
    RET C
    INC HL
    BIT 5,(HL)
    RES 5,(HL)
    JR NZ,collect32_constant_next
    CALL collect32_clear_slot
    LD HL,(CC32_GC_OP)
    LD DE,(CC32_GC_OP+2)
    CALL sv32_release
    RET C
    JR collect32_constant_next

; Sweep only published slots: no resize or allocation while a chunk is held.
; Always restore its physical page before dereferencing, even if a destructor
; changed window D. The unit continues to own the vector and its buffer.
CC32_GC_SWEEP_VECTOR EQU 0xC6AC
CC32_GC_VIEW EQU 0xC6B0
CC32_GC_LEFT EQU 0xC6B2
CC32_GC_VIEW_PAGE EQU 0xC6B4
CC32_GC_SLOT_VIEW EQU 0xC6B6
CC32_GC_SLOT EQU 0xC6B8
collect32_sweep_begin:
    LD (CC32_GC_SWEEP_VECTOR),HL
    LD (CC32_GC_SWEEP_VECTOR+2),DE
    CALL collect32_begin_vector
    RET C
    LD HL,0
    LD (CC32_GC_LEFT),HL
    XOR A
    RET
collect32_sweep_item:
    LD HL,(CC32_GC_LEFT)
    LD A,H
    OR L
    JR NZ,collect32_sweep_have_chunk
    LD HL,CC32_GC_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(CC32_GC_SWEEP_VECTOR)
    LD DE,(CC32_GC_SWEEP_VECTOR+2)
    CALL vec_chunk
    RET C
    LD (CC32_GC_VIEW),HL
    LD (CC32_GC_LEFT),BC
    IN A,(0x9A)
    LD L,A
    IN A,(0x9B)
    LD H,A
    LD (CC32_GC_VIEW_PAGE),HL
collect32_sweep_have_chunk:
    CALL collect32_restore_view
    LD HL,(CC32_GC_VIEW)
    LD (CC32_GC_SLOT_VIEW),HL
    LD DE,4
    ADD HL,DE
    LD (CC32_GC_VIEW),HL
    LD HL,(CC32_GC_LEFT)
    DEC HL
    LD (CC32_GC_LEFT),HL
    LD HL,CC32_GC_INDEX
    LD DE,CC32_GC_SLOT
    LD BC,4
    LDIR
    LD HL,CC32_GC_INDEX
    CALL source32_increment
    RET C
    LD HL,(CC32_GC_SLOT_VIEW)
    CALL fold32_load_id
    XOR A
    RET
collect32_restore_view:
    LD HL,(CC32_GC_VIEW_PAGE)
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    RET
collect32_clear_slot:
    CALL collect32_restore_view
    LD HL,(CC32_GC_SLOT_VIEW)
    XOR A
    LD (HL),A
    INC HL
    LD (HL),A
    INC HL
    LD (HL),A
    INC HL
    LD (HL),A
    RET
collect32_done:
    CALL collect32_destroy
    RET C
    LD A,1
    LD (CC32_GC_DONE),A
    XOR A
    RET
collect32_destroy:
    LD HL,(CC32_GC_WORK)
    LD DE,(CC32_GC_WORK+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL vec_delete
    RET C
    LD HL,0
    LD (CC32_GC_WORK),HL
    LD (CC32_GC_WORK+2),HL
    XOR A
    RET

collect37_replacement:
    LD HL,(CC32_GC_CACHE+24)
    LD DE,(CC32_GC_CACHE+26)
    CALL collect32_push
    RET C
    JP collect32_walk

collect38_eval:
    LD HL,(CC32_GC_CACHE+16)
    LD DE,(CC32_GC_CACHE+18)
    CALL collect32_constant
    RET C
    JP collect32_package
