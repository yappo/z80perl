; Perl's drand48: state=(state*0x5deece66d+11) mod 2^48.
; The seed/state belong to the machine, not a call or compiler context.
; Power-on implicit seed is 1. srand() uses the next state's low 32 bits.
RD42_READY EQU 0xEFD4
RD42_STATE EQU 0xEFD8
RD42_FRACTION EQU 0xCFC0
random42_init:
    PUSH HL
    LD HL,RD42_READY
    LD DE,RD42_READY+1
    LD BC,11
    LD (HL),0
    LDIR
    POP HL
    RET
random42_seed:
    LD HL,0x330E
    LD (RD42_STATE),HL
    LD HL,(N39_R)
    LD (RD42_STATE+2),HL
    LD HL,(N39_R+2)
    LD (RD42_STATE+4),HL
    LD HL,0
    LD (RD42_STATE+6),HL
    LD A,1
    LD (RD42_READY),A
    RET
random42_ready:
    LD A,(RD42_READY)
    OR A
    RET NZ
    LD HL,1
    CALL n39_from_i16
    JP random42_seed
random42_next:
    CALL random42_ready
    LD HL,N39_A
    LD DE,RD42_STATE
    CALL u64_copy
    LD HL,random42_multiplier
    LD DE,N39_B
    LD BC,8
    LDIR
    CALL u64_multiply
    LD HL,random42_increment
    LD DE,N39_B
    LD BC,8
    LDIR
    LD HL,N39_P
    LD DE,N39_B
    CALL u64_add
    LD HL,N39_P
    LD DE,RD42_STATE
    LD BC,6
    LDIR
    RET
random42_rand:
    LD A,(X32_OP+16)
    OR A
    JR Z,random42_generate
    CALL warning41_numeric_pair
    RET C
    OR A
    RET NZ
    CALL run32_pop_left
    RET C
random42_generate:
    CALL random42_next
    LD HL,N39_R
    LD DE,RD42_STATE
    CALL u64_copy
    LD A,1
    LD (N39_R+8),A
    PUSH IX
    LD IX,N39_R
    CALL f64_unpack
    POP IX
    LD HL,(N39_R+10)
    LD DE,48
    OR A
    SBC HL,DE
    LD (N39_R+10),HL
    CALL f64_pack
    LD HL,N39_R
    LD DE,RD42_FRACTION
    LD BC,9
    LDIR
    LD A,(X32_OP+16)
    OR A
    JR Z,random42_result
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL n39_load
    RET C
    ; Both integer zero and signed floating zero mean a bound of one.
    LD HL,N39_R
    LD B,7
    XOR A
random42_bound_zero:
    OR (HL)
    INC HL
    DJNZ random42_bound_zero
    LD C,A
    LD A,(HL)
    AND 127
    OR C
    JR Z,random42_result
    LD HL,N39_B
    LD DE,N39_R
    CALL n39_copy_slot
    LD HL,RD42_FRACTION
    LD DE,N39_A
    LD BC,9
    LDIR
    LD A,9
    CALL f64_operation
    RET C
    JR random42_make
random42_result:
    LD HL,RD42_FRACTION
    LD DE,N39_R
    LD BC,9
    LDIR
random42_make:
    CALL n39_make
    RET C
    JP run32_push_owned
random42_srand:
    LD A,(X32_OP+16)
    OR A
    JR Z,random42_default_seed
    CALL warning41_numeric_pair
    RET C
    OR A
    RET NZ
    CALL run32_pop_left
    RET C
    CALL random42_parse_seed
    RET C
    OR A
    JP NZ,random42_overflow
    JP random42_seed_value
random42_default_seed:
    CALL random42_next
    LD HL,(RD42_STATE)
    LD DE,(RD42_STATE+2)
    CALL n39_from_u32
random42_seed_value:
    LD A,1
    LD (N39_R+8),A
    CALL random42_seed
    LD HL,N39_R
    CALL u64_iszero
    JR NZ,random42_make
    LD HL,random42_true_zero
    LD BC,10
    LD (S32_LOCAL_LENGTH),BC
    LD DE,S32_BYTES
    LDIR
    CALL scalar32_local_pv
    RET C
    JP run32_push_owned
random42_multiplier:
    DB 0x6D,0xE6,0xEC,0xDE,5,0,0,0
random42_increment:
    DB 11,0,0,0,0,0,0,0
random42_true_zero:
    DB "0 but true"

; pp_srand uses SvPV + grok_number, not the ordinary SvUV conversion.
; Accept an absolute decimal integer part and an optional discarded fraction.
; Exponent strings, trailing junk, NaN/Inf and overflow lack IN_UV.
random42_parse_seed:
    CALL scalar32_string
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    CALL scalar32_capture
    RET C
    LD HL,S32_CACHE+8
    LD DE,N39_ORIGINAL_A
    LD BC,12
    LDIR
    CALL random42_parse_reset
    LD HL,(NI39_LEFT)
    LD DE,10
    OR A
    SBC HL,DE
    LD A,H
    OR L
    LD HL,(NI39_LEFT+2)
    OR H
    OR L
    JR NZ,random42_parse_start
    PUSH IX
    LD IX,random42_true_zero
    LD B,10
random42_zero_text:
    PUSH BC
    CALL ni39_peek
    POP BC
    JR C,random42_zero_abort
    CP (IX+0)
    JR NZ,random42_zero_restart
    INC IX
    CALL ni39_advance
    DJNZ random42_zero_text
    POP IX
    JP random42_seed_valid
