; Sleep waits on the wall clock by executing ordinary Z80 instructions.
; There is no host-side delay or interpreter work inside the clock device.
SL59_START EQU 0xC120
SL59_SECONDS EQU 0xC130
SL59_DURATION EQU 0xC140
semantic32_59_sleep:
    LD A,163
    LD HL,1
    JP semantic42_random_arg
semantic32_59_sleep_call:
    LD A,163
    LD HL,2
    JP semantic59_unary_call
semantic32_59_sleep_empty:
    LD A,163
    JP semantic42_random_empty
sleep59_run:
    LD A,(X32_OP+16)
    OR A
    JR Z,sleep59_forever
    CALL warning41_numeric_pair
    RET C
    OR A
    RET NZ
    CALL run32_pop_left
    RET C
    CALL n39_integer
    RET C
    ; pp_sleep uses POPi: a UV operand is converted to signed IV first.
    LD A,(N39_R+7)
    BIT 7,A
    JP NZ,sleep59_negative
sleep59_duration:
    ; Fixed Perl passes a U32 duration to the platform's sleep.
    LD HL,(N39_R)
    LD DE,(N39_R+2)
    CALL n39_from_u32
    LD HL,N39_A
    LD DE,N39_R
    CALL n39_copy_slot
    LD HL,1000
    CALL n39_from_i16
    LD HL,N39_B
    LD DE,N39_R
    CALL n39_copy_slot
    LD A,9
    CALL n39_operation
    RET C
    LD HL,SL59_DURATION
    LD DE,N39_R
    CALL u64_copy
    CALL clock59_capture
    LD HL,SL59_START
    LD DE,CK59_MS
    CALL u64_copy
    CALL clock59_split
    LD HL,SL59_SECONDS
    LD DE,N39_R
    CALL u64_copy
sleep59_poll:
    CALL clock59_capture
    LD HL,N39_R
    LD DE,CK59_MS
    CALL u64_copy
    LD HL,N39_R
    LD DE,SL59_START
    CALL u64_sub
    LD A,(N39_R+7)
    BIT 7,A
    JR NZ,sleep59_poll
    LD HL,N39_R
    LD DE,SL59_DURATION
    CALL u64_compare
    JR C,sleep59_poll
    CALL clock59_split
    LD HL,N39_R
    LD DE,SL59_SECONDS
    CALL u64_sub
    LD A,(N39_R+7)
    RLCA
    AND 1
    LD (N39_R+8),A
    CALL n39_make
    RET C
    JP run32_push_owned
; Signal delivery is not implemented. Host pause/stop/T-state limits still
; work at CPU boundaries, including an argument-free sleep.
sleep59_forever:
    JP sleep59_forever
sleep59_negative:
    ; Conversion has consumed the operand. A hook enters another call and
    ; replaces X32_LEFT, so release it before scheduling that call.
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    RET C
    LD A,24
    CALL warning41_enabled_d
    RET C
    OR A
    JP Z,sleep59_negative_result
    DEC A
    LD (X32_DIAG_FATAL),A
    CALL io46_message_begin
    RET C
    LD HL,sleep59_negative_text
sleep59_negative_byte:
    LD A,(HL)
    OR A
    JR Z,sleep59_negative_suffix
    CALL exception32_emit_byte
    INC HL
    JR sleep59_negative_byte
sleep59_negative_suffix:
    CALL diagnostic32_suffix_only
    RET C
    LD A,(EX32_CAPTURE)
    OR A
    CALL NZ,exception32_end_message
    RET C
    CALL hook32_start
    RET C
    OR A
    JR NZ,sleep59_negative_suspend
    LD A,(X32_DIAG_FATAL)
    OR A
    JR Z,sleep59_negative_result
    CALL exception32_uncaught_die
    RET C
    LD A,MM_E_DIE
    SCF
    RET
sleep59_negative_suspend:
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_length
    RET C
    CALL caller32_depth_decrement
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_read
    RET C
    LD A,14
    LD (VC_ITEM+11),A
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_write
    RET C
    LD A,1
    OR A
    RET
sleep59_negative_resume:
    LD HL,HK32_VALUE
    CALL sv32_clear_owner
    RET C
    CALL sleep59_negative_result
    RET C
    LD A,1
    OR A
    RET
sleep59_negative_result:
    LD A,22
    CALL io46_set_errno
    LD BC,0
    CALL sv32_make_iv
    RET C
    JP run32_push_owned
sleep59_negative_text:
    DB "sleep() with negative argument",0
