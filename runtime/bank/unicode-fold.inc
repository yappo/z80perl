; Unicode 17 full case folding. ROM records have a u32 code point followed
; by up to three u32 results. Zero terminates a result (NUL has no fold).
; Input R52_VALUE u64; output F52_VALUE 3*u64 and F52_COUNT. Window D is
; restored. A byte-only /d match retains the original ASCII folding rule.
F52_VALUE EQU 0xC200
F52_COUNT EQU 0xC218
F52_LOW EQU 0xC21A
F52_HIGH EQU 0xC21C
F52_MID EQU 0xC21E
F52_PATTERN EQU 0xC220
F52_PATTERN_COUNT EQU 0xC238
F52_PATTERN_INDEX EQU 0xC239
F52_SUBJECT EQU 0xC240
F52_SUBJECT_COUNT EQU 0xC258
F52_SUBJECT_INDEX EQU 0xC259
F52_FLAGS EQU 0xC25A
F52_NODE EQU 0xC260
unicode52_fold:
    LD HL,F52_VALUE
    LD DE,F52_VALUE+1
    LD BC,23
    LD (HL),0
    LDIR
    LD HL,R52_VALUE
    LD DE,F52_VALUE
    LD BC,8
    LDIR
    LD A,1
    LD (F52_COUNT),A
    LD A,(R52_UNICODE)
    OR A
    JR NZ,unicode52_fold_table
    LD HL,R52_VALUE+1
    LD B,7
    XOR A
unicode52_fold_ascii_high:
    OR (HL)
    INC HL
    DJNZ unicode52_fold_ascii_high
    RET NZ
    LD A,(R52_VALUE)
    CALL match36_lower
    LD (F52_VALUE),A
    XOR A
    RET
unicode52_fold_table:
    LD HL,R52_VALUE+4
    LD B,4
    XOR A
unicode52_fold_upper:
    OR (HL)
    INC HL
    DJNZ unicode52_fold_upper
    RET NZ
    IN A,(0x9A)
    LD L,A
    IN A,(0x9B)
    LD H,A
    PUSH HL
    LD HL,0
    LD (F52_LOW),HL
    LD HL,U52_FOLD_COUNT
    LD (F52_HIGH),HL
unicode52_fold_search:
    LD HL,(F52_HIGH)
    LD DE,(F52_LOW)
    OR A
    SBC HL,DE
    JR Z,unicode52_fold_return
    SRL H
    RR L
    ADD HL,DE
    LD (F52_MID),HL
    LD A,H
    LD E,A
    LD D,0
    LD HL,U52_FOLD_PAGE
    ADD HL,DE
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,(F52_MID)
    LD H,0
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD DE,0xD000
    ADD HL,DE
    PUSH HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    LD HL,(R52_VALUE+2)
    OR A
    SBC HL,BC
    JR NZ,unicode52_fold_compared
    LD HL,(R52_VALUE)
    OR A
    SBC HL,DE
unicode52_fold_compared:
    POP DE
    JR Z,unicode52_fold_found
    LD HL,(F52_MID)
    JR C,unicode52_fold_lower
    INC HL
    LD (F52_LOW),HL
    JR unicode52_fold_search
unicode52_fold_lower:
    LD (F52_HIGH),HL
    JR unicode52_fold_search
unicode52_fold_found:
    EX DE,HL
    LD DE,4
    ADD HL,DE
    LD DE,F52_VALUE
    LD B,3
    XOR A
    LD (F52_COUNT),A
