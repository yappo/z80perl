; M36 regex compiler. A private page at C holds scratch; caller mapping and
; IX/IY are restored. Input is a borrowed PV, A = i/m/s/x bits 0..3.
; Output DE:HL owns a width32 vector. Slot0 is header(root+4,captures+8).
; Each node has kind/flags/byte/range-end, left+4,right+8,min+12,max+16,
; capture-number+20. No source CPU address is stored in this graph.
R36_SOURCE EQU 0xC000
R36_POS EQU 0xC00C
R36_PROGRAM EQU 0xC010
R36_ROOT EQU 0xC014
R36_CAPTURES EQU 0xC018
R36_FLAGS EQU 0xC01C
R36_SEEN EQU 0xC01D
R36_CHAR EQU 0xC01E
R36_ERROR EQU 0xC01F
R36_NODE EQU 0xC040
R36_LEFT EQU 0xC060
R36_RIGHT EQU 0xC064
R36_MIN EQU 0xC068
R36_MAX EQU 0xC06C
R36_NUMBER EQU 0xC070
R36_CLASS_HEAD EQU 0xC074
R36_CLASS_BYTE EQU 0xC078
R36_CLASS_NEG EQU 0xC079
R36_CLASS_FIRST EQU 0xC07A
R36_PAGE EQU 0xC07C
R36_ACTIVE_PAGE EQU 0xE78C
R36_ACTIVE_MODE EQU 0xE78E
MM_E_REGEX EQU 49
regex36_compile:
    PUSH IX
    PUSH IY
    PUSH AF
    PUSH DE
    PUSH HL
    CALL exec32_mapping
    PUSH HL
    CALL mm_page_alloc
    JP C,regex36_no_page
    LD (R36_ACTIVE_PAGE),HL
    LD A,1
    LD (R36_ACTIVE_MODE),A
    PUSH HL
    CALL exec32_map
    LD HL,0xC000
    LD DE,0xC001
    LD BC,127
    LD (HL),0
    LDIR
    LD HL,0
    LD (R59_MAXREF),HL
    POP HL
    LD (R36_PAGE),HL
    ; Saved caller mapping, input low/high and flags are still on SP.
    LD HL,2
    ADD HL,SP
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    INC HL
    LD A,(HL)
    LD (R36_FLAGS),A
    EX DE,HL
    LD D,B
    LD E,C
    CALL unicode51_capture
    JP C,regex36_compile_done
    LD A,(U51_FLAGS)
    LD (R52_UTF8),A
    OR A
    JR Z,regex52_compile_range
    LD A,(R36_FLAGS)
    OR 32
    LD (R36_FLAGS),A
regex52_compile_range:
    LD HL,U51_RANGE
    LD DE,R36_SOURCE
    LD BC,12
    LDIR
    LD BC,32
    CALL vec_new
    JP C,regex36_compile_done
    LD (R36_PROGRAM),HL
    LD (R36_PROGRAM+2),DE
    CALL regex36_clear_node
    CALL regex36_emit
    JP C,regex36_compile_done
    CALL regex36_alternative
    JP C,regex36_compile_done
    LD (R36_ROOT),HL
    LD (R36_ROOT+2),DE
    CALL regex36_peek
    JP C,regex36_compile_done
    LD A,(R36_SEEN)
    OR A
    JR Z,regex36_header
    CALL regex36_syntax
    JR regex36_compile_done
regex36_header:
    CALL regex59_check_references
    JR C,regex36_compile_done
    CALL regex36_clear_node
    LD HL,R36_ROOT
    LD DE,R36_NODE+4
    LD BC,8
    LDIR
    LD HL,0
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),HL
    LD HL,R36_NODE
    LD DE,VC_ITEM
    LD BC,32
    LDIR
    LD HL,(R36_PROGRAM)
    LD DE,(R36_PROGRAM+2)
    CALL vec_write
regex36_compile_done:
    LD (R36_ERROR),A
    JR NC,regex36_success
    LD HL,(R36_PROGRAM)
    LD DE,(R36_PROGRAM+2)
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,vec_delete
    LD HL,0
    LD (R36_PROGRAM),HL
    LD (R36_PROGRAM+2),HL
