; Exact signed/unsigned decimal integers need no decimal-work page. Other
; spellings and overflow fall back to the complete parser with input intact.
; A=1 means success, A=0 means use the general parser. Carry reports buffer
; errors. Original A/B and IX/IY are preserved; no callback or allocation.
NI39_POS EQU 0xF080
NI39_LEFT EQU 0xF084
NI39_SIGN EQU 0xF088
NI39_DIGIT EQU 0xF089
NI39_SEEN EQU 0xF08A
ni39_parse:
    IN A,(0x9A)
    LD L,A
    IN A,(0x9B)
    LD H,A
    PUSH HL
    CALL ni39_inner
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
ni39_inner:
    LD HL,N39_ORIGINAL_A+4
    LD DE,NI39_POS
    LD BC,8
    LDIR
    XOR A
    LD (NI39_SIGN),A
    LD (NI39_SEEN),A
    LD HL,N39_R
    CALL u64_zero
    CALL ni39_peek
    RET C
    OR A
    RET Z
    CP 43
    JR Z,ni39_take_sign
    CP 45
    JR NZ,ni39_digits
    LD A,128
    LD (NI39_SIGN),A
ni39_take_sign:
    CALL ni39_advance
ni39_digits:
    CALL ni39_peek
    RET C
    OR A
    JR Z,ni39_end
    CP 48
    JR C,ni39_fallback
    CP 58
    JR NC,ni39_fallback
    SUB 48
    LD (NI39_DIGIT),A
    LD A,1
    LD (NI39_SEEN),A
    LD HL,N39_R
    CALL u64_left
    JR C,ni39_fallback
    LD HL,N39_T
    LD DE,N39_R
    CALL u64_copy
    LD HL,N39_R
    CALL u64_left
    JR C,ni39_fallback
    LD HL,N39_R
    CALL u64_left
    JR C,ni39_fallback
    LD HL,N39_R
    LD DE,N39_T
    CALL u64_add
    JR C,ni39_fallback
    LD HL,N39_T
    CALL u64_zero
    LD A,(NI39_DIGIT)
    LD (N39_T),A
    LD HL,N39_R
    LD DE,N39_T
    CALL u64_add
    JR C,ni39_fallback
    CALL ni39_advance
    JR ni39_digits
ni39_end:
    LD A,(NI39_SEEN)
    OR A
    RET Z
    LD A,(NI39_SIGN)
    OR A
    JR Z,ni39_positive
    LD HL,N39_R
    CALL u64_iszero
    JR Z,ni39_fallback
    LD A,(N39_R+7)
    CP 128
    JR C,ni39_negative
    JR NZ,ni39_fallback
    LD HL,N39_R
    LD B,7
    XOR A
ni39_minimum:
    OR (HL)
    INC HL
    DJNZ ni39_minimum
    JR NZ,ni39_fallback
ni39_negative:
    LD HL,N39_R
    CALL u64_negate
    XOR A
    JR ni39_kind
ni39_positive:
    LD A,(N39_R+7)
    RLCA
    AND 1
ni39_kind:
    LD (N39_R+8),A
    LD A,2
    LD (N39_PARSE_VALID),A
    LD A,1
    OR A
    RET
ni39_fallback:
    XOR A
    RET
ni39_peek:
    LD HL,(NI39_LEFT)
    LD DE,(NI39_LEFT+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,NI39_POS
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(N39_ORIGINAL_A)
    LD DE,(N39_ORIGINAL_A+2)
    CALL buf_page
    RET C
    CALL byte32_map
    LD A,(HL)
    ; NUL is not end-of-input. Force fallback instead of accepting a prefix.
    OR A
    RET NZ
    LD A,255
    OR A
    RET
ni39_advance:
    LD HL,NI39_POS
    CALL source32_increment
    LD HL,(NI39_LEFT)
    LD DE,(NI39_LEFT+2)
    LD A,H
    OR L
    JR NZ,ni39_decrement
    DEC DE
ni39_decrement:
    DEC HL
    LD (NI39_LEFT),HL
    LD (NI39_LEFT+2),DE
    RET