random42_zero_abort:
    POP IX
    RET
random42_zero_restart:
    POP IX
random42_parse_start:
    CALL random42_parse_reset
random42_seed_space:
    CALL ni39_peek
    RET C
    OR A
    JP Z,random42_seed_invalid
    CALL b39_space
    JR NZ,random42_seed_sign
    CALL ni39_advance
    JR random42_seed_space
random42_seed_sign:
    CALL ni39_peek
    RET C
    CP 43
    JR Z,random42_seed_sign_take
    CP 45
    JR NZ,random42_seed_digits
random42_seed_sign_take:
    CALL ni39_advance
random42_seed_digits:
    CALL ni39_peek
    RET C
    CP 48
    JR C,random42_seed_fraction
    CP 58
    JR NC,random42_seed_fraction
    SUB 48
    LD (NI39_DIGIT),A
    LD A,1
    LD (NI39_SEEN),A
    LD HL,N39_R
    CALL u64_left
    JP C,random42_seed_invalid
    LD HL,N39_T
    LD DE,N39_R
    CALL u64_copy
    LD HL,N39_R
    CALL u64_left
    JP C,random42_seed_invalid
    LD HL,N39_R
    CALL u64_left
    JP C,random42_seed_invalid
    LD HL,N39_R
    LD DE,N39_T
    CALL u64_add
    JP C,random42_seed_invalid
    LD HL,N39_T
    CALL u64_zero
    LD A,(NI39_DIGIT)
    LD (N39_T),A
    LD HL,N39_R
    LD DE,N39_T
    CALL u64_add
    JP C,random42_seed_invalid
    CALL ni39_advance
    JR random42_seed_digits
random42_seed_fraction:
    CP 46
    JR NZ,random42_seed_tail
random42_fraction_next:
    CALL ni39_advance
    CALL ni39_peek
    RET C
    CP 48
    JR C,random42_seed_tail
    CP 58
    JR NC,random42_seed_tail
    LD A,1
    LD (NI39_SEEN),A
    JR random42_fraction_next
random42_seed_tail:
    OR A
    JR Z,random42_seed_end
    CALL b39_space
    JR NZ,random42_seed_invalid
    CALL ni39_advance
    CALL ni39_peek
    RET C
    JR random42_seed_tail
random42_seed_end:
    LD A,(NI39_SEEN)
    OR A
    JR Z,random42_seed_invalid
random42_seed_valid:
    LD A,1
    LD (N39_R+8),A
    XOR A
    RET
random42_parse_reset:
    LD HL,N39_ORIGINAL_A+4
    LD DE,NI39_POS
    LD BC,8
    LDIR
    XOR A
    LD (NI39_SEEN),A
    LD HL,N39_R
    JP u64_zero
random42_seed_invalid:
    LD HL,N39_R
    LD B,8
random42_seed_max:
    LD (HL),255
    INC HL
    DJNZ random42_seed_max
    LD A,1
    LD (N39_R+8),A
    OR A
    RET

random42_overflow:
    ; The chosen seed must survive an arbitrary warning hook unchanged.
    CALL n39_make
    RET C
    CALL run32_push_owned
    RET C
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    RET C
    LD HL,X32_EXTRA
    CALL sv32_clear_owner
    RET C
    LD A,30
    CALL warning41_enabled_d
    RET C
    OR A
    JP Z,random42_seed_resume
    CP 2
    LD A,0
    JR NZ,random42_warning_mode
    INC A
random42_warning_mode:
    LD (X32_DIAG_FATAL),A
    CALL diagnostic32_location
    RET C
    CALL hook32_lookup
    RET C
    LD A,(X32_DIAG_FATAL)
    OR A
    JR Z,random42_warn_capture
    CALL exception32_begin_message
    JR random42_warn_text
random42_warn_capture:
    CALL hook32_capture
random42_warn_text:
    RET C
    LD A,0xF1
    LD (S32_PORT),A
    LD A,(EX32_CAPTURE)
    OR A
    JR Z,random42_warn_output
    XOR A
    LD (S32_PORT),A
random42_warn_output:
    LD HL,random42_overflow_text
    CALL random42_text
    CALL diagnostic32_suffix_only
    RET C
    LD A,(EX32_CAPTURE)
    OR A
    CALL NZ,exception32_end_message
    RET C
    CALL hook32_start
    RET C
    OR A
    JR NZ,random42_save_hook
    LD A,(X32_DIAG_FATAL)
    OR A
    JR Z,random42_seed_resume
    CALL exception32_uncaught_die
    RET C
    LD A,MM_E_DIE
    SCF
    RET
random42_save_hook:
    LD HL,HK32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_length
    RET C
    CALL globwarn32_previous
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_read
    RET C
    LD A,4
    LD (VC_ITEM+11),A
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_write
    RET C
    LD A,1
    OR A
    RET
random42_hook_resume:
    LD HL,HK32_VALUE
    CALL sv32_clear_owner
    RET C
    CALL random42_seed_resume
    RET C
    LD A,1
    OR A
    RET
random42_seed_resume:
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    RET C
    CALL run32_pop_left
    RET C
    CALL n39_load
    RET C
    JP random42_seed_value
random42_overflow_text:
    DB "Integer overflow in srand",0
random42_text:
    LD A,(HL)
    OR A
    RET Z
    CALL exception32_emit_byte
    INC HL
    JR random42_text
