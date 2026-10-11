; Names are immutable source-independent buffers. Calls may refer to an
; incomplete metadata record; runtime lookup uses its name and last definition.
CC32_FN_NAME EQU 0xC460
CC32_FN_LENGTH EQU 0xC464
CC32_FN_VECTOR EQU 0xC468
CC32_FN_INDEX EQU 0xC46C
CC32_FN_ID EQU 0xC470
CC32_FN_MODE EQU 0xC474
CC32_FN_PREVIOUS EQU 0xC478
CC32_CAPTURE_OWNER EQU 0xC47C
CC32_CAPTURE_FUNCTION EQU 0xC480
CC32_SUB_BODY EQU 0xC4A0
CC32_SUB_PARENT EQU 0xC4C0
CC32_SUB_ID EQU 0xC4C4
CC32_SUB_PREVIOUS EQU 0xC4C8

; DE:HL name PV, A=0 lookup/create forward reference, A=1 new definition.
compiler32_function:
    LD (CC32_FN_MODE),A
    CALL stash32_compiler_symbol
    RET C
    XOR A
    CALL namespace32_name
    RET C
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_PV
    JP NZ,av32_type_error
    LD DE,8
    ADD HL,DE
    LD DE,CC32_FN_NAME
    LD BC,4
    LDIR
    LD DE,4
    ADD HL,DE
    LD DE,CC32_FN_LENGTH
    LD BC,4
    LDIR
    LD HL,0
    LD (CC32_FN_PREVIOUS),HL
    LD (CC32_FN_PREVIOUS+2),HL
    XOR A
    LD (FN32_FLAGS),A
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_view
    RET C
    LD DE,20
    ADD HL,DE
    LD DE,CC32_FN_VECTOR
    LD BC,4
    LDIR
    LD HL,(CC32_FN_VECTOR)
    LD DE,(CC32_FN_VECTOR+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,compiler32_function_missing
    CALL vec_length
    RET C
    LD (CC32_FN_INDEX),HL
    LD (CC32_FN_INDEX+2),DE
compiler32_function_scan:
    LD HL,(CC32_FN_INDEX)
    LD DE,(CC32_FN_INDEX+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,compiler32_function_missing
    LD A,H
    OR L
    JR NZ,compiler32_function_low
    DEC DE
compiler32_function_low:
    DEC HL
    LD (CC32_FN_INDEX),HL
    LD (CC32_FN_INDEX+2),DE
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(CC32_FN_VECTOR)
    LD DE,(CC32_FN_VECTOR+2)
    CALL vec_read
    RET C
    LD HL,(VC_ITEM)
    LD DE,(VC_ITEM+2)
    LD (CC32_FN_ID),HL
    LD (CC32_FN_ID+2),DE
    CALL function32_read
    RET C
    LD HL,(FN32_CACHE+4)
    LD DE,(FN32_CACHE+6)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,compiler32_function_scan
    CALL buf_length
    RET C
    LD BC,(CC32_FN_LENGTH)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    JR NZ,compiler32_function_scan
    EX DE,HL
    LD BC,(CC32_FN_LENGTH+2)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    JR NZ,compiler32_function_scan
    LD HL,FN32_CACHE+4
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,CC32_FN_NAME
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,CC32_FN_LENGTH
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL symbol32_zero_positions
    CALL buf_compare
    RET C
    OR A
    JR NZ,compiler32_function_scan
    LD HL,CC32_FN_ID
    LD DE,CC32_FN_PREVIOUS
    LD BC,4
    LDIR
    LD A,(CC32_FN_MODE)
    OR A
    JR Z,compiler32_function_found
    LD A,(FN32_CACHE+24)
    AND 16
    LD (FN32_FLAGS),A
    JR compiler32_function_missing
compiler32_function_found:
    LD HL,(CC32_FN_ID)
    LD DE,(CC32_FN_ID+2)
    XOR A
    RET
compiler32_function_missing:
    LD HL,CC32_FN_NAME
    LD DE,FN32_NAME
    LD BC,4
    LDIR
    LD HL,0
    LD (FN32_PARENT),HL
    LD (FN32_PARENT+2),HL
    LD A,(CC32_FN_MODE)
    OR A
    JR Z,compiler32_function_forward
    LD HL,CC32_FUNCTION
    LD DE,FN32_PARENT
    LD BC,4
    LDIR
compiler32_function_forward:
compiler32_function_create:
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL function32_new
    RET C
    LD (CC32_FN_ID),HL
    LD (CC32_FN_ID+2),DE
    CALL function32_view
    RET C
    LD DE,48
    ADD HL,DE
    EX DE,HL
    LD HL,NS32_PACKAGE
    LD BC,4
    LDIR
    LD HL,(CC32_FN_ID)
    LD DE,(CC32_FN_ID+2)
    XOR A
    RET
compiler32_anonymous:
    LD HL,0
    LD (FN32_NAME),HL
    LD (FN32_NAME+2),HL
    LD (CC32_FN_PREVIOUS),HL
    LD (CC32_FN_PREVIOUS+2),HL
    LD HL,CC32_FUNCTION
    LD DE,FN32_PARENT
    LD BC,4
    LDIR
    LD A,1
    LD (FN32_FLAGS),A
    JR compiler32_function_create

; Capture the same binding in every intervening function. Only metadata is
; appended here; actual SV owners are acquired when a CV is instantiated.
compiler32_capture:
    LD HL,B32_CACHE+8
    LD DE,CC32_CAPTURE_OWNER
    LD BC,4
    LDIR
    LD HL,CC32_FUNCTION
    LD DE,CC32_CAPTURE_FUNCTION
    LD BC,4
    LDIR
compiler32_capture_next:
    LD HL,(CC32_CAPTURE_FUNCTION)
    LD DE,(CC32_CAPTURE_OWNER)
    OR A
    SBC HL,DE
    JR NZ,compiler32_capture_add
    LD HL,(CC32_CAPTURE_FUNCTION+2)
    LD DE,(CC32_CAPTURE_OWNER+2)
    OR A
    SBC HL,DE
    JR Z,compiler32_capture_done
compiler32_capture_add:
    LD HL,CC32_SYMBOL_BINDING
    LD DE,FN32_BINDING
    LD BC,4
    LDIR
    LD HL,(CC32_CAPTURE_FUNCTION)
    LD DE,(CC32_CAPTURE_FUNCTION+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,compiler32_capture_broken
    CALL function32_capture_add
    JR NC,compiler32_capture_registered
    CP MM_E_EXISTS
    JR Z,compiler32_capture_registered
    SCF
    RET
compiler32_capture_registered:
    LD HL,(CC32_CAPTURE_FUNCTION)
    LD DE,(CC32_CAPTURE_FUNCTION+2)
    CALL function32_read
    RET C
    LD HL,FN32_CACHE+8
    LD DE,CC32_CAPTURE_FUNCTION
    LD BC,4
    LDIR
    JR compiler32_capture_next
compiler32_capture_done:
    XOR A
    RET
compiler32_capture_broken:
    LD A,MM_E_CORRUPT
    SCF
    RET
