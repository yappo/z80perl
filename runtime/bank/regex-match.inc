; Ordered backtracking over the Z80-compiled node vector. The arena stores
; immutable continuations, capture updates and alternatives. An alternative
; restores three indices and a byte position, not copies of the subject or
; all captures. Failed suffix allocations are trimmed with the alternative.
; Input DE:HL=borrowed program, BC=pointer to borrowed subject SV ID.
; Output DE:HL=owned width8 vector of start/end pairs (including group0),
; or zero for no match. Unmatched captures have FFFFFFFF positions.
RM36_ARENA EQU 0xC080
RM36_HEAD EQU 0xC084
RM36_ALT EQU 0xC088
RM36_CAP EQU 0xC08C
RM36_START EQU 0xC090
RM36_CURRENT EQU 0xC094
RM36_COUNT EQU 0xC098
RM36_LAST EQU 0xC09C
RM36_RESULT EQU 0xC0A0
RM36_SAVED EQU 0xC0A4
RM36_TMP EQU 0xC0A8
RM36_GROUP EQU 0xC0AC
RM36_TASK EQU 0xC0C0
RM36_NODE EQU 0xC100
RM36_FRAME EQU 0xC120
RM36_BYTE EQU 0xC140
RM36_MODE EQU 0xC141
RM36_WORD EQU 0xC142
; External parameters are copied before any callback can run. The local
; copy belongs to this matcher invocation and survives alternative retries.
R37_FROM EQU 0xEEB0
R37_GPOS EQU 0xEEB4
R37_SKIP EQU 0xEEB8
RM37_FROM EQU 0xC150
RM37_GPOS EQU 0xC154
RM37_SKIP EQU 0xC158
regex36_match:
    PUSH HL
    PUSH DE
    LD HL,0
    LD (R37_FROM),HL
    LD (R37_FROM+2),HL
    LD (R37_GPOS),HL
    LD (R37_GPOS+2),HL
    XOR A
    LD (R37_SKIP),A
    POP DE
    POP HL
regex37_match:
    PUSH IX
    PUSH IY
    PUSH DE
    PUSH HL
    LD A,(BC)
    LD L,A
    INC BC
    LD A,(BC)
    LD H,A
    INC BC
    LD A,(BC)
    LD E,A
    INC BC
    LD A,(BC)
    LD D,A
    PUSH DE
    PUSH HL
    CALL exec32_mapping
    PUSH HL
    CALL mm_page_alloc
    JP C,match36_no_page
    LD (R36_ACTIVE_PAGE),HL
    LD A,2
    LD (R36_ACTIVE_MODE),A
    PUSH HL
    CALL exec32_map
    LD HL,0xC000
    LD DE,0xC001
    LD BC,0x15F
    LD (HL),0
    LDIR
    LD HL,R37_FROM
    LD DE,RM37_FROM
    LD BC,9
    LDIR
    LD HL,R37_FROM
    LD DE,RM36_START
    LD BC,4
    LDIR
    POP HL
    LD (R36_PAGE),HL
    LD HL,2
    ADD HL,SP
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    EX DE,HL
    LD D,B
    LD E,C
    CALL unicode51_capture
    JP C,match36_done
    LD A,(U51_FLAGS)
    LD (R52_UTF8),A
    LD (R52_UNICODE),A
    LD HL,U51_RANGE
    LD DE,R36_SOURCE
    LD BC,12
    LDIR
    LD HL,6
    ADD HL,SP
    LD DE,R36_PROGRAM
    LD BC,4
    LDIR
    LD HL,0
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),HL
    LD HL,(R36_PROGRAM)
    LD DE,(R36_PROGRAM+2)
    CALL vec_get
    JP C,match36_done
    INC HL
    LD A,(HL)
    AND 32
    LD B,A
    LD A,(R52_UNICODE)
    OR B
    LD (R52_UNICODE),A
    LD DE,3
    ADD HL,DE
    LD DE,R36_ROOT
    LD BC,8
    LDIR
    LD BC,32
    CALL vec_new
    JP C,match36_done
    LD (RM36_ARENA),HL
    LD (RM36_ARENA+2),DE
    CALL match36_first
    JP C,match36_done
