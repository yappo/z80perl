; Shared byte builder. EXTRA owns the capacity PV, RESULT owns the old PV
; only during growth. All positions/capacities are u32. Format/argument PVs
; are retained by LEFT/RIGHT while mapped buffer views are borrowed.
FM32_FORMAT EQU 0xCF40
FM32_POS EQU 0xCF4C
FM32_ARG EQU 0xCF50
FM32_BEGIN EQU 0xCF54
FM32_END EQU 0xCF58
FM32_READ_RANGE EQU 0xCF5C
FM32_READ_POS EQU 0xCF68
FM32_CHAR EQU 0xCF6C
FM32_COUNT EQU 0xCF70
FM32_STAR EQU 0xCF74
FM32_SEEN EQU 0xCF75
FM32_DIGIT EQU 0xCF76
FM32_TEMP EQU 0xCF78
FM32_ITEM EQU 0xCF80
FM32_ITEM_POS EQU 0xCF8C
FM32_BYTE EQU 0xCF90
FM32_MODE EQU 0xCF91
FM32_OLD_BUFFER EQU 0xCF94
FM32_OLD_SIZE EQU 0xCF98

format32_args:
    CALL run32_mark_pop
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,FM32_BEGIN
    LD BC,4
    LDIR
    LD HL,X32_LIST_BEGIN
    LD DE,FM32_ARG
    LD BC,4
    LDIR
    LD HL,X32_LIST_END
    LD DE,FM32_END
    LD BC,4
    LDIR
    CALL format32_arg_end
    JP Z,run32_join_arguments
    CALL format32_arg
    RET C
    CALL scalar32_string
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
format32_template:
    CALL unicode51_require_bytes
    RET C
    CALL scalar32_capture
    RET C
    LD HL,S32_CACHE+8
    LD DE,FM32_FORMAT
    LD BC,12
    LDIR
    LD HL,0
    LD (FM32_POS),HL
    LD (FM32_POS+2),HL
    XOR A
    RET
format32_arg_end:
    LD HL,(FM32_ARG)
    LD DE,(FM32_END)
    OR A
    SBC HL,DE
    RET NZ
    LD HL,(FM32_ARG+2)
    LD DE,(FM32_END+2)
    SBC HL,DE
    RET
; Missing numeric/string arguments have undef value. No new owner.
format32_arg:
    CALL format32_arg_end
    JR Z,format32_missing
    LD HL,FM32_ARG
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,FM32_ARG
    CALL run32_inc_cell
    RET C
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    JP av32_get
format32_missing:
    LD HL,0
    LD DE,0
    XOR A
    RET
format32_item:
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    RET C
    CALL format32_arg
    RET C
    CALL scalar32_string
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
format32_item_range:
    CALL unicode51_require_bytes
    RET C
    CALL scalar32_capture
    RET C
    LD HL,S32_CACHE+8
    LD DE,FM32_ITEM
    LD BC,12
    LDIR
    LD HL,0
    LD (FM32_ITEM_POS),HL
    LD (FM32_ITEM_POS+2),HL
    XOR A
    RET
format32_init:
    LD HL,64
    LD (BY32_LENGTH),HL
    LD HL,0
    LD (BY32_LENGTH+2),HL
    LD (BY32_INDEX),HL
    LD (BY32_INDEX+2),HL
    JP byte32_allocate
format32_put:
    LD (FM32_BYTE),A
    CALL byte32_at_end
    JR NZ,format32_put_ready
    ; Grow geometrically, keeping the old owner until the copy is complete.
    LD HL,BY32_BUFFER
    LD DE,FM32_OLD_BUFFER
    LD BC,4
    LDIR
    LD HL,BY32_LENGTH
    LD DE,FM32_OLD_SIZE
    LD BC,4
    LDIR
    LD HL,BY32_LENGTH
    SLA (HL)
    INC HL
    RL (HL)
    INC HL
    RL (HL)
    INC HL
    RL (HL)
    JP C,buf_overflow
    LD HL,X32_EXTRA
    LD DE,X32_RESULT
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),HL
    CALL byte32_allocate
    RET C
    LD HL,FM32_OLD_BUFFER
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,BY32_BUFFER
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_SRC_POS),HL
    LD (BF_SRC_POS+2),HL
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    LD HL,FM32_OLD_SIZE
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL buf_copy
    RET C
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
format32_put_ready:
    LD A,(FM32_BYTE)
    CALL byte32_put
    RET C
    LD HL,BY32_INDEX
    JP run32_inc_cell
format32_finish_pv:
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    CALL sv32_view
    RET C
    LD DE,16
    ADD HL,DE
    EX DE,HL
    LD HL,BY32_INDEX
    LD BC,4
    LDIR
    XOR A
    RET
