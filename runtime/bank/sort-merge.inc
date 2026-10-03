; Pure-comparison stable natural merge sort. All work executes as Z80 code.
; Work vectors contain borrowed SV IDs. The original input AV keeps every
; owner until a complete permutation is published by replacing its vector.
; No Perl callback runs here: generic blocks keep their runops continuation.
; Context-local scratch is valid until this synchronous OP helper returns.
MG32_A EQU 0xC980
MG32_B EQU 0xC984
MG32_RUNS EQU 0xC988
MG32_ORIGINAL EQU 0xC98C
MG32_N EQU 0xC990
MG32_I EQU 0xC994
MG32_J EQU 0xC998
MG32_K EQU 0xC99C
MG32_BEGIN EQU 0xC9A0
MG32_END EQU 0xC9A4
MG32_MID EQU 0xC9A8
MG32_NR EQU 0xC9AC
MG32_R EQU 0xC9B0
MG32_OUT_RUN EQU 0xC9B4
MG32_LEFT EQU 0xC9B8
MG32_RIGHT EQU 0xC9BC
MG32_IV EQU 0xC9C0
MG32_MODE EQU 0xC9C2
MG32_SENSE EQU 0xC9C3
MG32_ERROR EQU 0xC9C4
MG32_ORDER EQU 0xC9C5
MG32_TMP EQU 0xC9C8

merge32_sort:
    LD (MG32_MODE),A
    LD HL,MG32_A
    LD DE,MG32_A+1
    LD BC,11
    LD (HL),0
    LDIR
    CALL merge32_body
    LD (MG32_ERROR),A
    PUSH AF
    CALL merge32_cleanup
    POP BC
    BIT 0,C
    RET Z
    LD A,(MG32_ERROR)
    SCF
    RET
