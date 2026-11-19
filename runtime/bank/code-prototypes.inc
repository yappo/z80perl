; First-position & prototype: accept an anonymous CV, an explicit CODE
; reference or literal undef. &name calls bypass prototype checks upstream.
P59_BADOP EQU 0xEA1C
prototype59_code_argument:
    LD A,(P51_PROTO_FLAGS)
    BIT 3,A
    JR Z,prototype59_code_ok
    LD HL,(P51_ARG_COUNT)
    DEC HL
    LD A,H
    OR L
    JR NZ,prototype59_code_ok
    LD HL,(P51_ARG_CURRENT)
    LD DE,(P51_ARG_CURRENT+2)
    CALL op32_view
    RET C
    LD A,(HL)
    CP 33
    JR Z,prototype59_code_ok
    CP 85
    JR Z,prototype59_code_ok
    CP 127
    JR Z,prototype59_code_ok
    LD (P59_BADOP),A
    CP 1
    JR NZ,prototype59_code_bad
    LD DE,16
    ADD HL,DE
    CALL named32_read_id
    CALL sv32_view
    RET C
    LD A,(HL)
    OR A
    JR Z,prototype59_code_ok
prototype59_code_bad:
    LD A,60
    JP prototype42_record_error
prototype59_code_ok:
    XOR A
    RET

; A declaration publishes a CV with no executable entry. Its unit owns the
; metadata/prototype; ordinary runtime lookup and AUTOLOAD see the same GV.
semantic32_59_declare_sub:
    LD HL,2
    CALL compile32_rhs
    RET C
    LD HL,CC32_FRAME+4
    LD DE,CC32_SUB_ID
    LD BC,4
    LDIR
    LD HL,CC32_FRAME+12
    LD DE,CC32_SUB_PARENT
    LD BC,4
    LDIR
    LD HL,CC32_FRAME+8
    LD DE,CC32_SUB_PREVIOUS
    LD BC,4
    LDIR
    LD HL,(CC32_SUB_PREVIOUS)
    LD DE,(CC32_SUB_PREVIOUS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,prototype59_publish_stub
    CALL function32_read
    RET C
    LD A,(FN32_CACHE+24)
    BIT 3,A
    JR NZ,prototype59_declaration_done
prototype59_publish_stub:
    LD HL,FN32_ENTRY
    LD B,12
    XOR A
prototype59_clear_entries:
    LD (HL),A
    INC HL
    DJNZ prototype59_clear_entries
    LD HL,(CC32_SUB_ID)
    LD DE,(CC32_SUB_ID+2)
    CALL function59_declare
    RET C
    CALL module32_publish_sub
    RET C
prototype59_declaration_done:
    LD HL,CC32_SUB_PARENT
    LD DE,CC32_FUNCTION
    LD BC,4
    LDIR
    JP semantic32_clear

prototype59_call_stub:
    LD HL,(X32_CALL_FUNCTION)
    LD DE,(X32_CALL_FUNCTION+2)
    CALL function32_read
    RET C
    LD HL,(FN32_CACHE+4)
    LD DE,(FN32_CACHE+6)
    CALL symbolref32_error_buffer
    CP MM_E_UNDEFINED_SUB
    SCF
    RET NZ
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    RET C
    JP autoload35_function