format32_done:
    CALL format32_finish_pv
    RET C
    LD HL,FM32_BEGIN
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
    JP byte32_output
; Read at DE(u32 index), HL(range12). Carry only reports allocation/address
; errors. FM32_SEEN=0 at end; a NUL byte is not an end marker.
format32_read:
    PUSH DE
    LD DE,FM32_READ_RANGE
    LD BC,12
    LDIR
    POP HL
    LD DE,FM32_READ_POS
    LD BC,4
    LDIR
    LD HL,(FM32_READ_POS)
    LD DE,(FM32_READ_RANGE+8)
    OR A
    SBC HL,DE
    LD HL,(FM32_READ_POS+2)
    LD DE,(FM32_READ_RANGE+10)
    SBC HL,DE
    LD A,0
    LD (FM32_SEEN),A
    RET NC
    LD A,1
    LD (FM32_SEEN),A
    LD HL,(FM32_READ_POS)
    LD DE,(FM32_READ_RANGE+4)
    ADD HL,DE
    LD (BF_POS),HL
    LD HL,(FM32_READ_POS+2)
    LD DE,(FM32_READ_RANGE+6)
    ADC HL,DE
    LD (BF_POS+2),HL
    LD HL,(FM32_READ_RANGE)
    LD DE,(FM32_READ_RANGE+2)
    CALL buf_page
    RET C
    CALL byte32_map
    LD A,(HL)
    OR A
    RET
format32_peek:
    LD HL,FM32_FORMAT
    LD DE,FM32_POS
    CALL format32_read
    LD (FM32_CHAR),A
    RET
format32_take:
    CALL format32_peek
    RET C
    PUSH AF
    LD HL,FM32_POS
    CALL run32_inc_cell
    POP BC
    RET C
    LD A,B
    OR A
    RET
format32_item_get:
    LD HL,FM32_ITEM
    LD DE,FM32_ITEM_POS
    CALL format32_read
    RET C
    PUSH AF
    LD HL,FM32_ITEM_POS
    CALL run32_inc_cell
    POP BC
    RET C
    LD A,B
    OR A
    RET
; Decimal u32 count, or *. Leaves the first non-count byte unconsumed.
; Empty means 1. Leading zero is an explicit zero count.
format32_count:
    XOR A
    LD (FM32_STAR),A
    LD (FM32_DIGIT),A
    LD HL,0
    LD (FM32_COUNT),HL
    LD (FM32_COUNT+2),HL
format32_count_loop:
    CALL format32_peek
    RET C
    CP 42
    JR Z,format32_count_star
    SUB 48
    CP 10
    JR NC,format32_count_end
    LD (FM32_DIGIT),A
    ; x10 = x8 + x2. Check every carry into bit32.
    LD HL,FM32_COUNT
    LD DE,FM32_TEMP
    LD BC,4
    LDIR
    LD B,3
format32_count_shift:
    LD HL,FM32_COUNT
    SLA (HL)
    INC HL
    RL (HL)
    INC HL
    RL (HL)
    INC HL
    RL (HL)
    JP C,buf_overflow
    DJNZ format32_count_shift
    LD B,2
format32_count_add:
    LD HL,(FM32_COUNT)
    LD DE,(FM32_TEMP)
    ADD HL,DE
    LD (FM32_COUNT),HL
    LD HL,(FM32_COUNT+2)
    LD DE,(FM32_TEMP+2)
    ADC HL,DE
    JP C,buf_overflow
    LD (FM32_COUNT+2),HL
    DJNZ format32_count_add
    LD A,(FM32_DIGIT)
    LD E,A
    LD D,0
    LD HL,(FM32_COUNT)
    ADD HL,DE
    LD (FM32_COUNT),HL
    LD HL,(FM32_COUNT+2)
    LD DE,0
    ADC HL,DE
    JP C,buf_overflow
    LD (FM32_COUNT+2),HL
    LD A,1
    LD (FM32_STAR),A
    LD HL,FM32_POS
    CALL run32_inc_cell
    RET C
    JR format32_count_loop
format32_count_star:
    LD A,(FM32_STAR)
    OR A
    JP NZ,byte32_unsupported
    LD A,2
    LD (FM32_STAR),A
    LD HL,FM32_POS
    JP run32_inc_cell
format32_count_end:
    LD A,(FM32_STAR)
    OR A
    RET NZ
    LD HL,1
    LD (FM32_COUNT),HL
    XOR A
    RET
; Decrement a u32 counter at HL. Z if initially empty; otherwise NZ.
format32_dec:
    LD A,(HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    DEC HL
    DEC HL
    DEC HL
    RET Z
format32_dec_byte:
    DEC (HL)
    LD A,(HL)
    CP 255
    JR NZ,format32_dec_done
    INC HL
    JR format32_dec_byte
format32_dec_done:
    LD A,1
    OR A
    RET
