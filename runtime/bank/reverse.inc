; pp_reverse: move list identities without changing their reference counts;
; scalar context joins the arguments and reverses whole encoded characters.
RV59_LEFT EQU 0xC100
RV59_RIGHT EQU 0xC104
RV59_A EQU 0xC108
RV59_B EQU 0xC10C
RV59_BYTE EQU 0xC110
semantic32_59_reverse:
    LD HL,1
    JR reverse59_sem_arg
semantic32_59_reverse_call:
    LD HL,2
reverse59_sem_arg:
    CALL semantic32_rhs
    RET C
    LD A,3
    CALL context32_sem
    RET C
    JR reverse59_sem
semantic32_59_reverse_empty:
    CALL semantic32_clear
    CALL semantic32_first_location
    RET C
    CALL semantic32_empty
    RET C
    LD A,3
    CALL context32_sem
    RET C
reverse59_sem:
    LD A,165
    CALL semantic32_setup
    CALL semantic32_append
    RET C
    JP semantic32_prepend_mark
reverse59_run:
    CALL run32_list_context
    RET C
    JP NZ,reverse59_list
    CALL run32_mark_top
    RET C
    CALL reverse59_count_empty
    JR NZ,reverse59_warn
    LD A,95
    CALL io47_output_global
    CALL NC,run32_push_borrowed
    RET C
reverse59_warn:
    CALL warning41_numeric_pair
    RET C
    OR A
    RET NZ
    CALL run32_mark_pop
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_JOIN_BEGIN
    LD BC,4
    LDIR
    LD HL,X32_LIST_BEGIN
    LD DE,X32_JOIN_ITEMS
    LD BC,4
    LDIR
    LD HL,X32_LIST_END
    LD DE,X32_JOIN_END
    LD BC,4
    LDIR
    XOR A
    LD (X32_JOIN_SEPARATOR),A
    CALL run32_join_start
    RET C
    CALL run32_pop_left
    RET C
    CALL unicode51_capture
    RET C
    CALL unicode51_bytes
    RET C
    OR A
    JR Z,reverse59_mode
    XOR A
    LD (U51_FLAGS),A
reverse59_mode:
    LD HL,(U51_RANGE+8)
    LD DE,(U51_RANGE+10)
    LD (U51_OUT),HL
    LD (U51_OUT+2),DE
    CALL buf_new
    RET C
    LD (U51_NEWBUF),HL
    LD (U51_NEWBUF+2),DE
reverse59_character:
    CALL unicode51_next
    JP C,unicode51_transform_failed
    OR A
    JP Z,upper59_finish
    LD A,(U50_LENGTH)
    LD E,A
    LD D,0
    LD HL,(U51_OUT)
    OR A
    SBC HL,DE
    LD (U51_OUT),HL
    LD HL,(U51_OUT+2)
    LD DE,0
    SBC HL,DE
    LD (U51_OUT+2),HL
    LD HL,U51_OUT
    LD DE,U51_LENGTH
    LD BC,4
    LDIR
    XOR A
    LD (RV59_BYTE),A
reverse59_byte:
    LD HL,U51_LENGTH
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(U51_NEWBUF)
    LD DE,(U51_NEWBUF+2)
    CALL buf_page
    JP C,unicode51_transform_failed
    CALL byte32_map
    PUSH HL
    LD A,(RV59_BYTE)
    LD E,A
    LD D,0
    LD HL,U51_STAGE
    ADD HL,DE
    LD A,(HL)
    POP HL
    LD (HL),A
    LD HL,U51_LENGTH
    CALL unicode51_increment
    JP C,unicode51_transform_failed
    LD A,(RV59_BYTE)
    INC A
    LD (RV59_BYTE),A
    LD B,A
    LD A,(U50_LENGTH)
    CP B
    JR NZ,reverse59_byte
    JR reverse59_character
reverse59_count_empty:
    LD HL,(X32_LIST_END)
    LD DE,(X32_LIST_BEGIN)
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,(X32_LIST_END+2)
    LD DE,(X32_LIST_BEGIN+2)
    SBC HL,DE
    LD A,H
    OR L
    OR B
    OR C
    RET
reverse59_list:
    CALL run32_mark_pop
    RET C
    CALL reverse59_count_empty
    RET Z
    LD HL,X32_LIST_BEGIN
    LD DE,RV59_LEFT
    LD BC,8
    LDIR
    CALL stack32_prepare
    RET C
reverse59_pair:
    LD HL,(RV59_RIGHT)
    LD DE,(RV59_RIGHT+2)
    CALL caller32_depth_decrement
    LD (RV59_RIGHT),HL
    LD (RV59_RIGHT+2),DE
    LD BC,(RV59_LEFT)
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    EX DE,HL
    LD DE,(RV59_LEFT+2)
    SBC HL,DE
    JR C,reverse59_list_done
    LD A,H
    OR L
    OR B
    OR C
    JR Z,reverse59_list_done
    LD HL,RV59_LEFT
    LD DE,ST32_INDEX
    LD BC,4
    LDIR
    CALL stack32_address
    RET C
    LD DE,RV59_A
    LD BC,4
    LDIR
    LD HL,RV59_RIGHT
    LD DE,ST32_INDEX
    LD BC,4
    LDIR
    CALL stack32_address
    RET C
    PUSH HL
    LD DE,RV59_B
    LD BC,4
    LDIR
    POP DE
    LD HL,RV59_A
    LD BC,4
    LDIR
    LD HL,RV59_LEFT
    LD DE,ST32_INDEX
    LD BC,4
    LDIR
    CALL stack32_address
    RET C
    EX DE,HL
    LD HL,RV59_B
    LD BC,4
    LDIR
    LD HL,RV59_LEFT
    CALL source32_increment
    RET C
    JR reverse59_pair
reverse59_list_done:
    XOR A
    RET
