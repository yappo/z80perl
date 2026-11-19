; Perl's global lifecycle is independent of nested require/eval compilation.
; The byte is outside destructor-restored scratch regions, like STATUS_CURRENT.
V32_GLOBAL_PHASE EQU 29
GP59_PHASE EQU 0xEEFC
phase59_initialize:
    LD A,1
    LD (GP59_PHASE),A
    RET
phase59_compile_queue:
    CP 3
    JR Z,phase59_compile_set
    CP 4
    RET NZ
phase59_compile_set:
    PUSH AF
    DEC A
    CALL phase59_set
    POP AF
    RET
phase59_finish_queue:
    CP 3
    JP Z,phase59_compile_set
    CP 5
    RET NZ
    JP phase59_set

; perlvar specifies a one-way global lifecycle. Shutdown may drain queues
; for earlier stages after an error, but must not roll the global phase back.
phase59_set:
    PUSH AF
    PUSH BC
    LD B,A
    LD A,(GP59_PHASE)
    CP B
    JR NC,phase59_set_done
    LD A,B
    LD (GP59_PHASE),A
phase59_set_done:
    POP BC
    POP AF
    RET

; A=1 GLOBAL_PHASE, A=2 TAINT, A=3 compile-only flag; 0 ordinary. Raw sigil +
; control byte + suffix, as in Perl's symbol table; no module-name special case.
phase59_key:
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_length
    RET C
    LD A,D
    OR E
    OR H
    JP NZ,hints40_not_key
    LD A,L
    CP 2
    JR Z,phase59_key_compile
    CP 13
    JR Z,phase59_key_phase
    CP 6
    JP NZ,hints40_not_key
    LD HL,phase59_taint_name
    LD BC,0x0602
    JR phase59_key_compare
phase59_key_compile:
    LD HL,phase59_compile_name
    LD BC,0x0203
    JR phase59_key_compare
phase59_key_phase:
    LD HL,phase59_name
    LD BC,0x0D01
phase59_key_compare:
    PUSH HL
    LD HL,0
    LD (RG36_POS),HL
    LD (RG36_POS+2),HL
    POP HL
phase59_key_loop:
    PUSH BC
    PUSH HL
    CALL regex36_key_byte
    POP HL
    POP BC
    CP (HL)
    JP NZ,hints40_not_key
    INC HL
    DJNZ phase59_key_loop
    LD A,C
    OR A
    RET
phase59_name:
    DB 36,7,"LOBAL_PHASE"
phase59_compile_name:
    DB 36,3
phase59_taint_name:
    DB 36,20,"AINT"
phase59_new:
    PUSH AF
    CALL sv32_new
    POP BC
    RET C
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_GLOBAL_PHASE
    INC HL
    LD A,B
    CP 3
    JR Z,phase59_new_writable
    SET 7,(HL)
phase59_new_writable:
    LD DE,7
    ADD HL,DE
    LD (HL),B
    POP HL
    POP DE
    XOR A
    RET
phase59_resolve:
    LD A,(L32_MODE)
    OR A
    JR Z,phase59_read
    LD HL,(L32_CURRENT)
    LD DE,(L32_CURRENT+2)
    XOR A
    RET
phase59_read:
    LD HL,L32_CURRENT
    LD DE,PS37_ALIAS
    LD BC,4
    LDIR
    LD HL,(L32_VIEW)
    LD DE,8
    ADD HL,DE
    LD A,(HL)
    CP 1
    JR Z,phase59_read_phase
    LD BC,0
    CALL sv32_make_iv
    RET C
    JP pos37_read_cache
phase59_read_phase:
    LD A,(GP59_PHASE)
    LD L,A
    LD H,0
    ADD HL,HL
    LD D,H
    LD E,L
    ADD HL,HL
    ADD HL,HL
    ADD HL,DE
    LD DE,phase59_names
    ADD HL,DE
    LD C,(HL)
    LD B,0
    INC HL
    LD (S32_LOCAL_LENGTH),BC
    LD DE,S32_BYTES
    LDIR
    CALL scalar32_local_pv
    RET C
    JP pos37_read_cache
phase59_names:
    DB 9,"CONSTRUCT"
    DB 5,"START",0,0,0,0
    DB 5,"CHECK",0,0,0,0
    DB 4,"INIT",0,0,0,0,0
    DB 3,"RUN",0,0,0,0,0,0
    DB 3,"END",0,0,0,0,0,0
    DB 8,"DESTRUCT",0

; local preserves the magic and readonly flag in a new scalar. No global
; phase or taint state is saved/restored: local does not change either.
phase59_local:
    LD A,136
    LD (LC32_KIND),A
    LD HL,0
    LD (LC40_HINTS),HL
    LD (LC40_HINTS+2),HL
    XOR A
    RET
phase59_local_new:
    LD HL,(LC32_OLD)
    LD DE,(LC32_OLD+2)
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD A,(HL)
    JP phase59_new

; There is no -c execution mode yet. Reject attempts to change it instead
; of pretending that a scalar assignment changes the interpreter's driver.
phase59_write:
    JP module32_unsupported