regex36_success:
    LD HL,(R36_PROGRAM)
    LD DE,(R36_PROGRAM+2)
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
    POP IY
    POP IX
    OR A
    RET Z
    SCF
    RET
regex36_no_page:
    POP BC
    POP HL
    POP DE
    POP BC
    POP IY
    POP IX
    SCF
    RET
regex36_syntax:
    LD A,MM_E_REGEX
    SCF
    RET
; Recursion is limited only by checked CPU stack space. Matching itself
; uses managed continuations rather than CPU recursion.
regex36_guard:
    LD HL,0
    ADD HL,SP
    LD DE,0xFA00
    OR A
    SBC HL,DE
    RET NC
    JP mm_capacity
regex36_raw:
    JP regex52_raw
regex36_raw_byte:
    LD HL,R36_SOURCE
    LD DE,R36_POS
    CALL format32_read
    RET C
    LD (R36_CHAR),A
    LD A,(FM32_SEEN)
    LD (R36_SEEN),A
    LD A,(R36_CHAR)
    RET
regex36_take:
    JP regex52_take
regex36_peek:
    CALL regex36_raw
    RET C
    LD B,A
    LD A,(R36_SEEN)
    OR A
    LD A,B
    RET Z
    LD A,(R36_FLAGS)
    AND 8
    LD A,B
    RET Z
    CP 35
    JR Z,regex36_comment
    CP 32
    JR Z,regex36_skip
    CP 9
    RET C
    CP 14
    RET NC
regex36_skip:
    CALL regex36_take
    RET C
    JR regex36_peek
regex36_comment:
    CALL regex36_take
    RET C
    CALL regex36_raw
    RET C
    CP 10
    JR Z,regex36_skip
    LD A,(R36_SEEN)
    OR A
    JR NZ,regex36_comment
    XOR A
    RET
regex36_clear_node:
    LD HL,R36_NODE
    LD DE,R36_NODE+1
    LD BC,31
    LD (HL),0
    LDIR
    LD A,(R36_FLAGS)
    LD (R36_NODE+1),A
    RET
regex36_emit:
    LD HL,R36_NODE
    LD DE,VC_ITEM
    LD BC,32
    LDIR
    LD HL,(R36_PROGRAM)
    LD DE,(R36_PROGRAM+2)
    CALL vec_append
    RET C
    LD HL,(VC_INDEX)
    LD DE,(VC_INDEX+2)
    XOR A
    RET
; Binary node A with left R36_LEFT and right R36_RIGHT.
regex36_binary:
    PUSH AF
    CALL regex36_clear_node
    POP AF
    LD (R36_NODE),A
    LD HL,R36_LEFT
    LD DE,R36_NODE+4
    LD BC,8
    LDIR
    JP regex36_emit
regex36_alternative:
    CALL regex36_guard
    RET C
    CALL regex36_sequence
    RET C
    PUSH DE
    PUSH HL
    CALL regex36_peek
    JP C,regex36_pop_error
    CP 124
    JR NZ,regex36_return_saved
    CALL regex36_take
    CALL regex36_alternative
    JP C,regex36_pop_error
    LD (R36_RIGHT),HL
    LD (R36_RIGHT+2),DE
    POP HL
    POP DE
    LD (R36_LEFT),HL
    LD (R36_LEFT+2),DE
    LD A,12
    JP regex36_binary
regex36_return_saved:
    POP HL
    POP DE
    XOR A
    RET
regex36_pop_error:
    POP HL
    POP DE
    SCF
    RET
regex36_sequence:
    LD HL,0
    LD DE,0
