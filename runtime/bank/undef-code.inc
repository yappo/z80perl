; pp_undef/cv_undef: remove a named Perl CV body without calling it.
; The resulting CV uses the existing undefined-CV representation: an empty
; capture vector and a GV association, retained while external CV owners exist.
U59_ID EQU 0xC100
U59_CTX EQU 0xC104
U59_CALLS EQU 0xC108
U59_INDEX EQU 0xC10C
U59_COUNT EQU 0xC110
U59_VECTOR EQU 0xC114
U59_GV EQU 0xC118
U59_FLAGS EQU 0xC11C
U59_CACHE EQU 0xC120
MM_E_UNDEF_ACTIVE EQU 61

semantic32_59_undef_value:
    CALL semantic32_second
    RET C
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    LD A,(HL)
    CP 128
    JP NZ,lexer32_unsupported
    PUSH HL
    LD DE,16
    ADD HL,DE
    LD A,(HL)
    POP HL
    OR A
    JP NZ,lexer32_unsupported
    LD (HL),161
    JP hints59_uncalled_coderef

undef59_run:
    CALL run32_mark_pop
    RET C
    CALL run32_pop_left
    RET C
    XOR A
    CALL alias32_resolve
    RET C
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    CALL cv32_follow
    RET C
    LD (U59_ID),HL
    LD (U59_ID+2),DE
    CALL sv32_view
    RET C
    INC HL
    LD A,(HL)
    LD (U59_FLAGS),A
    BIT 5,A
    JP NZ,undef59_done
    AND 68
    JP NZ,module32_unsupported
    DEC HL
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JP Z,module32_unsupported
    CALL function32_read
    RET C
    LD HL,FN32_CACHE+4
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    CALL hv32_get
    RET C
    LD HL,GS32_BORROWED_GV
    LD DE,U59_GV
    LD BC,4
    LDIR
    CALL undef59_check_active
    RET C
    ; The expression's RV already adds an external CV owner. Pin its GV
    ; before publishing the stub, matching code42_stub_retain/unpin.
    LD HL,(U59_GV)
    LD DE,(U59_GV+2)
    CALL sv32_retain
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    CALL sv32_new
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD BC,8
    CALL vec_new
    RET C
    LD (U59_VECTOR),HL
    LD (U59_VECTOR+2),DE
    ; Transfer the old CV's body to an ordinary temporary CV. It owns the
    ; unit once, even when the original was internally cached as a prototype.
    LD HL,(U59_ID)
    LD DE,(U59_ID+2)
    CALL sv32_view
    RET C
    PUSH HL
    LD DE,8
    ADD HL,DE
    LD DE,U59_CACHE+8
    LD BC,16
    LDIR
    LD DE,4
    ADD HL,DE
    LD DE,U59_CACHE+28
    LD BC,4
    LDIR
    POP HL
    INC HL
    LD (HL),32
    INC HL
    LD (HL),0
    INC HL
    LD (HL),0
    LD DE,5
    ADD HL,DE
    EX DE,HL
    LD HL,U59_VECTOR
    LD BC,4
    LDIR
    XOR A
    LD B,8
undef59_zero_entry:
    LD (DE),A
    INC DE
    DJNZ undef59_zero_entry
    LD HL,U59_GV
    LD BC,4
    LDIR
    INC DE
    INC DE
    INC DE
    INC DE
    LD B,4
undef59_zero_seeds:
    LD (DE),A
    INC DE
    DJNZ undef59_zero_seeds
    LD HL,0
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),HL
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    CALL sv32_view
    RET C
    LD (HL),V32_CV
    INC HL
    LD A,(U59_FLAGS)
    AND 239
    LD (HL),A
    LD DE,7
    ADD HL,DE
    EX DE,HL
    LD HL,U59_CACHE+8
    LD BC,16
    LDIR
    INC DE
    INC DE
    INC DE
    INC DE
    LD HL,U59_CACHE+28
    LD BC,4
    LDIR
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
undef59_done:
    LD HL,0
    LD DE,0
    JP run32_push_borrowed

; Scan every managed execution, including suspended require/BEGIN and
; synchronous callbacks. Window D is temporary; the caller's C page stays.
undef59_check_active:
    LD HL,1
    LD (U59_CTX),HL
    LD HL,0
    LD (U59_CTX+2),HL
undef59_next_context:
    PUSH IX
    LD IX,X32_NAMESPACE
    LD HL,(U59_CTX)
    LD DE,(U59_CTX+2)
    CALL id_directory_next
    POP IX
    JR NC,undef59_context_found
    CP MM_E_ABSENT
    SCF
    RET NZ
    XOR A
    RET
undef59_context_found:
    LD (U59_CTX),HL
    LD (U59_CTX+2),DE
    PUSH IX
    LD IX,X32_NAMESPACE
    LD A,13
    CALL record_view
    POP IX
    RET C
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD A,E
    OUT (0x9A),A
    LD A,D
    OUT (0x9B),A
    LD HL,0xD194
    CALL undef59_compare
    JP Z,undef59_active
    LD HL,0xD190
    LD DE,U59_CALLS
    LD BC,4
    LDIR
    LD HL,(U59_CALLS)
    LD DE,(U59_CALLS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,undef59_context_done
    CALL vec_length
    RET C
    LD (U59_COUNT),HL
    LD (U59_COUNT+2),DE
    LD HL,0
    LD (U59_INDEX),HL
    LD (U59_INDEX+2),HL
undef59_next_frame:
    LD HL,(U59_INDEX)
    LD DE,(U59_COUNT)
    OR A
    SBC HL,DE
    LD HL,(U59_INDEX+2)
    LD DE,(U59_COUNT+2)
    SBC HL,DE
    JR NC,undef59_context_done
    LD HL,U59_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(U59_CALLS)
    LD DE,(U59_CALLS+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM+12
    CALL undef59_compare
    JR Z,undef59_active
    LD HL,U59_INDEX
    CALL source32_increment
    RET C
    JR undef59_next_frame
undef59_context_done:
    LD HL,U59_CTX
    CALL source32_increment
    JR NC,undef59_next_context
    XOR A
    RET
undef59_compare:
    LD DE,U59_ID
    LD B,4
undef59_compare_byte:
    LD A,(DE)
    CP (HL)
    RET NZ
    INC DE
    INC HL
    DJNZ undef59_compare_byte
    RET
undef59_active:
    LD A,MM_E_UNDEF_ACTIVE
    SCF
    RET
