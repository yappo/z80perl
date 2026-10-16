; @ISA uses ordinary mutable AVs. Bit 4 marks an AV or one of its element
; scalar identities as watched. Copies do not inherit that marker.
; Only an actual mutation sets DIRTY; ordinary OPs never scan the graph.
IS34_DIRTY EQU 0xCFF0
IS34_VECTOR EQU 0xCF80
IS34_INDEX EQU 0xCF84
IS34_COUNT EQU 0xCF88
IS34_GV EQU 0xCF8C
IS34_ARRAY EQU 0xCF90
IS34_KEY EQU 0xCF94
IS34_LENGTH EQU 0xCF98
IS34_ELEMENT EQU 0xCF9C
IS34_ERROR EQU 0xCFA0
IS34_CHANGED EQU 0xCFA4
IS34_CLEAR EQU 0xCFA8
IS34_CHECK EQU 0xCFF1

; HL is a live SV view. Preserve registers and view; flags are scratch.
inheritance34_mutating:
    PUSH AF
    LD A,(HL)
    CP V32_SUBSTR
    JR Z,inheritance34_not_watched
    INC HL
    BIT 4,(HL)
    DEC HL
    JR Z,inheritance34_not_watched
    INC HL
    SET 5,(HL)
    DEC HL
    LD A,1
    LD (IS34_DIRTY),A
inheritance34_not_watched:
    POP AF
    RET
; Called while global32_access still holds its input key and result.
inheritance34_watch_global:
    PUSH AF
    PUSH DE
    PUSH HL
    LD A,(ST32_ACTIVE)
    OR A
    JR Z,inheritance34_watch_done
    LD A,(GS32_SLOT)
    CP 1
    JR NZ,inheritance34_watch_done
    LD A,H
    OR L
    OR D
    OR E
    JR Z,inheritance34_watch_done
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL inheritance34_is_isa_key
    OR A
    JR Z,inheritance34_watch_done
    POP HL
    POP DE
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD A,(HL)
    CP V32_AV
    JR NZ,inheritance34_watch_done
    INC HL
    SET 4,(HL)
    LD A,(GS32_MODE)
    CP 1
    JR NZ,inheritance34_watch_done
    SET 5,(HL)
    LD A,1
    LD (IS34_DIRTY),A
inheritance34_watch_done:
    POP HL
    POP DE
    POP AF
    RET
; A=1 iff buffer key is a sigil followed by ISA or ends in ::ISA.
inheritance34_is_isa_key:
    LD (IS34_KEY),HL
    LD (IS34_KEY+2),DE
    CALL buf_length
    RET C
    LD (IS34_LENGTH),HL
    LD (IS34_LENGTH+2),DE
    LD BC,3
    OR A
    SBC HL,BC
    JR NC,inheritance34_key_offset
    DEC DE
inheritance34_key_offset:
    BIT 7,D
    JR NZ,inheritance34_no_key
    LD (G32_RANGE+4),HL
    LD (G32_RANGE+6),DE
    LD HL,IS34_KEY
    LD DE,G32_RANGE
    LD BC,4
    LDIR
    CALL glob32_read_byte
    RET C
    CP 73
    JR NZ,inheritance34_no_key
    CALL glob32_read_byte
    RET C
    CP 83
    JR NZ,inheritance34_no_key
    CALL glob32_read_byte
    RET C
    CP 65
    JR NZ,inheritance34_no_key
    LD HL,(IS34_LENGTH)
    LD DE,(IS34_LENGTH+2)
    LD BC,4
    OR A
    SBC HL,BC
    JR NC,inheritance34_key_before
    DEC DE
inheritance34_key_before:
    LD A,H
    OR L
    OR D
    OR E
    JR Z,inheritance34_yes_key
    LD BC,2
    OR A
    SBC HL,BC
    JR NC,inheritance34_key_separator
    DEC DE
