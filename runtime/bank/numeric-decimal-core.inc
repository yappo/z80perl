; Exact decimal conversion uses bounded 4096-bit unsigned integers in a
; temporary RAM page. No decimal arithmetic is delegated to the host.
N39_PAGE EQU 0xF0A4
N39_WINDOW EQU 0xF0A6
B39_N EQU 0xD000
B39_D EQU 0xD200
B39_T EQU 0xD400
B39_BASE EQU 0xD800
B39_SHIFT_AMOUNT EQU 0xD802
B39_BITS EQU 0xD804
B39_CARRY EQU 0xD805
B39_EXP EQU 0xD806
B39_LOOP EQU 0xD808
B39_SIZE EQU 0xD85A

b39_map:
    LD HL,(N39_PAGE)
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    RET
b39_begin:
    IN A,(0x9A)
    LD L,A
    IN A,(0x9B)
    LD H,A
    LD (N39_WINDOW),HL
    CALL mm_page_alloc
    RET C
    LD (N39_PAGE),HL
    CALL b39_map
    LD HL,0xD000
    LD DE,0xD001
    LD BC,4095
    LD (HL),0
    LDIR
    LD HL,512
    LD (B39_SIZE),HL
    XOR A
    RET
b39_end:
    PUSH AF
    LD HL,(N39_WINDOW)
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,(N39_PAGE)
    CALL mm_page_free
    POP BC
    RET C
    LD HL,0
    LD (N39_PAGE),HL
    PUSH BC
    POP AF
    RET
b39_zero:
    LD (HL),0
    LD D,H
    LD E,L
    INC DE
    LD BC,(B39_SIZE)
    DEC BC
    LDIR
    RET
b39_copy:
    EX DE,HL
    LD BC,(B39_SIZE)
    LDIR
    RET
; A logical left shift of one bit, carry reports a 4096-bit overflow.
b39_left:
    CALL b39_grow
    CALL b39_loop_count
    OR A
b39_left_page:
b39_left_byte:
    RL (HL)
    INC HL
    DJNZ b39_left_byte
    LD B,0
    DEC C
    JR NZ,b39_left_page
    RET
; HL left, DE right, carry iff left<right. No mutation.
b39_compare:
    LD BC,(B39_SIZE)
    DEC BC
    ADD HL,BC
    EX DE,HL
    ADD HL,BC
    EX DE,HL
    CALL b39_loop_count
b39_compare_page:
b39_compare_byte:
    LD A,(DE)
    CP (HL)
    JR NZ,b39_compare_different
    DEC HL
    DEC DE
    DJNZ b39_compare_byte
    LD B,0
    DEC C
    JR NZ,b39_compare_page
    XOR A
    RET
b39_compare_different:
    CCF
    RET
; HL -= DE. The complement/add chain leaves carry as a borrow on return.
b39_sub:
    CALL b39_loop_count
    SCF
b39_sub_page:
b39_sub_byte:
    LD A,(DE)
    CPL
    ADC A,(HL)
    LD (HL),A
    INC HL
    INC DE
    DJNZ b39_sub_byte
    LD B,0
    DEC C
    JR NZ,b39_sub_page
    CCF
    RET
; HL=value -> HL=bit length, zero for zero.
b39_length:
    LD DE,(B39_SIZE)
    DEC DE
    ADD HL,DE
b39_length_scan:
    LD A,(HL)
    OR A
    JR NZ,b39_length_byte
    DEC HL
    DEC DE
    BIT 7,D
    JR Z,b39_length_scan
    LD HL,0
    RET
b39_length_byte:
    LD B,8
b39_length_bit:
    BIT 7,A
    JR NZ,b39_length_ready
    ADD A,A
    DJNZ b39_length_bit
b39_length_ready:
    EX DE,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD D,0
    LD E,B
    ADD HL,DE
    RET
; HL <<= DE bits. Move whole bytes once, then at most seven bit shifts.
b39_shift:
    LD (B39_BASE),HL
    LD A,E
    AND 7
    LD (B39_BITS),A
    SRL D
    RR E
    SRL D
    RR E
    SRL D
    RR E
    LD (B39_SHIFT_AMOUNT),DE
    LD A,D
    CP 2
    JP NC,b39_zero
    OR E
    JR Z,b39_shift_bits
    PUSH HL
    PUSH DE
    LD HL,(B39_SIZE)
    ADD HL,DE
    LD BC,512
    OR A
    SBC HL,BC
    JR C,b39_shift_width
    LD HL,0