unicode52_fold_copy:
    PUSH BC
    PUSH HL
    LD C,(HL)
    INC HL
    LD A,(HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    OR C
    POP HL
    JR Z,unicode52_fold_copied
    LD BC,4
    LDIR
    LD A,0
    LD (DE),A
    INC DE
    LD (DE),A
    INC DE
    LD (DE),A
    INC DE
    LD (DE),A
    INC DE
    PUSH HL
    LD HL,F52_COUNT
    INC (HL)
    POP HL
    POP BC
    DJNZ unicode52_fold_copy
    JR unicode52_fold_return
unicode52_fold_copied:
    POP BC
unicode52_fold_return:
    POP HL
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    XOR A
    RET
; Full fold comparison is allowed to cross adjacent literal atoms, but not
; a capture, repeat or assertion. A subject character must be consumed whole.
regex52_fold_literal:
    LD HL,RM36_NODE
    LD DE,F52_NODE
    LD BC,32
    LDIR
    LD A,(RM36_NODE+1)
    LD (F52_FLAGS),A
    CALL unicode52_fold
    CALL regex52_fold_subject_save
    CALL regex52_fold_pattern
regex52_fold_compare:
    LD A,(F52_SUBJECT_INDEX)
    LD L,A
    LD H,0
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD DE,F52_SUBJECT+7
    ADD HL,DE
    PUSH HL
    LD A,(F52_PATTERN_INDEX)
    LD L,A
    LD H,0
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD DE,F52_PATTERN+7
    ADD HL,DE
    EX DE,HL
    POP HL
    CALL regex52_compare64
    JP NZ,match36_false
    LD HL,F52_SUBJECT_INDEX
    INC (HL)
    LD HL,F52_PATTERN_INDEX
    INC (HL)
    ; Compare each stream with its own count below.
    LD A,(F52_SUBJECT_INDEX)
    LD B,A
    LD A,(F52_SUBJECT_COUNT)
    CP B
    JR NZ,regex52_fold_subject_more
    CALL regex52_take
    RET C
    LD A,(F52_PATTERN_INDEX)
    LD B,A
    LD A,(F52_PATTERN_COUNT)
    CP B
    JP Z,match36_true
    CALL regex52_raw
    RET C
    LD A,(R36_SEEN)
    OR A
    JP Z,match36_false
    CALL unicode52_fold
    CALL regex52_fold_subject_save
    JR regex52_fold_compare
regex52_fold_subject_more:
    LD A,(F52_PATTERN_INDEX)
    LD B,A
    LD A,(F52_PATTERN_COUNT)
    CP B
    JR NZ,regex52_fold_compare
    ; Continue only with the next literal in the already expanded sequence.
    LD HL,(RM36_HEAD)
    LD DE,(RM36_HEAD+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,match36_false
    CALL match36_arena_get
    RET C
    LD A,(HL)
    OR A
    JP NZ,match36_false
    LD DE,4
    ADD HL,DE
    PUSH HL
    CALL named32_read_id
    CALL match36_node_get
    POP DE
    RET C
    LD BC,F52_NODE
    PUSH DE
    LD D,B
    LD E,C
    LD BC,32
    LDIR
    POP HL
    LD A,(F52_NODE)
    CP 1
    JR Z,regex52_fold_next_literal
    CP 20
    JP NZ,match36_false
regex52_fold_next_literal:
    LD A,(F52_FLAGS)
    LD B,A
    LD A,(F52_NODE+1)
    CP B
    JP NZ,match36_false
    ; The arena view may have been remapped by node_get; load head again.
    LD HL,(RM36_HEAD)
    LD DE,(RM36_HEAD+2)
    CALL match36_arena_get
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,RM36_HEAD
    LD BC,4
    LDIR
    CALL regex52_fold_pattern
    JP regex52_fold_compare
regex52_fold_subject_save:
    LD HL,F52_VALUE
    LD DE,F52_SUBJECT
    LD BC,24
    LDIR
    LD A,(F52_COUNT)
    LD (F52_SUBJECT_COUNT),A
    XOR A
    LD (F52_SUBJECT_INDEX),A
    RET
regex52_fold_pattern:
    LD HL,R52_VALUE
    CALL u64_zero
    LD A,(F52_NODE)
    CP 20
    JR Z,regex52_fold_pattern_wide
    LD A,(F52_NODE+2)
    LD (R52_VALUE),A
    JR regex52_fold_pattern_ready
regex52_fold_pattern_wide:
    LD HL,F52_NODE+24
    LD DE,R52_VALUE
    LD BC,8
    LDIR
regex52_fold_pattern_ready:
    CALL unicode52_fold
    LD HL,F52_VALUE
    LD DE,F52_PATTERN
    LD BC,24
    LDIR
    LD A,(F52_COUNT)
    LD (F52_PATTERN_COUNT),A
    XOR A
    LD (F52_PATTERN_INDEX),A
    RET
; Class membership compares whole code-point folds. Range membership uses
; the sparse fold table as inverse candidates; unchanged code points need no
; rows. This avoids assuming that Unicode case mappings preserve ordering.
F52_CLASS_ORIGINAL EQU 0xC280
F52_CLASS_ROW EQU 0xC288
F52_CLASS_INDEX EQU 0xC298
regex52_class_fold:
    LD HL,R52_VALUE
    LD DE,F52_CLASS_ORIGINAL
    LD BC,8
    LDIR
    CALL unicode52_fold
    CALL regex52_fold_subject_save
    LD A,(RM36_NODE)
    CP 21
    JR Z,regex52_class_range_fold
    LD HL,R52_VALUE
    CALL u64_zero
    LD A,(RM36_NODE)
    CP 20
    JR Z,regex52_class_literal_wide
    LD A,(RM36_NODE+2)
    LD (R52_VALUE),A
    JR regex52_class_literal_ready
regex52_class_literal_wide:
    LD HL,RM36_NODE+24
    LD DE,R52_VALUE
    LD BC,8
    LDIR
regex52_class_literal_ready:
    CALL unicode52_fold
    CALL regex52_class_fold_equal
    JR regex52_class_fold_return
regex52_class_range_fold:
    ; The subject's identity and its single folded value can both be in range.
    CALL regex52_range_plain
    OR A
    JR NZ,regex52_class_fold_return
    LD A,(F52_SUBJECT_COUNT)
    CP 1
    JR NZ,regex52_class_scan_init
    LD HL,F52_SUBJECT
    LD DE,R52_VALUE
    LD BC,8
    LDIR
    CALL regex52_range_plain
    OR A
    JR NZ,regex52_class_fold_return
regex52_class_scan_init:
    LD HL,0
    LD (F52_CLASS_INDEX),HL
regex52_class_scan:
    LD HL,(F52_CLASS_INDEX)
    LD DE,U52_FOLD_COUNT
    OR A
    SBC HL,DE
    JR NZ,regex52_class_scan_row
    XOR A
    JR regex52_class_fold_return
regex52_class_scan_row:
    CALL regex52_class_get_row
    LD HL,R52_VALUE
    CALL u64_zero
    LD HL,F52_CLASS_ROW
    LD DE,R52_VALUE
    LD BC,4
    LDIR
    LD HL,R52_VALUE+7
    LD DE,RM36_NODE+19
    CALL regex52_compare64
    JR C,regex52_class_scan_member
    JR Z,regex52_class_scan_member
    XOR A
    JR regex52_class_fold_return
regex52_class_scan_member:
    CALL regex52_range_plain
    OR A
    JR Z,regex52_class_scan_next
    CALL unicode52_fold
    CALL regex52_class_fold_equal
    OR A
    JR NZ,regex52_class_fold_return
regex52_class_scan_next:
    LD HL,(F52_CLASS_INDEX)
    INC HL
    LD (F52_CLASS_INDEX),HL
    JR regex52_class_scan
regex52_class_fold_return:
    PUSH AF
    LD HL,F52_CLASS_ORIGINAL
    LD DE,R52_VALUE
    LD BC,8
    LDIR
    POP AF
    OR A
    RET
regex52_class_fold_equal:
    LD A,(F52_SUBJECT_COUNT)
    LD B,A
    LD A,(F52_COUNT)
    CP B
    JP NZ,match36_false
    LD HL,F52_SUBJECT
    LD DE,F52_VALUE
    LD B,24
regex52_class_equal_byte:
    LD A,(DE)
    CP (HL)
    JP NZ,match36_false
    INC DE
    INC HL
    DJNZ regex52_class_equal_byte
    JP match36_true
regex52_class_get_row:
    IN A,(0x9A)
    LD L,A
    IN A,(0x9B)
    LD H,A
    PUSH HL
    LD HL,(F52_CLASS_INDEX)
    LD E,H
    LD D,0
    LD HL,U52_FOLD_PAGE
    ADD HL,DE
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,(F52_CLASS_INDEX)
    LD H,0
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD DE,0xD000
    ADD HL,DE
    LD DE,F52_CLASS_ROW
    LD BC,16
    LDIR
    POP HL
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    RET

; M56: like regcomp.c's single-valued, non-inverted class expansion,
; put full-fold literals before the remaining class. Existing alternative
; frames provide suffix backtracking; the matcher never consumes half a fold.
; Two passes prepend length-two then length-three folds (longest first).
; These cells belong to the regex compiler's private page, not runops.
R56_CLASS_ROOT EQU 0xC2A0
R56_CLASS_CURSOR EQU 0xC2A4
R56_CLASS_PASS EQU 0xC2A8
R56_CLASS_MEMBER EQU 0xC2C0
regex56_class_alternatives:
    LD (R56_CLASS_ROOT),HL
    LD (R56_CLASS_ROOT+2),DE
    LD A,(R36_CLASS_NEG)
    OR A
    JR NZ,regex56_class_return
    LD A,(R36_FLAGS)
    AND 1
    JR Z,regex56_class_return
    LD A,2
    LD (R56_CLASS_PASS),A
regex56_class_pass:
    LD HL,R36_CLASS_HEAD
    LD DE,R56_CLASS_CURSOR
    LD BC,4
    LDIR
regex56_class_loop:
    LD HL,(R56_CLASS_CURSOR)
    LD DE,(R56_CLASS_CURSOR+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,regex56_class_next_pass
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(R36_PROGRAM)
    LD DE,(R36_PROGRAM+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,R56_CLASS_MEMBER
    LD BC,32
    LDIR
    CALL regex56_class_member
    RET C
    LD HL,R56_CLASS_MEMBER+8
    LD DE,R56_CLASS_CURSOR
    LD BC,4
    LDIR
    JR regex56_class_loop
regex56_class_next_pass:
    LD A,(R56_CLASS_PASS)
    INC A
    LD (R56_CLASS_PASS),A
    CP 4
    JR C,regex56_class_pass
regex56_class_return:
    LD HL,(R56_CLASS_ROOT)
    LD DE,(R56_CLASS_ROOT+2)
    XOR A
    RET
regex56_class_member:
    LD HL,R52_VALUE
    CALL u64_zero
    LD A,(R56_CLASS_MEMBER)
    CP 1
    JR Z,regex56_class_byte
    CP 20
    JR Z,regex56_class_wide
    CP 21
    JR Z,regex56_class_range
    XOR A
    RET
regex56_class_range:
    LD HL,R56_CLASS_MEMBER+31
    LD DE,R56_CLASS_MEMBER+19
    CALL regex52_compare64
    JR Z,regex56_class_wide
    XOR A
    RET
regex56_class_byte:
    LD A,(R56_CLASS_MEMBER+2)
    LD (R52_VALUE),A
    JR regex56_class_fold
regex56_class_wide:
    LD HL,R56_CLASS_MEMBER+24
    LD DE,R52_VALUE
    LD BC,8
    LDIR
regex56_class_fold:
    LD A,1
    LD (R52_UNICODE),A
    CALL unicode52_fold
    LD A,(R56_CLASS_PASS)
    LD B,A
    LD A,(F52_COUNT)
    CP B
    JR Z,regex56_class_add
    XOR A
    RET
regex56_class_add:
    CALL regex36_clear_node
    LD A,20
    LD (R36_NODE),A
    LD HL,R52_VALUE
    LD DE,R36_NODE+24
    LD BC,8
    LDIR
    CALL regex36_emit
    RET C
    LD (R36_LEFT),HL
    LD (R36_LEFT+2),DE
    LD HL,R56_CLASS_ROOT
    LD DE,R36_RIGHT
    LD BC,4
    LDIR
    LD A,12
    CALL regex36_binary
    RET C
    LD (R56_CLASS_ROOT),HL
    LD (R56_CLASS_ROOT+2),DE
    XOR A
    RET