regex36_sequence_loop:
    PUSH DE
    PUSH HL
    CALL regex36_peek
    JP C,regex36_pop_error
    LD B,A
    LD A,(R36_SEEN)
    OR A
    JR Z,regex36_return_saved
    LD A,B
    CP 124
    JR Z,regex36_return_saved
    CP 41
    JR Z,regex36_return_saved
    CALL regex36_quantified
    JP C,regex36_pop_error
    LD (R36_RIGHT),HL
    LD (R36_RIGHT+2),DE
    POP BC
    POP DE
    LD (R36_LEFT),BC
    LD (R36_LEFT+2),DE
    LD A,B
    OR C
    OR D
    OR E
    JR Z,regex36_sequence_first
    LD A,11
    CALL regex36_binary
    RET C
    JR regex36_sequence_loop
regex36_sequence_first:
    LD HL,(R36_RIGHT)
    LD DE,(R36_RIGHT+2)
    JR regex36_sequence_loop
regex36_quantified:
    CALL regex36_atom
    RET C
    PUSH DE
    PUSH HL
    CALL regex36_peek
    JP C,regex36_pop_error
    CP 42
    JR Z,regex36_star
    CP 43
    JR Z,regex36_plus
    CP 63
    JR Z,regex36_optional
    CP 123
    JR Z,regex36_braces
    JP regex36_return_saved
regex36_star:
    LD HL,0
    LD DE,0xFFFF
    JR regex36_simple_quant
regex36_plus:
    LD HL,1
    LD DE,0xFFFF
    JR regex36_simple_quant
regex36_optional:
    LD HL,0
    LD DE,1
regex36_simple_quant:
    LD (R36_MIN),HL
    LD HL,0
    LD (R36_MIN+2),HL
    LD (R36_MAX),DE
    LD A,D
    AND E
    INC A
    JR NZ,regex36_finite
    DEC HL
regex36_finite:
    LD (R36_MAX+2),HL
    CALL regex36_take
    JP C,regex36_pop_error
    JR regex36_quant_end
regex36_braces:
    CALL regex36_take
    CALL regex36_decimal
    JP C,regex36_pop_error
    LD HL,R36_NUMBER
    LD DE,R36_MIN
    LD BC,4
    LDIR
    LD HL,R36_NUMBER
    LD DE,R36_MAX
    LD BC,4
    LDIR
    CALL regex36_raw
    JP C,regex36_pop_error
    CP 44
    JR NZ,regex36_close_braces
    CALL regex36_take
    CALL regex36_raw
    CP 125
    JR Z,regex36_open_max
    CALL regex36_decimal
    JP C,regex36_pop_error
    LD HL,R36_NUMBER
    LD DE,R36_MAX
    LD BC,4
    LDIR
    CALL regex36_raw
    JR regex36_close_braces
regex36_open_max:
    LD HL,0xFFFF
    LD (R36_MAX),HL
    LD (R36_MAX+2),HL
regex36_close_braces:
    CP 125
    JR NZ,regex36_quant_bad
    CALL regex36_take
    LD HL,(R36_MAX)
    LD DE,(R36_MIN)
    OR A
    SBC HL,DE
    LD HL,(R36_MAX+2)
    LD DE,(R36_MIN+2)
    SBC HL,DE
    JR C,regex36_quant_bad
regex36_quant_end:
    CALL regex36_clear_node
    LD A,13
    LD (R36_NODE),A
    LD HL,R36_MIN
    LD DE,R36_NODE+12
    LD BC,8
    LDIR
    POP HL
    POP DE
    LD (R36_NODE+4),HL
    LD (R36_NODE+6),DE
    CALL regex36_peek
    RET C
    CP 63
    JR NZ,regex36_quant_ready
    LD A,(R36_NODE+1)
    OR 16
    LD (R36_NODE+1),A
    CALL regex36_take
    RET C
regex36_quant_ready:
    JP regex36_emit
regex36_quant_bad:
    CALL regex36_syntax
    JP regex36_pop_error
; Checked u32 decimal. One or more digits, no implicit truncation.
regex36_decimal:
    LD HL,0
    LD (R36_NUMBER),HL
    LD (R36_NUMBER+2),HL
    CALL regex36_raw
    CP 48
    JP C,regex36_syntax
    CP 58
    JP NC,regex36_syntax
