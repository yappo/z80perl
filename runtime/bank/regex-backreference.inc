; Numbered backreferences use the current alternative's completed capture
; chain, as regexec.c REF does. Positions remain offsets into the subject.
; Single digit syntax is supported here; octal and \g forms are separate.
R59_MAXREF EQU 0xC300
R59_CAPTURE_POS EQU 0xC300
R59_CAPTURE_END EQU 0xC304
regex59_reference:
    SUB 48
    PUSH AF
    CALL regex36_raw
    POP BC
    RET C
    CP 48
    JR C,regex59_single_reference
    CP 58
    JP C,regex36_syntax
regex59_single_reference:
    LD A,B
    LD B,A
    LD A,(R59_MAXREF)
    CP B
    JR NC,regex59_reference_emit
    LD A,B
    LD (R59_MAXREF),A
regex59_reference_emit:
    PUSH BC
    CALL regex36_clear_node
    POP BC
    LD A,21
    LD (R36_NODE),A
    LD A,B
    LD (R36_NODE+20),A
    JP regex36_emit
regex59_check_references:
    LD HL,(R36_CAPTURES+2)
    LD A,H
    OR L
    RET NZ
    LD HL,(R36_CAPTURES)
    LD A,H
    OR A
    RET NZ
    LD A,(R59_MAXREF)
    CP L
    JR Z,regex59_references_valid
    JP NC,regex36_syntax
regex59_references_valid:
    XOR A
    RET
match59_reference:
    LD HL,(RM36_CAP)
    LD DE,(RM36_CAP+2)
match59_find_capture:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL match36_arena_get
    RET C
    LD DE,RM36_FRAME
    LD BC,32
    LDIR
    LD A,(RM36_FRAME)
    CP 2
    JR NZ,match59_older_capture
    LD HL,(RM36_FRAME+4)
    LD DE,(RM36_NODE+20)
    OR A
    SBC HL,DE
    JR NZ,match59_older_capture
    LD HL,(RM36_FRAME+6)
    LD DE,(RM36_NODE+22)
    SBC HL,DE
    JR Z,match59_capture_found
match59_older_capture:
    LD HL,(RM36_FRAME+16)
    LD DE,(RM36_FRAME+18)
    JR match59_find_capture
match59_capture_found:
    LD HL,RM36_FRAME+8
    LD DE,R59_CAPTURE_POS
    LD BC,8
    LDIR
    XOR A
    LD (F52_PATTERN_COUNT),A
    LD (F52_PATTERN_INDEX),A
    LD (F52_SUBJECT_COUNT),A
    LD (F52_SUBJECT_INDEX),A
match59_stream:
    LD A,(F52_PATTERN_COUNT)
    LD B,A
    LD A,(F52_PATTERN_INDEX)
    CP B
    JR NZ,match59_subject
    LD HL,(R59_CAPTURE_POS)
    LD DE,(R59_CAPTURE_END)
    OR A
    SBC HL,DE
    JR NZ,match59_pattern_more
    LD HL,(R59_CAPTURE_POS+2)
    LD DE,(R59_CAPTURE_END+2)
    SBC HL,DE
    JR NZ,match59_pattern_more
    LD A,(F52_SUBJECT_COUNT)
    LD B,A
    LD A,(F52_SUBJECT_INDEX)
    CP B
    JP Z,match36_true
    JP match36_false
match59_pattern_more:
    CALL match59_capture_character
    RET C
    CALL match59_normalize
    LD HL,F52_VALUE
    LD DE,F52_PATTERN
    LD BC,24
    LDIR
    LD A,(F52_COUNT)
    LD (F52_PATTERN_COUNT),A
    XOR A
    LD (F52_PATTERN_INDEX),A
match59_subject:
    LD A,(F52_SUBJECT_COUNT)
    LD B,A
    LD A,(F52_SUBJECT_INDEX)
    CP B
    JR NZ,match59_compare
    CALL regex52_raw
    RET C
    LD A,(R36_SEEN)
    OR A
    RET Z
    CALL regex52_take
    RET C
    CALL match59_normalize
    CALL regex52_fold_subject_save
match59_compare:
    LD A,(F52_PATTERN_INDEX)
    LD L,A
    LD H,0
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD DE,F52_PATTERN+7
    ADD HL,DE
    PUSH HL
    LD A,(F52_SUBJECT_INDEX)
    LD L,A
    LD H,0
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD DE,F52_SUBJECT+7
    ADD HL,DE
    POP DE
    CALL regex52_compare64
    JP NZ,match36_false
    LD HL,F52_PATTERN_INDEX
    INC (HL)
    LD HL,F52_SUBJECT_INDEX
    INC (HL)
    JR match59_stream
match59_normalize:
    LD A,(RM36_NODE+1)
    AND 1
    JP NZ,unicode52_fold
    LD HL,R52_VALUE
    LD DE,F52_VALUE
    LD BC,8
    LDIR
    LD A,1
    LD (F52_COUNT),A
    RET
match59_capture_character:
    LD HL,(R36_POS)
    LD DE,(R36_POS+2)
    PUSH DE
    PUSH HL
    LD HL,R59_CAPTURE_POS
    LD DE,R36_POS
    LD BC,4
    LDIR
    CALL regex52_raw
    JR C,match59_capture_restore
    CALL regex52_take
    JR C,match59_capture_restore
    LD HL,R36_POS
    LD DE,R59_CAPTURE_POS
    LD BC,4
    LDIR
    XOR A
match59_capture_restore:
    POP HL
    POP DE
    LD (R36_POS),HL
    LD (R36_POS+2),DE
    RET