merge32_cleanup:
    LD HL,(MG32_A)
    LD DE,(MG32_A+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,merge32_drop_MG32_A
    CALL vec_delete
    RET C
    LD HL,0
    LD (MG32_A),HL
    LD (MG32_A+2),HL
merge32_drop_MG32_A:
    LD HL,(MG32_B)
    LD DE,(MG32_B+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,merge32_drop_MG32_B
    CALL vec_delete
    RET C
    LD HL,0
    LD (MG32_B),HL
    LD (MG32_B+2),HL
merge32_drop_MG32_B:
    LD HL,(MG32_RUNS)
    LD DE,(MG32_RUNS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,merge32_drop_MG32_RUNS
    CALL vec_delete
    RET C
    LD HL,0
    LD (MG32_RUNS),HL
    LD (MG32_RUNS+2),HL
merge32_drop_MG32_RUNS:
    XOR A
    RET
merge32_body:
    LD HL,(LP32_FRAME+28)
    LD DE,(LP32_FRAME+28+2)
    CALL av32_load
    RET C
    LD HL,A32_VECTOR
    LD DE,MG32_ORIGINAL
    LD BC,4
    LDIR
    LD HL,(MG32_ORIGINAL)
    LD DE,(MG32_ORIGINAL+2)
    CALL vec_length
    RET C
    LD (MG32_N),HL
    LD (MG32_N+2),DE
    LD A,D
    OR E
    JR NZ,merge32_allocate
    LD BC,2
    OR A
    SBC HL,BC
    JR NC,merge32_allocate
    XOR A
    RET
merge32_allocate:
    LD BC,4
    CALL vec_new
    RET C
    LD (MG32_A),HL
    LD (MG32_A+2),DE
    LD HL,MG32_N
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(MG32_A)
    LD DE,(MG32_A+2)
    CALL vec_resize
    RET C
    LD BC,4
    CALL vec_new
    RET C
    LD (MG32_B),HL
    LD (MG32_B+2),DE
    LD HL,MG32_N
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(MG32_B)
    LD DE,(MG32_B+2)
    CALL vec_resize
    RET C
    LD BC,4
    CALL vec_new
    RET C
    LD (MG32_RUNS),HL
    LD (MG32_RUNS+2),DE
    LD HL,0
    LD (MG32_I),HL
    LD (MG32_I+2),HL
merge32_copy_input:
    LD HL,MG32_I
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(MG32_ORIGINAL)
    LD DE,(MG32_ORIGINAL+2)
    CALL vec_read
    RET C
    LD HL,MG32_I
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(MG32_A)
    LD DE,(MG32_A+2)
    CALL vec_write
    RET C
    LD HL,MG32_I
    CALL call32_increment
    LD HL,MG32_I
    LD DE,MG32_N
    CALL merge32_unsigned
    JR C,merge32_copy_input
    LD HL,0
    LD (MG32_I),HL
    LD (MG32_I+2),HL
merge32_run_begin:
    LD HL,MG32_I
    LD DE,MG32_BEGIN
    LD BC,4
    LDIR
    LD HL,MG32_I
    LD DE,MG32_J
    LD BC,4
    LDIR
    LD HL,MG32_J
    CALL call32_increment
    LD HL,MG32_J
    LD DE,MG32_N
    CALL merge32_unsigned
    JP NC,merge32_run_single
    CALL merge32_pair
    RET C
    CP 2
    LD A,0
    JR NZ,merge32_sense_ready
    INC A
merge32_sense_ready:
    LD (MG32_SENSE),A
merge32_extend:
    LD HL,MG32_J
    LD DE,MG32_I
    LD BC,4
    LDIR
    LD HL,MG32_J
    CALL call32_increment
    LD HL,MG32_J
    LD DE,MG32_N
    CALL merge32_unsigned
    JR NC,merge32_run_end
    CALL merge32_pair
    RET C
    CP 2
    LD A,0
    JR NZ,merge32_extend_sense
    INC A
merge32_extend_sense:
    LD HL,MG32_SENSE
    CP (HL)
    JR Z,merge32_extend
merge32_run_end:
    LD HL,MG32_J
    LD DE,MG32_END
    LD BC,4
    LDIR
    LD A,(MG32_SENSE)
    OR A
    JR Z,merge32_run_record
    LD HL,MG32_BEGIN
    LD DE,MG32_I
    LD BC,4
    LDIR
    LD HL,MG32_J
    CALL merge32_decrement
merge32_reverse:
    LD HL,MG32_I
    LD DE,MG32_J
    CALL merge32_unsigned
    JR NC,merge32_run_record
    LD HL,MG32_I
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(MG32_A)
    LD DE,(MG32_A+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,MG32_LEFT
    LD BC,4
    LDIR
    LD HL,MG32_J
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(MG32_A)
    LD DE,(MG32_A+2)
    CALL vec_read
    RET C
    LD HL,MG32_I
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(MG32_A)
    LD DE,(MG32_A+2)
    CALL vec_write
    RET C
    LD HL,MG32_LEFT
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,MG32_J
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(MG32_A)
    LD DE,(MG32_A+2)
    CALL vec_write
    RET C
    LD HL,MG32_I
    CALL call32_increment
    LD HL,MG32_J
    CALL merge32_decrement
    JR merge32_reverse
merge32_run_single:
    LD HL,MG32_N
    LD DE,MG32_END
    LD BC,4
    LDIR
merge32_run_record:
    LD HL,MG32_END
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,(MG32_RUNS)
    LD DE,(MG32_RUNS+2)
    CALL vec_append
    RET C
    LD HL,MG32_END
    LD DE,MG32_I
    LD BC,4
    LDIR
    LD HL,MG32_I
    LD DE,MG32_N
    CALL merge32_unsigned
    JP C,merge32_run_begin
merge32_pass:
    LD HL,(MG32_RUNS)
    LD DE,(MG32_RUNS+2)
    CALL vec_length
    RET C
    LD (MG32_NR),HL
    LD (MG32_NR+2),DE
    LD A,D
    OR E
    JR NZ,merge32_pass_start
    LD BC,1
    OR A
    SBC HL,BC
    JP Z,merge32_publish
merge32_pass_start:
    LD HL,0
    LD (MG32_R),HL
    LD (MG32_R+2),HL
    LD HL,0
    LD (MG32_OUT_RUN),HL
    LD (MG32_OUT_RUN+2),HL
    LD HL,0
    LD (MG32_BEGIN),HL
    LD (MG32_BEGIN+2),HL
merge32_merge_begin:
    LD HL,MG32_R
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(MG32_RUNS)
    LD DE,(MG32_RUNS+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,MG32_MID
    LD BC,4
    LDIR
    LD HL,MG32_R
    CALL call32_increment
    LD HL,MG32_R
    LD DE,MG32_NR
    CALL merge32_unsigned
    JR NC,merge32_single_run
    LD HL,MG32_R
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(MG32_RUNS)
    LD DE,(MG32_RUNS+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,MG32_END
    LD BC,4
    LDIR
    LD HL,MG32_R
    CALL call32_increment
    JR merge32_merge_setup
merge32_single_run:
    LD HL,MG32_MID
    LD DE,MG32_END
    LD BC,4
    LDIR
merge32_merge_setup:
    LD HL,MG32_BEGIN
    LD DE,MG32_I
    LD BC,4
    LDIR
    LD HL,MG32_MID
    LD DE,MG32_J
    LD BC,4
    LDIR
    LD HL,MG32_BEGIN
    LD DE,MG32_K
    LD BC,4
    LDIR
merge32_merge_next:
    LD HL,MG32_I
    LD DE,MG32_MID
    CALL merge32_unsigned
    JR NC,merge32_take_right
    LD HL,MG32_J
    LD DE,MG32_END
    CALL merge32_unsigned
    JR NC,merge32_take_left
    CALL merge32_pair
    RET C
    CP 2
    JR Z,merge32_take_right
merge32_take_left:
    LD HL,MG32_I
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(MG32_A)
    LD DE,(MG32_A+2)
    CALL vec_read
    RET C
    LD HL,MG32_I
    CALL call32_increment
    JR merge32_put
merge32_take_right:
    LD HL,MG32_J
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(MG32_A)
    LD DE,(MG32_A+2)
    CALL vec_read
    RET C
    LD HL,MG32_J
    CALL call32_increment
merge32_put:
    LD HL,MG32_K
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(MG32_B)
    LD DE,(MG32_B+2)
    CALL vec_write
    RET C
    LD HL,MG32_K
    CALL call32_increment
    LD HL,MG32_K
    LD DE,MG32_END
    CALL merge32_unsigned
    JR C,merge32_merge_next
    LD HL,MG32_END
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,MG32_OUT_RUN
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(MG32_RUNS)
    LD DE,(MG32_RUNS+2)
    CALL vec_write
    RET C
    LD HL,MG32_OUT_RUN
    CALL call32_increment
    LD HL,MG32_END
    LD DE,MG32_BEGIN
    LD BC,4
    LDIR
    LD HL,MG32_R
    LD DE,MG32_NR
    CALL merge32_unsigned
    JP C,merge32_merge_begin
    LD HL,MG32_OUT_RUN
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(MG32_RUNS)
    LD DE,(MG32_RUNS+2)
    CALL vec_resize
    RET C
    LD HL,MG32_A
    LD DE,MG32_TMP
    LD BC,4
    LDIR
    LD HL,MG32_B
    LD DE,MG32_A
    LD BC,4
    LDIR
    LD HL,MG32_TMP
    LD DE,MG32_B
    LD BC,4
    LDIR
    JP merge32_pass
merge32_publish:
    LD HL,(LP32_FRAME+28)
    LD DE,(LP32_FRAME+28+2)
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    EX DE,HL
    LD HL,MG32_A
    LD BC,4
    LDIR
    LD HL,MG32_ORIGINAL
    LD DE,MG32_A
    LD BC,4
    LDIR
    XOR A
    RET

; Compare two borrowed IDs. Owned PV conversions use normal runtime roots.
merge32_pair:
    LD HL,MG32_I
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(MG32_A)
    LD DE,(MG32_A+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,MG32_LEFT
    LD BC,4
    LDIR
    LD HL,MG32_J
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(MG32_A)
    LD DE,(MG32_A+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,MG32_RIGHT
    LD BC,4
    LDIR
    LD A,(MG32_MODE)
    CP 3
    JR NC,merge32_string
    LD HL,(MG32_LEFT)
    LD DE,(MG32_LEFT+2)
    CALL scalar32_number
    RET C
    LD (MG32_IV),HL
    LD HL,(MG32_RIGHT)
    LD DE,(MG32_RIGHT+2)
    CALL scalar32_number
    RET C
    LD DE,(MG32_IV)
    LD A,D
    XOR H
    JP P,merge32_numeric_same_sign
    BIT 7,D
    LD A,1
    JR NZ,merge32_order
    INC A
    JR merge32_order
merge32_numeric_same_sign:
    EX DE,HL
    OR A
    SBC HL,DE
    LD A,1
    JR C,merge32_order
    LD A,H
    OR L
    LD A,0
    JR Z,merge32_order
    LD A,2
    JR merge32_order
merge32_string:
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
    LD HL,X32_EXTRA
    CALL sv32_clear_owner
    RET C
    LD HL,(MG32_LEFT)
    LD DE,(MG32_LEFT+2)
    CALL scalar32_string
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD HL,(MG32_RIGHT)
    LD DE,(MG32_RIGHT+2)
    CALL scalar32_string
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    CALL run32_string_order
    RET C
    LD (MG32_ORDER),A
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
    LD HL,X32_EXTRA
    CALL sv32_clear_owner
    RET C
    LD A,(MG32_ORDER)
merge32_order:
    OR A
    RET Z
    LD B,A
    LD A,(MG32_MODE)
    AND 1
    LD A,B
    JR NZ,merge32_order_done
    XOR 3
merge32_order_done:
    OR A
    RET
; Unsigned comparison of u32 at HL and DE. Carry means left < right.
merge32_unsigned:
    LD BC,3
    ADD HL,BC
    EX DE,HL
    ADD HL,BC
    EX DE,HL
    LD B,4
merge32_unsigned_byte:
    LD A,(DE)
    LD C,A
    LD A,(HL)
    CP C
    RET NZ
    DEC HL
    DEC DE
    DJNZ merge32_unsigned_byte
    RET
merge32_decrement:
    LD B,4
merge32_decrement_byte:
    LD A,(HL)
    DEC (HL)
    OR A
    RET NZ
    INC HL
    DJNZ merge32_decrement_byte
    RET