b39_shift_width:
    ADD HL,BC
    LD (B39_SIZE),HL
    POP DE
    POP HL
    LD BC,(B39_SIZE)
    DEC BC
    ADD HL,BC
    PUSH HL
    OR A
    SBC HL,DE
    EX DE,HL
    POP HL
    EX DE,HL
    PUSH HL
    LD HL,(B39_SIZE)
    LD BC,(B39_SHIFT_AMOUNT)
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    POP HL
    LDDR
    LD HL,(B39_BASE)
    LD BC,(B39_SHIFT_AMOUNT)
b39_shift_clear:
    LD (HL),0
    INC HL
    DEC BC
    LD A,B
    OR C
    JR NZ,b39_shift_clear
b39_shift_bits:
    LD A,(B39_BITS)
    OR A
    RET Z
    DEC A
    LD (B39_BITS),A
    LD HL,(B39_BASE)
    CALL b39_left
    JR b39_shift_bits
; HL *= 10. All values used by conversion fit in 4096 bits.
b39_times10:
    CALL b39_grow
    XOR A
    LD (B39_CARRY),A
    CALL b39_loop_count
b39_times10_page:
b39_times10_byte:
    LD E,(HL)
    LD D,0
    PUSH HL
    EX DE,HL
    ADD HL,HL
    LD D,H
    LD E,L
    ADD HL,HL
    ADD HL,HL
    ADD HL,DE
    LD A,(B39_CARRY)
    ADD A,L
    JR NC,b39_times10_store
    INC H
b39_times10_store:
    LD E,A
    LD A,H
    LD (B39_CARRY),A
    POP HL
    LD (HL),E
    INC HL
    DJNZ b39_times10_byte
    LD B,0
    DEC C
    JR NZ,b39_times10_page
    RET

; N/D/T are zero above the shared active width. Only growth is allowed
; within one conversion. Reserve a byte before multiplication/left shift.
b39_grow:
    PUSH HL
    PUSH DE
    LD DE,(B39_SIZE)
    LD A,D
    CP 2
    JR Z,b39_grow_done
    DEC DE
    ADD HL,DE
    LD A,(HL)
    OR A
    JR Z,b39_grow_done
    INC DE
    INC DE
    LD (B39_SIZE),DE
b39_grow_done:
    POP DE
    POP HL
    RET
; Return first chunk length B (0=256), number of chunks C. Keep pointers.
b39_loop_count:
    LD BC,(B39_SIZE)
    LD A,C
    OR A
    JR Z,b39_loop_count_full
    INC B
b39_loop_count_full:
    LD C,B
    LD B,A
    RET

; Exact positive rational N/D -> rounded binary64 R. R+9 carries sign.
; N and D are destructive scratch; zero denominator is not permitted.
b39_float:
    LD HL,B39_N
    CALL b39_length
    LD A,H
    OR L
    JP Z,f64_zero
    PUSH HL
    LD HL,B39_D
    CALL b39_length
    EX DE,HL
    POP HL
    OR A
    SBC HL,DE
    LD (B39_EXP),HL
    JP M,b39_float_small
    EX DE,HL
    LD HL,B39_D
    CALL b39_shift
    JR b39_float_aligned
b39_float_small:
    CALL scalar32_negate
    EX DE,HL
    LD HL,B39_N
    CALL b39_shift
b39_float_aligned:
    LD HL,B39_N
    LD DE,B39_D
    CALL b39_compare
    JR NC,b39_float_ready
    LD HL,B39_N
    CALL b39_left
    LD HL,(B39_EXP)
    DEC HL
    LD (B39_EXP),HL
b39_float_ready:
    LD HL,N39_R
    CALL u64_zero
    LD A,56
    LD (B39_LOOP),A
b39_float_loop:
    LD HL,N39_R
    CALL u64_left
    LD HL,B39_N
    LD DE,B39_D
    CALL b39_compare
    JR C,b39_float_next
    LD HL,B39_N
    LD DE,B39_D
    CALL b39_sub
    LD HL,N39_R
    SET 0,(HL)
b39_float_next:
    LD HL,B39_N
    CALL b39_left
    LD A,(B39_LOOP)
    DEC A
    LD (B39_LOOP),A
    JR NZ,b39_float_loop
    LD HL,B39_N
    CALL b39_length
    LD A,H
    OR L
    JR Z,b39_float_pack
    LD HL,N39_R
    SET 0,(HL)
b39_float_pack:
    LD A,(B39_STICKY)
    OR A
    JR Z,b39_float_exponent
    LD HL,N39_R
    SET 0,(HL)
b39_float_exponent:
    LD HL,(B39_EXP)
    LD (N39_R+10),HL
    XOR A
    LD (N39_R+12),A
    JP f64_pack