regex36_decimal_loop:
    SUB 48
    PUSH AF
    LD HL,(R36_NUMBER)
    LD DE,(R36_NUMBER+2)
    LD B,3
regex36_decimal_double:
    ADD HL,HL
    RL E
    RL D
    JR C,regex36_decimal_overflow
    DJNZ regex36_decimal_double
    LD (R36_NUMBER),HL
    LD (R36_NUMBER+2),DE
    ; x8 plus original x2, recovered from x8 >> 2.
    SRL D
    RR E
    RR H
    RR L
    SRL D
    RR E
    RR H
    RR L
    LD BC,(R36_NUMBER)
    ADD HL,BC
    LD BC,(R36_NUMBER+2)
    EX DE,HL
    ADC HL,BC
    JR C,regex36_decimal_overflow
    LD (R36_NUMBER+2),HL
    EX DE,HL
    POP AF
    LD C,A
    LD B,0
    ADD HL,BC
    LD (R36_NUMBER),HL
    LD HL,(R36_NUMBER+2)
    LD BC,0
    ADC HL,BC
    JP C,buf_overflow
    LD (R36_NUMBER+2),HL
    CALL regex36_take
    RET C
    CALL regex36_raw
    RET C
    CP 48
    JR C,regex36_decimal_done
    CP 58
    JR C,regex36_decimal_loop
regex36_decimal_done:
    XOR A
    RET
regex36_decimal_overflow:
    POP AF
    JP buf_overflow
regex36_atom:
    CALL regex36_peek
    RET C
    PUSH AF
    CALL regex36_take
    POP AF
    CP 40
    JP Z,regex36_group
    CP 91
    JP Z,regex36_class
    CP 92
    JP Z,regex36_escape
    CP 42
    JP Z,regex36_syntax
    CP 43
    JP Z,regex36_syntax
    CP 63
    JP Z,regex36_syntax
    LD B,A
    LD C,1
    CP 46
    JR NZ,regex36_atom_bol
    LD C,2
regex36_atom_bol:
    CP 94
    JR NZ,regex36_atom_eol
    LD C,4
regex36_atom_eol:
    CP 36
    JR NZ,regex36_atom_emit
    LD C,5
regex36_atom_emit:
    JP regex52_atom_emit
regex36_atom_emit_byte:
    PUSH BC
    CALL regex36_clear_node
    POP BC
    LD A,C
    LD (R36_NODE),A
    LD A,B
    LD (R36_NODE+2),A
    JP regex36_emit
; Escape produces one node. Character classes reinterpret \b as backspace.
regex36_escape:
    CALL regex36_raw
    RET C
    LD B,A
    LD A,(R36_SEEN)
    OR A
    JP Z,regex36_syntax
    PUSH BC
    CALL regex36_take
    POP BC
    LD A,(R52_WIDE)
    OR A
    LD C,1
    JP NZ,regex36_atom_emit
    LD A,B
    BIT 7,A
    JP NZ,regex36_atom_emit
    CP 49
    JR C,regex59_escape_other
    CP 58
    JP C,regex59_reference
regex59_escape_other:
    CP 120
    JP Z,regex36_hex
    CP 48
    JP Z,regex36_nul_escape
    LD C,19
    CP 71
    JP Z,regex36_atom_emit
    LD C,6
    CP 65
    JP Z,regex36_atom_emit
    INC C
    CP 122
    JP Z,regex36_atom_emit
    INC C
    CP 90
    JP Z,regex36_atom_emit
    INC C
    CP 98
    JP Z,regex36_atom_emit
    INC C
    CP 66
    JP Z,regex36_atom_emit
    LD C,16
    CP 100
    JP Z,regex36_atom_emit
    CP 68
    JP Z,regex36_atom_emit
    CP 115
    JP Z,regex36_atom_emit
    CP 83
    JP Z,regex36_atom_emit
    CP 119
    JP Z,regex36_atom_emit
    CP 87
    JP Z,regex36_atom_emit
    LD C,1
    CP 110
    JR NZ,regex36_escape_tab
    LD B,10
regex36_escape_tab:
    CP 116
    JR NZ,regex36_escape_cr
    LD B,9
