; PV +20 owns an optional 24-byte buffer: original PV range[12], packed
; number[9], parse-valid byte, reserved[2]. The cache buffer owns one reference
; to the original byte buffer, forcing existing copy-on-write paths to preserve
; its bytes. Cloned PVs may share a cache; offsets/length are checked on lookup.
; Class (+24) and regex position (+28) remain independent. No Perl callbacks.
NC39_CACHE EQU 0xF070

nc39_get:
    IN A,(0x9A)
    LD L,A
    IN A,(0x9B)
    LD H,A
    PUSH HL
    CALL nc39_lookup
    JR nc39_restore
nc39_put:
    IN A,(0x9A)
    LD L,A
    IN A,(0x9B)
    LD H,A
    PUSH HL
    CALL nc39_create
nc39_restore:
    PUSH AF
    POP BC
    POP HL
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    PUSH BC
    POP AF
    RET
nc39_lookup:
    ; Both operands may name the same SV. Converting the right operand can
    ; publish a cache after the left header was captured; refresh its owner.
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL sv32_view
    RET C
    LD DE,20
    ADD HL,DE
    LD DE,S32_CACHE+20
    LD BC,4
    LDIR
    LD HL,(S32_CACHE+20)
    LD DE,(S32_CACHE+22)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD (NC39_CACHE),HL
    LD (NC39_CACHE+2),DE
    CALL nc39_view
    RET C
    LD DE,S32_CACHE+8
    LD B,12
nc39_match:
    LD A,(DE)
    CP (HL)
    JR NZ,nc39_miss
    INC HL
    INC DE
    DJNZ nc39_match
    LD DE,N39_R
    LD BC,9
    LDIR
    LD A,(HL)
    LD (N39_PARSE_VALID),A
    LD A,1
    OR A
    RET
nc39_miss:
    XOR A
    RET
nc39_view:
    PUSH DE
    PUSH HL
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    POP HL
    POP DE
    CALL buf_page
    RET C
    JP byte32_map

; Cache allocation is optional. An allocation failure must not turn a
; successfully converted Perl value into a language error.
nc39_create:
    LD HL,(S32_CACHE+20)
    LD DE,(S32_CACHE+22)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,nc39_allocate
    PUSH DE
    PUSH HL
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL sv32_view
    JP C,nc39_old_error
    LD DE,20
    ADD HL,DE
    LD B,4
    XOR A
nc39_detach:
    LD (HL),A
    INC HL
    DJNZ nc39_detach
    POP HL
    POP DE
    CALL nc39_release
    RET C
nc39_allocate:
    LD HL,0
    LD (S32_CACHE+20),HL
    LD (S32_CACHE+22),HL
    LD HL,24
    LD DE,0
    CALL buf_new
    JR C,nc39_optional
    LD (NC39_CACHE),HL
    LD (NC39_CACHE+2),DE
    LD HL,(S32_CACHE+8)
    LD DE,(S32_CACHE+10)
    CALL buf_retain
    JR C,nc39_unowned_error
    LD HL,(NC39_CACHE)
    LD DE,(NC39_CACHE+2)
    CALL nc39_view
    JR C,nc39_owned_failed
    EX DE,HL
    LD HL,S32_CACHE+8
    LD BC,12
    LDIR
    LD HL,N39_R
    LD BC,9
    LDIR
    LD A,(N39_PARSE_VALID)
    LD (DE),A
    INC DE
    XOR A
    LD (DE),A
    INC DE
    LD (DE),A
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL sv32_view
    JR C,nc39_owned_failed
    LD DE,20
    ADD HL,DE
    EX DE,HL
    LD HL,NC39_CACHE
    LD BC,4
    LDIR
    LD HL,NC39_CACHE
    LD DE,S32_CACHE+20
    LD BC,4
    LDIR
    XOR A
    RET
nc39_old_error:
    POP HL
    POP DE
    RET
nc39_owned_failed:
    PUSH AF
    LD HL,(S32_CACHE+8)
    LD DE,(S32_CACHE+10)
    CALL buf_release
    JR nc39_unowned_failed
nc39_unowned_error:
    PUSH AF
nc39_unowned_failed:
    LD HL,(NC39_CACHE)
    LD DE,(NC39_CACHE+2)
    CALL buf_release
    POP AF
nc39_optional:
    CP MM_E_CAPACITY
    JR Z,nc39_optional_clear
    CP MM_E_ID_EXHAUSTED
    JR Z,nc39_optional_clear
    CP MM_E_OVERFLOW
    JR Z,nc39_optional_clear
    SCF
    RET
nc39_optional_clear:
    XOR A
    RET

; Borrowed cache ID -> drop one owner. Only the last cache-buffer owner
; releases the retained original buffer. Ordinary BF IDs never use this entry.
nc39_release:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD (NC39_CACHE),HL
    LD (NC39_CACHE+2),DE
    IN A,(0x9A)
    LD L,A
    IN A,(0x9B)
    LD H,A
    PUSH HL
    CALL nc39_release_inner
    JP nc39_restore
nc39_release_inner:
    LD HL,(NC39_CACHE)
    LD DE,(NC39_CACHE+2)
    CALL buf_length
    RET C
    LD A,(BF_CACHE)
    CP 1
    JR NZ,nc39_release_buffer
    LD A,(BF_CACHE+1)
    LD HL,(BF_CACHE+2)
    OR H
    OR L
    JR NZ,nc39_release_buffer
    LD HL,(NC39_CACHE)
    LD DE,(NC39_CACHE+2)
    CALL nc39_view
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
nc39_release_buffer:
    LD HL,(NC39_CACHE)
    LD DE,(NC39_CACHE+2)
    JP buf_release

; HL points at a real or copied PV header (at least 24 bytes).
nc39_release_pv:
    PUSH HL
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    CALL nc39_release
    POP HL
    RET C
    CALL sv32_payload_id
    JP buf_release
