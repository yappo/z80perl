; Each unit root/function owns a dense vector of binding IDs used by its OPs.
; Entries are compile-time names only, not SV owners. OP+24 is slot+1; zero
; means the public prepared-OP path has no compiled position. Captured bindings
; get a position in each function that uses them, independent of global IDs.
CC32_PAD_LAYOUT EQU 0xC990
CC32_PAD_INDEX EQU 0xC994
CC32_PAD_LENGTH EQU 0xC998

compiler32_pad_field:
    LD HL,(CC32_FUNCTION)
    LD DE,(CC32_FUNCTION+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,compiler32_pad_root
    CALL function32_view
    RET C
    LD DE,44
    ADD HL,DE
    XOR A
    RET
compiler32_pad_root:
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_view
    RET C
    LD DE,48
    ADD HL,DE
    XOR A
    RET
compiler32_pad_slot:
    LD HL,(CC32_NODE+16)
    LD DE,(CC32_NODE+18)
    CALL binding32_read
    RET C
    LD A,(B32_CACHE+12)
    BIT 0,A
    JP NZ,code42_compile_binding
    AND 9
    RET NZ
    CALL compiler32_pad_field
    RET C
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
    LD (CC32_PAD_LAYOUT),HL
    LD (CC32_PAD_LAYOUT+2),DE
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,compiler32_pad_ready
    LD BC,4
    CALL vec_new
    RET C
    LD (CC32_PAD_LAYOUT),HL
    LD (CC32_PAD_LAYOUT+2),DE
    CALL compiler32_pad_field
    RET C
    EX DE,HL
    LD HL,CC32_PAD_LAYOUT
    LD BC,4
    LDIR
compiler32_pad_ready:
    LD HL,(CC32_PAD_LAYOUT)
    LD DE,(CC32_PAD_LAYOUT+2)
    CALL vec_length
    RET C
    LD (CC32_PAD_LENGTH),HL
    LD (CC32_PAD_LENGTH+2),DE
    LD HL,0
    LD (CC32_PAD_INDEX),HL
    LD (CC32_PAD_INDEX+2),HL
compiler32_pad_scan:
    LD HL,(CC32_PAD_INDEX)
    LD DE,(CC32_PAD_LENGTH)
    OR A
    SBC HL,DE
    LD HL,(CC32_PAD_INDEX+2)
    LD DE,(CC32_PAD_LENGTH+2)
    SBC HL,DE
    JR NC,compiler32_pad_append
    LD HL,CC32_PAD_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    ; Scanning compares IDs and increments an index, without other vector calls.
    CALL vec_read_loaded
    RET C
    LD HL,(VC_ITEM)
    LD DE,(CC32_NODE+16)
    OR A
    SBC HL,DE
    JR NZ,compiler32_pad_next
    LD HL,(VC_ITEM+2)
    LD DE,(CC32_NODE+18)
    OR A
    SBC HL,DE
    JR Z,compiler32_pad_result
compiler32_pad_next:
    LD HL,CC32_PAD_INDEX
    CALL call32_increment
    JR compiler32_pad_scan
compiler32_pad_append:
    LD HL,CC32_NODE+16
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,(CC32_PAD_LAYOUT)
    LD DE,(CC32_PAD_LAYOUT+2)
    CALL vec_append
    RET C
compiler32_pad_result:
    LD HL,CC32_PAD_INDEX
    LD DE,CC32_NODE+24
    LD BC,4
    LDIR
    LD HL,CC32_NODE+24
    CALL call32_increment
    XOR A
    RET