regex36_escape_cr:
    CP 114
    JR NZ,regex36_escape_ff
    LD B,13
regex36_escape_ff:
    CP 102
    JR NZ,regex36_escape_punct
    LD B,12
regex36_escape_punct:
    CP B
    JP NZ,regex36_atom_emit
    CALL lexer32_is_word
    JP C,regex36_syntax
    JP regex36_atom_emit
regex36_group:
    CALL regex36_guard
    RET C
    LD A,(R36_FLAGS)
    PUSH AF
    CALL regex36_raw
    JP C,regex36_group_error
    CP 63
    JR Z,regex36_group_extended
    LD HL,R36_CAPTURES
    CALL run32_inc_cell
    JP C,regex36_group_error
    LD HL,(R36_CAPTURES)
    LD DE,(R36_CAPTURES+2)
    JR regex36_group_body
regex36_group_extended:
    CALL regex36_take
    CALL regex36_raw
    JP C,regex36_group_error
    CP 58
    JR Z,regex36_group_noncapture
    CP 41
    JR NZ,regex36_group_nonempty
    CALL regex36_syntax
    JP regex36_group_error
regex36_group_nonempty:
    LD C,0
    CP 94
    JR NZ,regex36_group_flags
    XOR A
    LD (R36_FLAGS),A
    JR regex36_group_flag_next
regex36_group_flags:
    CP 45
    JR NZ,regex36_group_flag_letter
    SET 0,C
    JR regex36_group_flag_next
regex36_group_flag_letter:
    LD B,1
    CP 105
    JR Z,regex36_group_flag_set
    LD B,2
    CP 109
    JR Z,regex36_group_flag_set
    LD B,4
    CP 115
    JR Z,regex36_group_flag_set
    LD B,8
    CP 120
    JR NZ,regex36_group_flag_terminator
    BIT 1,C
    JR NZ,regex36_group_bad_flag
    SET 1,C
    JR regex36_group_flag_set
regex36_group_flag_terminator:
    CP 58
    JR Z,regex36_group_noncapture
    CP 41
    JR Z,regex36_group_flags_only
regex36_group_bad_flag:
    CALL regex36_syntax
    JR regex36_group_error
regex36_group_flag_set:
    LD A,C
    AND 1
    LD A,(R36_FLAGS)
    JR Z,regex36_group_flag_on
    PUSH AF
    LD A,B
    CPL
    LD B,A
    POP AF
    AND B
    JR regex36_group_flag_store
regex36_group_flag_on:
    OR B
regex36_group_flag_store:
    LD (R36_FLAGS),A
regex36_group_flag_next:
    PUSH BC
    CALL regex36_take
    CALL regex36_raw
    POP BC
    JR C,regex36_group_error
    JR regex36_group_flags
regex36_group_flags_only:
    CALL regex36_take
    POP BC
    LD HL,0
    LD DE,0
    XOR A
    RET
regex36_group_noncapture:
    CALL regex36_take
    LD HL,0
    LD DE,0
regex36_group_body:
    PUSH DE
    PUSH HL
    CALL regex36_alternative
    JR C,regex36_group_body_error
    PUSH DE
    PUSH HL
    CALL regex36_peek
    JR C,regex36_group_close_error
    CP 41
    JR NZ,regex36_group_close_bad
    CALL regex36_take
    JR C,regex36_group_close_error
    POP HL
    POP DE
    LD (R36_LEFT),HL
    LD (R36_LEFT+2),DE
    POP BC
    POP HL
    LD (R36_NUMBER),BC
    LD (R36_NUMBER+2),HL
    POP AF
    LD (R36_FLAGS),A
    LD A,B
    OR C
    OR H
    OR L
    LD HL,(R36_LEFT)
    LD DE,(R36_LEFT+2)
    RET Z
    CALL regex36_clear_node
    LD A,14
    LD (R36_NODE),A
    LD HL,R36_LEFT
    LD DE,R36_NODE+4
    LD BC,4
    LDIR
    LD HL,R36_NUMBER
    LD DE,R36_NODE+20
    LD BC,4
    LDIR
    JP regex36_emit