match36_attempt:
    LD HL,(R36_SOURCE+8)
    LD DE,(RM36_START)
    OR A
    SBC HL,DE
    LD HL,(R36_SOURCE+10)
    LD DE,(RM36_START+2)
    SBC HL,DE
    JP C,match36_done_ok
    CALL match36_find_candidate
    JP C,match36_done
    OR A
    JP Z,match36_done_ok
    LD HL,1
    LD (VC_COUNT),HL
    LD HL,0
    LD (VC_COUNT+2),HL
    LD (RM36_HEAD),HL
    LD (RM36_HEAD+2),HL
    LD (RM36_ALT),HL
    LD (RM36_ALT+2),HL
    LD (RM36_CAP),HL
    LD (RM36_CAP+2),HL
    LD HL,(RM36_ARENA)
    LD DE,(RM36_ARENA+2)
    CALL vec_resize
    JP C,match36_done
    LD HL,RM36_START
    LD DE,R36_POS
    LD BC,4
    LDIR
    LD HL,(R36_ROOT)
    LD DE,(R36_ROOT+2)
    CALL match36_push_node
    JP C,match36_done
match36_loop:
    LD HL,(RM36_HEAD)
    LD DE,(RM36_HEAD+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,match36_matched
    CALL match36_arena_get
    JP C,match36_done
    LD DE,RM36_TASK
    LD BC,32
    LDIR
    LD HL,RM36_TASK+8
    LD DE,RM36_HEAD
    LD BC,4
    LDIR
    LD A,(RM36_TASK)
    CP 2
    JP Z,match36_capture_end
    LD HL,(RM36_TASK+4)
    LD DE,(RM36_TASK+6)
    CALL match36_node_get
    JP C,match36_done
    LD DE,RM36_NODE
    LD BC,32
    LDIR
    LD A,(RM36_NODE)
    CP 11
    JP Z,match36_concat
    CP 12
    JP Z,match36_choice
    CP 13
    JP Z,match36_repeat
    CP 14
    JP Z,match36_capture
    CALL match36_atom
    JP C,match36_done
    OR A
    JP NZ,match36_loop
match36_fail:
    LD HL,(RM36_ALT)
    LD DE,(RM36_ALT+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,match36_next_start
    LD (RM36_CURRENT),HL
    LD (RM36_CURRENT+2),DE
    CALL match36_arena_get
    JP C,match36_done
    LD DE,4
    ADD HL,DE
    LD DE,RM36_HEAD
    LD BC,4
    LDIR
    LD DE,R36_POS
    LD BC,4
    LDIR
    LD DE,RM36_CAP
    LD BC,4
    LDIR
    LD DE,RM36_ALT
    LD BC,4
    LDIR
    LD HL,RM36_CURRENT
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(RM36_ARENA)
    LD DE,(RM36_ARENA+2)
    CALL vec_resize
    JP C,match36_done
    JP match36_loop
match36_next_start:
    LD HL,(RM36_START)
    LD DE,(R36_SOURCE+8)
    OR A
    SBC HL,DE
    LD HL,(RM36_START+2)
    LD DE,(R36_SOURCE+10)
    SBC HL,DE
    JP NC,match36_done_ok
    CALL regex52_next_start
    JP C,match36_done
    JP match36_attempt
match36_node_get:
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(R36_PROGRAM)
    LD DE,(R36_PROGRAM+2)
    JP vec_get
match36_arena_get:
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(RM36_ARENA)
    LD DE,(RM36_ARENA+2)
    JP vec_get
match36_clear:
    LD HL,RM36_FRAME
    LD DE,RM36_FRAME+1
    LD BC,31
    LD (HL),0
    LDIR
    RET
match36_append:
    LD HL,RM36_FRAME
    LD DE,VC_ITEM
    LD BC,32
    LDIR
    LD HL,(RM36_ARENA)
    LD DE,(RM36_ARENA+2)
    CALL vec_append
    RET C
    LD HL,(VC_INDEX)
    LD DE,(VC_INDEX+2)
    XOR A
    RET
; Add ordinary node to current continuation. Node0 is empty.
match36_push_node:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    PUSH DE
    PUSH HL
    CALL match36_clear
    POP HL
    POP DE
    LD (RM36_FRAME+4),HL
    LD (RM36_FRAME+6),DE
    LD HL,RM36_HEAD
    LD DE,RM36_FRAME+8
    LD BC,4
    LDIR
    CALL match36_append
    RET C
match36_set_head:
    LD (RM36_HEAD),HL
    LD (RM36_HEAD+2),DE
    XOR A
    RET
; Save a complete alternative using RM36_SAVED as its continuation.
match36_save_alt:
    CALL match36_clear
    LD HL,RM36_SAVED
    LD DE,RM36_FRAME+4
    LD BC,4
    LDIR
    LD HL,R36_POS
    LD BC,4
    LDIR
    LD HL,RM36_CAP
    LD BC,4
    LDIR
    LD HL,RM36_ALT
    LD BC,4
    LDIR
    CALL match36_append
    RET C
    LD (RM36_ALT),HL
    LD (RM36_ALT+2),DE
    RET
match36_concat:
    LD HL,(RM36_NODE+8)
    LD DE,(RM36_NODE+10)
    CALL match36_push_node
    JP C,match36_done
    LD HL,(RM36_NODE+4)
    LD DE,(RM36_NODE+6)
    CALL match36_push_node
    JP C,match36_done
    JP match36_loop
match36_choice:
    LD HL,RM36_HEAD
    LD DE,RM36_TMP
    LD BC,4
    LDIR
    LD HL,(RM36_NODE+8)
    LD DE,(RM36_NODE+10)
    CALL match36_push_node
    JP C,match36_done
    LD HL,RM36_HEAD
    LD DE,RM36_SAVED
    LD BC,4
    LDIR
    CALL match36_save_alt
    JP C,match36_done
    LD HL,RM36_TMP
    LD DE,RM36_HEAD
    LD BC,4
    LDIR
    LD HL,(RM36_NODE+4)
    LD DE,(RM36_NODE+6)
    CALL match36_push_node
    JP C,match36_done
    JP match36_loop
match36_repeat:
    ; A normal repeat entry starts at count0; reentries keep count/lastpos.
    LD HL,RM36_TASK+12
    LD DE,RM36_COUNT
    LD BC,8
    LDIR
    LD HL,(RM36_COUNT)
    LD DE,(RM36_NODE+16)
    OR A
    SBC HL,DE
    LD HL,(RM36_COUNT+2)
    LD DE,(RM36_NODE+18)
    SBC HL,DE
    JP NC,match36_loop
    LD HL,(RM36_COUNT)
    LD DE,(RM36_NODE+12)
    OR A
    SBC HL,DE
    LD HL,(RM36_COUNT+2)
    LD DE,(RM36_NODE+14)
    SBC HL,DE
    LD A,0
    RLA
    LD (RM36_MODE),A
    OR A
    JR NZ,match36_repeat_body
    LD HL,(RM36_COUNT)
    LD DE,(RM36_COUNT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,match36_repeat_body
    LD HL,(RM36_LAST)
    LD DE,(R36_POS)
    OR A
    SBC HL,DE
    JR NZ,match36_repeat_body
    LD HL,(RM36_LAST+2)
    LD DE,(R36_POS+2)
    SBC HL,DE
    JP Z,match36_loop
match36_repeat_body:
    LD HL,RM36_HEAD
    LD DE,RM36_TMP
    LD BC,4
    LDIR
    CALL match36_clear
    LD A,1
    LD (RM36_FRAME),A
    LD HL,RM36_TASK+4
    LD DE,RM36_FRAME+4
    LD BC,8
    LDIR
    LD HL,RM36_COUNT
    CALL run32_inc_cell
    JP C,match36_done
    LD HL,RM36_COUNT
    LD DE,RM36_FRAME+12
    LD BC,4
    LDIR
    LD HL,R36_POS
    LD BC,4
    LDIR
    CALL match36_append
    JP C,match36_done
    CALL match36_set_head
    LD HL,(RM36_NODE+4)
    LD DE,(RM36_NODE+6)
    CALL match36_push_node
    JP C,match36_done
    LD A,(RM36_MODE)
    OR A
    JP NZ,match36_loop
    LD A,(RM36_NODE+1)
    AND 16
    JR NZ,match36_repeat_lazy
    LD HL,RM36_TMP
    LD DE,RM36_SAVED
    LD BC,4
    LDIR
    CALL match36_save_alt
    JP C,match36_done
    JP match36_loop
match36_repeat_lazy:
    LD HL,RM36_HEAD
    LD DE,RM36_SAVED
    LD BC,4
    LDIR
    CALL match36_save_alt
    JP C,match36_done
    LD HL,RM36_TMP
    LD DE,RM36_HEAD
    LD BC,4
    LDIR
    JP match36_loop
match36_capture:
    CALL match36_clear
    LD A,1
    LD (RM36_FRAME),A
    LD HL,RM36_NODE+20
    LD DE,RM36_FRAME+4
    LD BC,4
    LDIR
    LD HL,R36_POS
    LD BC,4
    LDIR
    LD HL,RM36_CAP
    LD DE,RM36_FRAME+16
    LD BC,4
    LDIR
    CALL match36_append
    JP C,match36_done
    LD (RM36_CAP),HL
    LD (RM36_CAP+2),DE
    CALL match36_clear
    LD A,2
    LD (RM36_FRAME),A
    LD HL,RM36_HEAD
    LD DE,RM36_FRAME+8
    LD BC,4
    LDIR
    LD HL,RM36_NODE+20
    LD DE,RM36_FRAME+20
    LD BC,4
    LDIR
    CALL match36_append
    JP C,match36_done
    CALL match36_set_head
    LD HL,(RM36_NODE+4)
    LD DE,(RM36_NODE+6)
    CALL match36_push_node
    JP C,match36_done
    JP match36_loop
match36_capture_end:
    LD HL,(RM36_CAP)
    LD DE,(RM36_CAP+2)
match36_find_start:
    CALL match36_arena_get
    JP C,match36_done
    LD DE,RM36_FRAME
    LD BC,32
    LDIR
    LD HL,(RM36_FRAME+4)
    LD DE,(RM36_TASK+20)
    OR A
    SBC HL,DE
    JR NZ,match36_find_older
    LD HL,(RM36_FRAME+6)
    LD DE,(RM36_TASK+22)
    SBC HL,DE
    JR NZ,match36_find_older
    LD A,(RM36_FRAME)
    CP 1
    JR Z,match36_found_start
match36_find_older:
    LD HL,(RM36_FRAME+16)
    LD DE,(RM36_FRAME+18)
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,match36_find_start
    LD A,MM_E_CORRUPT
    SCF
    JP match36_done
match36_found_start:
    LD A,2
    LD (RM36_FRAME),A
    LD HL,R36_POS
    LD DE,RM36_FRAME+12
    LD BC,4
    LDIR
    LD HL,RM36_CAP
    LD BC,4
    LDIR
    CALL match36_append
    JP C,match36_done
    LD (RM36_CAP),HL
    LD (RM36_CAP+2),DE
    JP match36_loop
match36_matched:
    LD A,(RM37_SKIP)
    OR A
    JR Z,match37_accept
    LD HL,(R36_POS)
    LD DE,(RM37_FROM)
    OR A
    SBC HL,DE
    JR NZ,match37_accept
    LD HL,(R36_POS+2)
    LD DE,(RM37_FROM+2)
    SBC HL,DE
    JP Z,match36_fail
match37_accept:
    LD BC,8
    CALL vec_new
    JP C,match36_done
    LD (RM36_RESULT),HL
    LD (RM36_RESULT+2),DE
    LD HL,R36_CAPTURES
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,VC_COUNT
    CALL run32_inc_cell
    JP C,match36_done
    LD HL,(RM36_RESULT)
    LD DE,(RM36_RESULT+2)
    CALL vec_resize
    JP C,match36_done
    LD HL,VC_CACHE+8
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    LD HL,(VC_COUNT)
    LD DE,(VC_COUNT+2)
    LD B,3
match36_capture_bytes:
    ADD HL,HL
    RL E
    RL D
    JP C,match36_overflow
    DJNZ match36_capture_bytes
    LD (BF_COUNT),HL
    LD (BF_COUNT+2),DE
    LD A,255
    LD (BF_FILL),A
    CALL buf_fill
    JP C,match36_done
    LD HL,RM36_START
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,R36_POS
    LD BC,4
    LDIR
    LD HL,0
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),HL
    LD HL,(RM36_RESULT)
    LD DE,(RM36_RESULT+2)
    CALL vec_write
    JP C,match36_done
    LD HL,(RM36_CAP)
    LD DE,(RM36_CAP+2)
match36_capture_output:
    LD A,H
    OR L
    OR D
    OR E
    JP Z,match36_done_ok
    CALL match36_arena_get
    JP C,match36_done
    LD DE,RM36_FRAME
    LD BC,32
    LDIR
    LD A,(RM36_FRAME)
    CP 2
    JR NZ,match36_capture_output_next
    LD HL,RM36_FRAME+4
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(RM36_RESULT)
    LD DE,(RM36_RESULT+2)
    CALL vec_get
    JP C,match36_done
    LD A,(HL)
    INC HL
    AND (HL)
    INC HL
    AND (HL)
    INC HL
    AND (HL)
    INC A
    JR NZ,match36_capture_output_next
    LD HL,RM36_FRAME+8
    LD DE,VC_ITEM
    LD BC,8
    LDIR
    LD HL,(RM36_RESULT)
    LD DE,(RM36_RESULT+2)
    CALL vec_write
    JP C,match36_done
match36_capture_output_next:
    LD HL,(RM36_FRAME+16)
    LD DE,(RM36_FRAME+18)
    JR match36_capture_output
match36_overflow:
    LD A,MM_E_OVERFLOW
    SCF
    JR match36_done
match36_done_ok:
    XOR A
match36_done:
    LD (R36_ERROR),A
    JR NC,match36_keep_result
    LD HL,(RM36_RESULT)
    LD DE,(RM36_RESULT+2)
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,vec_delete
    LD HL,0
    LD (RM36_RESULT),HL
    LD (RM36_RESULT+2),HL
match36_keep_result:
    LD HL,(RM36_ARENA)
    LD DE,(RM36_ARENA+2)
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,vec_delete
    LD HL,(RM36_RESULT)
    LD DE,(RM36_RESULT+2)
    PUSH DE
    PUSH HL
    LD A,(R36_ERROR)
    PUSH AF
    LD HL,(R36_PAGE)
    CALL mm_page_free
    LD HL,0
    LD (R36_ACTIVE_PAGE),HL
    POP AF
    POP BC
    POP DE
    POP HL
    PUSH DE
    PUSH BC
    PUSH AF
    CALL exec32_map
    POP AF
    POP HL
    POP DE
    POP BC
    POP BC
    POP BC
    POP BC
    POP IY
    POP IX
    OR A
    RET Z
    SCF
    RET
match36_no_page:
    POP BC
    POP BC
    POP BC
    POP HL
    POP DE
    POP IY
    POP IX
    SCF
    RET
; Read subject byte; SEEN distinguishes end from an embedded NUL.
match36_peek:
    JP regex36_raw
match37_gpos:
    LD HL,(R36_POS)
    LD DE,(RM37_GPOS)
    OR A
    SBC HL,DE
    JP NZ,match36_false
    LD HL,(R36_POS+2)
    LD DE,(RM37_GPOS+2)
    SBC HL,DE
    JP NZ,match36_false
    JP match36_true
match36_atom:
    LD A,(RM36_NODE)
    CP 21
    JP Z,match59_reference
    CP 19
    JP Z,match37_gpos
    CP 4
    JP Z,match36_bol
    CP 5
    JP Z,match36_eol
    CP 6
    JP Z,match36_bos
    CP 7
    JP Z,match36_eos
    CP 8
    JP Z,match36_final_newline
    CP 9
    JP Z,match36_boundary
    CP 10
    JP Z,match36_boundary
    CALL match36_peek
    RET C
    LD (RM36_BYTE),A
    LD A,(R36_SEEN)
    OR A
    RET Z
    LD A,(RM36_NODE)
    CP 3
    JR Z,match36_class
    LD A,(RM36_NODE+1)
    AND 1
    JR Z,regex52_atom_plain
    LD A,(RM36_NODE)
    CP 1
    JP Z,regex52_fold_literal
    CP 20
    JP Z,regex52_fold_literal
regex52_atom_plain:
    CALL match36_character
    RET C
    OR A
    RET Z
match36_consume:
    CALL regex36_take
    RET C
match36_true:
    LD A,1
    OR A
    RET
match36_false:
    XOR A
    RET
; byte membership of literal / dot / predicate / range.
match36_character:
    JP regex52_character
match36_character_byte:
    LD A,(RM36_NODE)
    CP 2
    JR Z,match36_dot
    CP 16
    JP Z,match36_predicate
    CP 18
    JR Z,match36_range
    LD A,(RM36_NODE+2)
    LD B,A
    LD A,(RM36_BYTE)
    CP B
    JR Z,match36_true
    LD A,(RM36_NODE+1)
    AND 1
    RET Z
    LD A,B
    CALL match36_lower
    LD B,A
    LD A,(RM36_BYTE)
    CALL match36_lower
    CP B
    JR Z,match36_true
    JR match36_false
match36_dot:
    LD A,(RM36_NODE+1)
    AND 4
    JR NZ,match36_true
    LD A,(RM36_BYTE)
    CP 10
    JR Z,match36_false
    JR match36_true
match36_lower:
    CP 65
    RET C
    CP 91
    RET NC
    ADD A,32
    RET
match36_range:
    LD A,(RM36_BYTE)
    CALL match36_in_range
    JR NZ,match36_true
    LD A,(RM36_NODE+1)
    AND 1
    RET Z
    LD A,(RM36_BYTE)
    CP 65
    JR C,match36_false
    CP 91
    JR C,match36_range_lower
    CP 97
    JR C,match36_false
    CP 123
    JR NC,match36_false
    SUB 32
    JR match36_range_again
match36_range_lower:
    ADD A,32
match36_range_again:
    CALL match36_in_range
    JR NZ,match36_true
    JR match36_false
match36_in_range:
    LD B,A
    LD A,(RM36_NODE+2)
    CP B
    JR Z,match36_range_high
    JR NC,match36_false
match36_range_high:
    LD A,(RM36_NODE+3)
    CP B
    JR C,match36_false
    JP match36_true
match36_predicate:
    CALL regex52_predicate
    JR NZ,match36_predicate_invert
    LD A,(R52_UNICODE)
    OR A
    JP NZ,match36_predicate_no
    LD A,(RM36_NODE+2)
    OR 32
    CP 100
    JR Z,match36_digit
    CP 115
    JR Z,match36_space
    LD A,(RM36_BYTE)
    CALL match36_word
    JR match36_predicate_invert
match36_digit:
    LD A,(RM36_BYTE)
    CP 48
    JR C,match36_predicate_no
    CP 58
    JR NC,match36_predicate_no
    JR match36_predicate_yes
match36_space:
    LD A,(RM36_BYTE)
    CP 32
    JR Z,match36_predicate_yes
    CP 9
    JR C,match36_predicate_no
    CP 14
    JR NC,match36_predicate_no
match36_predicate_yes:
    LD A,1
    JR match36_predicate_invert
match36_predicate_no:
    XOR A
match36_predicate_invert:
    LD B,A
    LD A,(RM36_NODE+2)
    AND 32
    LD A,B
    RET NZ
    XOR 1
    RET
match36_word:
    LD A,(R52_UNICODE)
    OR A
    JP NZ,regex52_word
    LD A,(R52_WIDE)
    OR A
    JR NZ,match36_word_no
    LD A,(R52_VALUE)
    CALL lexer32_is_word
    LD A,0
    ADC A,0
    OR A
    RET
match36_word_no:
    XOR A
    RET
match36_class:
    LD A,(RM36_NODE+2)
    LD (RM36_MODE),A
    LD HL,(RM36_NODE+4)
    LD DE,(RM36_NODE+6)
match36_class_loop:
    LD A,H
    OR L
    OR D
    OR E
    JR Z,match36_class_absent
    CALL match36_node_get
    RET C
    LD DE,RM36_NODE
    LD BC,32
    LDIR
    CALL match36_character
    RET C
    OR A
    JR NZ,match36_class_found
    LD HL,(RM36_NODE+8)
    LD DE,(RM36_NODE+10)
    JR match36_class_loop
match36_class_absent:
    LD A,(RM36_MODE)
    OR A
    JP NZ,match36_consume
    RET
match36_class_found:
    LD A,(RM36_MODE)
    OR A
    JP Z,match36_consume
    JP match36_false
match36_bos:
    LD HL,(R36_POS)
    LD DE,(R36_POS+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,match36_true
    JP match36_false
match36_eos:
    LD HL,(R36_POS)
    LD DE,(R36_SOURCE+8)
    OR A
    SBC HL,DE
    JR NZ,match36_false
    LD HL,(R36_POS+2)
    LD DE,(R36_SOURCE+10)
    SBC HL,DE
    JP Z,match36_true
    JP match36_false
match36_bol:
    CALL match36_bos
    OR A
    RET NZ
    LD A,(RM36_NODE+1)
    AND 2
    RET Z
    CALL match36_eos
    OR A
    JP NZ,match36_false
    CALL match36_previous
    RET C
    CP 10
    JP Z,match36_true
    JP match36_false
match36_eol:
    CALL match36_eos
    OR A
    RET NZ
    LD A,(RM36_NODE+1)
    AND 2
    JR Z,match36_final_newline
    CALL match36_peek
    RET C
    CP 10
    JP Z,match36_true
    JP match36_false
match36_final_newline:
    CALL match36_eos
    OR A
    RET NZ
    CALL match36_peek
    RET C
    CP 10
    JP NZ,match36_false
    CALL regex36_take
    RET C
    CALL match36_eos
    PUSH AF
    CALL match36_decrement
    POP AF
    RET
match36_previous:
    CALL match36_decrement
    CALL match36_peek
    PUSH AF
    CALL regex36_take
    POP AF
    RET
match36_decrement:
    JP regex52_decrement
match36_decrement_byte:
    LD HL,(R36_POS)
    LD A,H
    OR L
    JR NZ,match36_dec_low
    LD HL,(R36_POS+2)
    DEC HL
    LD (R36_POS+2),HL
    LD HL,0
match36_dec_low:
    DEC HL
    LD (R36_POS),HL
    RET
match36_boundary:
    CALL match36_bos
    OR A
    JR NZ,match36_boundary_first
    CALL match36_previous
    RET C
    CALL match36_word
    JR match36_boundary_left
match36_boundary_first:
    XOR A
match36_boundary_left:
    LD (RM36_WORD),A
    CALL match36_peek
    RET C
    CALL match36_word
    LD B,A
    LD A,(RM36_WORD)
    XOR B
    LD B,A
    LD A,(RM36_NODE)
    CP 10
    LD A,B
    JR Z,match36_boundary_inverse
    OR A
    RET
match36_boundary_inverse:
    XOR 1
    RET

; A mandatory initial literal can reject candidate starts without allocating
; continuations. Alternatives and nullable prefixes retain the general path.
; Search a mapped source chunk with CPIR (or ASCII folding for /i). No
; candidate is skipped unless it cannot satisfy the first consuming atom.
RM36_FIRST EQU 0xC145
RM36_FIRST_CHAR EQU 0xC146
RM36_FIRST_FLAGS EQU 0xC147
RM36_SCAN_BASE EQU 0xC148
RM36_SCAN_LENGTH EQU 0xC14A
RM36_SCAN_REMAIN EQU 0xC14C
match36_first:
    LD HL,(R36_ROOT)
    LD DE,(R36_ROOT+2)
match36_first_next:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL match36_node_get
    RET C
    LD DE,RM36_NODE
    LD BC,32
    LDIR
    LD A,(RM36_NODE)
    CP 1
    JR Z,match36_first_literal
    CP 11
    JR Z,match36_first_left
    CP 14
    JR Z,match36_first_left
    CP 13
    JR NZ,match36_first_unknown
    LD HL,(RM36_NODE+12)
    LD DE,(RM36_NODE+14)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
match36_first_left:
    LD HL,(RM36_NODE+4)
    LD DE,(RM36_NODE+6)
    JR match36_first_next
match36_first_literal:
    LD A,(R52_UNICODE)
    OR A
    JR Z,regex52_first_byte
    LD A,(RM36_NODE+1)
    AND 1
    JR NZ,match36_first_unknown
regex52_first_byte:
    LD A,(R52_UTF8)
    OR A
    JR NZ,match36_first_unknown
    LD A,1
    LD (RM36_FIRST),A
    LD A,(RM36_NODE+1)
    LD (RM36_FIRST_FLAGS),A
    LD A,(RM36_NODE+2)
    LD (RM36_FIRST_CHAR),A
match36_first_unknown:
    XOR A
    RET
match36_find_candidate:
    LD A,(RM36_FIRST)
    OR A
    JP Z,match36_true
match36_scan_chunk:
    LD HL,(R36_SOURCE+8)
    LD DE,(RM36_START)
    OR A
    SBC HL,DE
    LD (RM36_SCAN_REMAIN),HL
    LD B,H
    LD C,L
    LD HL,(R36_SOURCE+10)
    LD DE,(RM36_START+2)
    SBC HL,DE
    RET C
    LD (RM36_SCAN_REMAIN+2),HL
    LD A,H
    OR L
    OR B
    OR C
    RET Z
    LD HL,(R36_SOURCE+4)
    LD DE,(RM36_START)
    ADD HL,DE
    LD (BF_POS),HL
    LD HL,(R36_SOURCE+6)
    LD DE,(RM36_START+2)
    ADC HL,DE
    JP C,buf_overflow
    LD (BF_POS+2),HL
    LD HL,(R36_SOURCE)
    LD DE,(R36_SOURCE+2)
    CALL buf_page
    RET C
    CALL byte32_map
    LD (RM36_SCAN_BASE),HL
    EX DE,HL
    LD HL,0xE000
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,(RM36_SCAN_REMAIN+2)
    LD A,H
    OR L
    JR NZ,match36_scan_count_ready
    LD HL,(RM36_SCAN_REMAIN)
    OR A
    SBC HL,BC
    JR NC,match36_scan_count_ready
    LD BC,(RM36_SCAN_REMAIN)
match36_scan_count_ready:
    LD (RM36_SCAN_LENGTH),BC
    EX DE,HL
    LD A,(RM36_FIRST_FLAGS)
    AND 1
    JR NZ,match36_scan_folded
    LD A,(RM36_FIRST_CHAR)
    CPIR
    JR match36_scan_finished
match36_scan_folded:
    LD A,(RM36_FIRST_CHAR)
    CALL match36_lower
    LD D,A
match36_scan_fold_loop:
    LD A,(HL)
    INC HL
    CALL match36_lower
    CP D
    JR Z,match36_scan_fold_found
    DEC BC
    LD A,B
    OR C
    JR NZ,match36_scan_fold_loop
    LD A,1
    OR A
    JR match36_scan_finished
match36_scan_fold_found:
    DEC BC
    XOR A
match36_scan_finished:
    PUSH AF
    LD HL,(RM36_SCAN_LENGTH)
    OR A
    SBC HL,BC
    LD DE,(RM36_START)
    ADD HL,DE
    LD (RM36_START),HL
    LD HL,(RM36_START+2)
    LD DE,0
    ADC HL,DE
    LD (RM36_START+2),HL
    POP AF
    JP NZ,match36_scan_chunk
    LD HL,(RM36_START)
    LD A,H
    OR L
    JR NZ,match36_scan_decrement
    LD DE,(RM36_START+2)
    DEC DE
    LD (RM36_START+2),DE
match36_scan_decrement:
    DEC HL
    LD (RM36_START),HL
    JP match36_true