inheritance34_key_separator:
    BIT 7,D
    JR NZ,inheritance34_no_key
    INC HL
    LD (G32_RANGE+4),HL
    LD (G32_RANGE+6),DE
    CALL glob32_read_byte
    RET C
    CP 58
    JR NZ,inheritance34_no_key
    CALL glob32_read_byte
    RET C
    CP 58
    JR NZ,inheritance34_no_key
inheritance34_yes_key:
    LD A,1
    OR A
    RET
inheritance34_no_key:
    XOR A
    RET
; Run after a successful mutating OP, before moving to its successor.
; The globals table indexes canonical *names once, so GP aliases are seen
; under each current package name without retaining obsolete AV owners.
inheritance34_validate:
    LD A,(IS34_DIRTY)
    OR A
    RET Z
    XOR A
    LD (IS34_DIRTY),A
    LD (IS34_CLEAR),A
    INC A
    LD (IS34_CHECK),A
    CALL inheritance34_scan_all
    PUSH AF
    LD A,1
    LD (IS34_CLEAR),A
    XOR A
    LD (IS34_CHECK),A
    CALL inheritance34_scan_all
    POP AF
    RET
inheritance34_scan_all:
    CALL mro34_init
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    CALL sv32_view
    CALL NC,sv32_payload_id
    RET C
    LD (IS34_VECTOR),HL
    LD (IS34_VECTOR+2),DE
    CALL vec_length
    RET C
    LD (IS34_COUNT),HL
    LD (IS34_COUNT+2),DE
    LD HL,0
    LD (IS34_INDEX),HL
    LD (IS34_INDEX+2),HL