regex36_group_close_bad:
    CALL regex36_syntax
regex36_group_close_error:
    POP HL
    POP DE
regex36_group_body_error:
    POP HL
    POP DE
regex36_group_error:
    POP BC
    SCF
    RET
regex36_class:
    LD HL,0
    LD (R36_CLASS_HEAD),HL
    LD (R36_CLASS_HEAD+2),HL
    XOR A
    LD (R36_CLASS_NEG),A
    INC A
    LD (R36_CLASS_FIRST),A
    CALL regex36_raw
    RET C
    CP 94
    JR NZ,regex36_class_loop
    LD A,1
    LD (R36_CLASS_NEG),A
    CALL regex36_take
    RET C
regex36_class_loop:
    CALL regex36_raw
    RET C
    LD B,A
    LD A,(R36_SEEN)
    OR A
    JP Z,regex36_syntax
    LD A,(R36_CLASS_FIRST)
    OR A
    LD A,B
    JR NZ,regex36_class_item
    CP 93
    JR Z,regex36_class_done
regex36_class_item:
    CALL regex36_class_atom
    RET C
    LD A,(R36_NODE)
    CP 20
    JR Z,regex52_class_first
    CP 1
    JR NZ,regex36_class_link
regex52_class_first:
    PUSH DE
    PUSH HL
    CALL regex52_class_start
    POP HL
    POP DE
    LD A,(R36_NODE+2)
    LD (R36_CLASS_BYTE),A
    PUSH DE
    PUSH HL
    CALL regex36_raw
    JP C,regex36_pop_error
    CP 45
    JR NZ,regex36_class_saved_link
    CALL regex36_take
    CALL regex36_raw
    JP C,regex36_pop_error
    CP 93
    JR Z,regex36_class_last_hyphen
    CALL regex36_class_atom
    JP C,regex36_pop_error
    LD A,(R36_NODE)
    CP 20
    JR Z,regex52_class_last
    CP 1
    JR NZ,regex36_class_bad_range
regex52_class_last:
    CALL regex52_class_range
    JP C,regex36_pop_error
    POP HL
    POP DE
    JP regex36_class_link
; Old byte range construction is retained as a historical local path.
    LD A,(R36_NODE+2)
    LD B,A
    LD A,(R36_CLASS_BYTE)
    CP B
    JR C,regex36_class_range_ok
    JR NZ,regex36_class_bad_range
regex36_class_range_ok:
    LD (R36_NODE+2),A
    LD A,B
    LD (R36_NODE+3),A
    LD A,18
    LD (R36_NODE),A
    POP HL
    POP DE
    JR regex36_class_link
regex36_class_bad_range:
    CALL regex36_syntax
    JP regex36_pop_error
regex36_class_last_hyphen:
    POP HL
    POP DE
    CALL regex36_class_save
    RET C
    LD B,45
    LD C,1
    CALL regex36_atom_emit
    RET C
    JR regex36_class_link
regex36_class_saved_link:
    POP HL
    POP DE
regex36_class_link:
    CALL regex36_class_save
    RET C
    XOR A
    LD (R36_CLASS_FIRST),A
    JR regex36_class_loop
regex36_class_save:
    PUSH DE
    PUSH HL
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,R36_CLASS_HEAD
    LD DE,R36_NODE+8
    LD BC,4
    LDIR
    LD HL,R36_NODE
    LD DE,VC_ITEM
    LD BC,32
    LDIR
    LD HL,(R36_PROGRAM)
    LD DE,(R36_PROGRAM+2)
    CALL vec_write
    POP HL
    POP DE
    RET C
    LD (R36_CLASS_HEAD),HL
    LD (R36_CLASS_HEAD+2),DE
    RET
regex36_class_atom:
    CALL regex36_raw
    RET C
    PUSH AF
    CALL regex36_take
    POP AF
    CP 92
    JR Z,regex36_class_escape
    CP 91
    JR NZ,regex36_class_literal
    CALL regex36_raw
    RET C
    CP 58
    JP Z,regex36_syntax
    LD A,91