inheritance34_scan:
    XOR A
    LD (IS34_CHANGED),A
    LD HL,(IS34_INDEX)
    LD BC,(IS34_COUNT)
    OR A
    SBC HL,BC
    LD HL,(IS34_INDEX+2)
    LD BC,(IS34_COUNT+2)
    SBC HL,BC
    RET NC
    LD HL,IS34_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(IS34_VECTOR)
    LD DE,(IS34_VECTOR+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM+4
    LD DE,IS34_GV
    LD BC,4
    LDIR
    LD HL,VC_ITEM
    LD DE,G32_RANGE
    LD BC,4
    LDIR
    LD HL,0
    LD (G32_RANGE+4),HL
    LD (G32_RANGE+6),HL
    CALL glob32_read_byte
    RET C
    CP 42
    JP NZ,inheritance34_next
    LD HL,(G32_RANGE)
    LD DE,(G32_RANGE+2)
    CALL inheritance34_is_isa_key
    RET C
    OR A
    JP Z,inheritance34_next
    LD HL,(IS34_GV)
    LD DE,(IS34_GV+2)
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_GV
    JP NZ,inheritance34_next
    CALL inheritance34_check_changed
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    LD BC,1
    LD (A32_INDEX),BC
    LD BC,0
    LD (A32_INDEX+2),BC
    CALL av32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,inheritance34_next
    LD (IS34_ARRAY),HL
    LD (IS34_ARRAY+2),DE
    CALL sv32_view
    RET C
    CALL inheritance34_check_changed
    INC HL
    SET 4,(HL)
    ; Each element identity can be mutated through a saved scalar reference.
    LD HL,0
    LD (IS34_ELEMENT),HL
    LD (IS34_ELEMENT+2),HL
inheritance34_tag_elements:
    LD HL,(IS34_ARRAY)
    LD DE,(IS34_ARRAY+2)
    CALL av32_length
    RET C
    LD BC,(IS34_ELEMENT)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(IS34_ELEMENT+2)
    SBC HL,BC
    OR D
    OR E
    OR H
    OR L
    JR Z,inheritance34_class
    LD HL,IS34_ELEMENT
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(IS34_ARRAY)
    LD DE,(IS34_ARRAY+2)
    CALL av32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,inheritance34_tag_next
    CALL sv32_view
    RET C
    CALL inheritance34_check_changed
    INC HL
    SET 4,(HL)
inheritance34_tag_next:
    LD HL,IS34_ELEMENT
    CALL source32_increment
    RET C
    JR inheritance34_tag_elements
inheritance34_class:
    LD A,(IS34_CLEAR)
    OR A
    JP NZ,inheritance34_next
    LD HL,(IS34_KEY)
    LD DE,(IS34_KEY+2)
    CALL sv32_make_pv
    JP C,mro34_failed
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    LD HL,(IS34_LENGTH)
    LD DE,(IS34_LENGTH+2)
    LD BC,4
    OR A
    SBC HL,BC
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,inheritance34_named_class
    CALL object32_main
    JR inheritance34_class_ready
inheritance34_named_class:
    ; '*Pkg::ISA': exclude '*' and trailing '::ISA'.
    LD HL,(IS34_LENGTH)
    LD DE,(IS34_LENGTH+2)
    LD BC,6
    OR A
    SBC HL,BC
    JR NC,inheritance34_class_length
    DEC DE
inheritance34_class_length:
    LD (P32_COUNT),HL
    LD (P32_COUNT+2),DE
    LD HL,1
    LD (P32_OFFSET),HL
    LD HL,0
    LD (P32_OFFSET+2),HL
    LD HL,(MR34_PART)
    LD DE,(MR34_PART+2)
    CALL pv32_slice
inheritance34_class_ready:
    JP C,mro34_failed
    LD (MR34_CLASS),HL
    LD (MR34_CLASS+2),DE
    CALL mro34_build
    JR NC,inheritance34_class_done
    CP MM_E_INHERITANCE
    JP NZ,mro34_failed
    LD A,(IS34_CHANGED)
    OR A
    LD A,MM_E_INHERITANCE
    JP NZ,mro34_failed
inheritance34_class_done:
    CALL mro34_clear
    RET C
inheritance34_next:
    LD HL,IS34_INDEX
    CALL source32_increment
    RET C
    JP inheritance34_scan
; A CODE replacement unrelated to ISA must not revalidate an earlier,
; caught inheritance error. Check the actual target glob's printable name.
inheritance34_glob_mutating:
    PUSH AF
    PUSH DE
    PUSH HL
    CALL sv32_view
    JR C,inheritance34_glob_done
    LD A,(HL)
    CP V32_GV
    JR NZ,inheritance34_glob_done
    CALL sv32_payload_id
    CALL inheritance34_is_isa_key
    OR A
    JR Z,inheritance34_glob_done
    POP HL
    POP DE
    PUSH DE
    PUSH HL
    CALL sv32_view
    INC HL
    SET 5,(HL)
    LD A,1
    LD (IS34_DIRTY),A
inheritance34_glob_done:
    POP HL
    POP DE
    POP AF
    RET

; Bit 5 records the current OP's mutation, not a persistent MRO cache.
; Inspect every alias before clearing in a second pass, even after failure.
inheritance34_check_changed:
    INC HL
    LD A,(IS34_CLEAR)
    OR A
    JR NZ,inheritance34_clear_changed
    BIT 5,(HL)
    JR Z,inheritance34_checked
    LD A,1
    LD (IS34_CHANGED),A
    JR inheritance34_checked
inheritance34_clear_changed:
    RES 5,(HL)
inheritance34_checked:
    DEC HL
    RET

; MRO validation must also notice an ancestor of the changed package.
; Ordinary lookup does not use the temporary mutation flags.
inheritance34_observe_parent:
    PUSH AF
    LD A,(IS34_CHECK)
    OR A
    JR Z,inheritance34_observe_done
    PUSH DE
    PUSH HL
    CALL sv32_view
    CALL NC,inheritance34_check_changed
    LD HL,(GS32_BORROWED_GV)
    LD DE,(GS32_BORROWED_GV+2)
    CALL sv32_view
    CALL NC,inheritance34_check_changed
    POP HL
    POP DE
inheritance34_observe_done:
    POP AF
    RET
inheritance34_observe_element:
    PUSH AF
    LD A,(IS34_CHECK)
    OR A
    JR Z,inheritance34_observe_done
    PUSH DE
    PUSH HL
    CALL sv32_view
    CALL NC,inheritance34_check_changed
    POP HL
    POP DE
    POP AF
    RET