regex36_class_literal:
    LD B,A
    LD C,1
    JP regex36_atom_emit
regex36_class_escape:
    CALL regex36_escape
    RET C
    LD A,(R36_NODE)
    CP 9
    JR NZ,regex36_class_escape_check
    LD A,1
    LD (R36_NODE),A
    LD A,8
    LD (R36_NODE+2),A
    RET
regex36_class_escape_check:
    CP 1
    RET Z
    CP 20
    RET Z
    CP 16
    RET Z
    JP regex36_syntax
regex36_class_done:
    CALL regex36_take
    RET C
    CALL regex36_clear_node
    LD A,3
    LD (R36_NODE),A
    LD A,(R36_CLASS_NEG)
    LD (R36_NODE+2),A
    LD HL,R36_CLASS_HEAD
    LD DE,R36_NODE+4
    LD BC,4
    LDIR
    CALL regex36_emit
    RET C
    JP regex56_class_alternatives
R36_HEX_VALUE EQU 0xC030
R36_HEX_BRACE EQU 0xC031
R36_HEX_COUNT EQU 0xC032
regex36_hex:
    JP regex52_hex
regex36_hex_byte:
    XOR A
    LD (R36_HEX_VALUE),A
    LD (R36_HEX_BRACE),A
    LD (R36_HEX_COUNT),A
    CALL regex36_raw
    RET C
    CP 123
    JR NZ,regex36_hex_loop
    LD A,1
    LD (R36_HEX_BRACE),A
    CALL regex36_take
    RET C
regex36_hex_loop:
    CALL regex36_raw
    RET C
    CP 48
    JR C,regex36_hex_end
    CP 58
    JR C,regex36_hex_decimal
    OR 32
    CP 97
    JR C,regex36_hex_end
    CP 103
    JR NC,regex36_hex_end
    SUB 87
    JR regex36_hex_digit
regex36_hex_decimal:
    SUB 48
regex36_hex_digit:
    LD B,A
    LD A,(R36_HEX_VALUE)
    AND 240
    JP NZ,regex36_syntax
    LD A,(R36_HEX_VALUE)
    ADD A,A
    ADD A,A
    ADD A,A
    ADD A,A
    OR B
    LD (R36_HEX_VALUE),A
    LD A,(R36_HEX_COUNT)
    CP 2
    JR NC,regex36_hex_counted
    INC A
    LD (R36_HEX_COUNT),A
regex36_hex_counted:
    CALL regex36_take
    RET C
    LD A,(R36_HEX_BRACE)
    OR A
    JR NZ,regex36_hex_loop
    LD A,(R36_HEX_COUNT)
    CP 2
    JR C,regex36_hex_loop
    JR regex36_hex_emit
regex36_hex_end:
    LD A,(R36_HEX_BRACE)
    OR A
    JR Z,regex36_hex_emit
    LD A,(R36_HEX_COUNT)
    OR A
    JP Z,regex36_syntax
    LD A,(R36_CHAR)
    CP 125
    JP NZ,regex36_syntax
    CALL regex36_take
    RET C
regex36_hex_emit:
    LD A,(R36_HEX_VALUE)
    LD B,A
    LD C,1
    JP regex36_atom_emit
regex36_nul_escape:
    XOR A
    LD (R36_HEX_VALUE),A
    LD (R36_HEX_COUNT),A
regex36_octal_loop:
    CALL regex36_raw
    RET C
    CP 48
    JR C,regex36_hex_emit
    CP 56
    JR NC,regex36_hex_emit
    SUB 48
    LD B,A
    LD A,(R36_HEX_VALUE)
    ADD A,A
    ADD A,A
    ADD A,A
    OR B
    LD (R36_HEX_VALUE),A
    CALL regex36_take
    RET C
    LD A,(R36_HEX_COUNT)
    INC A
    LD (R36_HEX_COUNT),A
    CP 2
    JR C,regex36_octal_loop
    JP regex36_hex_emit
