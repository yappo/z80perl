; Like gv.c maybe_add_coresub, create CORE CVs only when their name is
; fetched. Ordinary user definitions already present in the slot win.
C51_LAZY_CV EQU 0xEB00
C51_LAZY_RV EQU 0xEB04
C51_LAZY_KIND EQU 0xEB08
C51_LAZY_KEY EQU 0xEBA8
C51_LAZY_ERROR EQU 0xEB1C

core51_name_kind:
    PUSH IX
    CALL core51_name_kind_inner
    POP IX
    RET
core51_name_kind_inner:
    LD A,(GS32_SLOT)
    CP 3
    JR NZ,core51_name_no
    LD A,(GS32_MODE)
    CP 1
    JR Z,core51_name_no
    CP 3
    JR Z,core51_name_no
    CP 4
    JR Z,core51_name_no
    LD HL,(GS32_LENGTH+2)
    LD A,H
    OR L
    JR NZ,core51_name_no
    LD HL,(GS32_LENGTH)
    LD A,H
    OR A
    JR NZ,core51_name_no
    LD A,L
    CP 9
    JR C,core51_name_no
    CP 40
    JR NC,core51_name_no
    LD B,L
    LD HL,GS32_OFFSET
    LD DE,BF_POS
    PUSH BC
    LD BC,4
    LDIR
    POP BC
    LD IX,C51_LAZY_KEY
core51_name_read:
    PUSH BC
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_page
    POP BC
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    LD A,(HL)
    LD (IX+0),A
    INC IX
    LD HL,(BF_POS)
    INC HL
    LD (BF_POS),HL
    DJNZ core51_name_read
    LD IX,core51_names
core51_name_compare:
    LD A,(IX+0)
    OR A
    JR Z,core51_name_no
    LD B,A
    LD A,(GS32_LENGTH)
    CP B
    JR NZ,core51_name_skip
    PUSH IX
    POP DE
    INC DE
    LD A,(DE)
    LD C,A
    INC DE
    LD HL,C51_LAZY_KEY
core51_name_equal:
    LD A,(DE)
    CP (HL)
    JR NZ,core51_name_skip
    INC DE
    INC HL
    DJNZ core51_name_equal
    LD A,C
    OR A
    RET
core51_name_skip:
    LD E,(IX+0)
    LD D,0
    INC DE
    INC DE
    ADD IX,DE
    JR core51_name_compare
core51_name_no:
    XOR A
    RET
core51_names:
    DB 9,19,"CORE::chr"
    DB 9,20,"CORE::ord"
    DB 12,21,"CORE::length"
    DB 11,22,"CORE::index"
    DB 12,23,"CORE::rindex"
    DB 12,24,"CORE::substr"
    DB 16,25,"builtin::blessed"
    DB 16,26,"builtin::refaddr"
    DB 16,27,"builtin::reftype"
    DB 15,28,"builtin::weaken"
    DB 17,29,"builtin::unweaken"
    DB 16,30,"builtin::is_weak"
    DB 21,31,"List::Util::bootstrap"
    DB 18,32,"PerlIO::get_layers"
    DB 17,33,"List::Util::first"
    DB 12,34,"Internals::V"
    DB 10,38,"CORE::time"
    DB 17,35,"Time::HiRes::time"
    DB 25,36,"Time::HiRes::gettimeofday"
    DB 22,37,"Time::HiRes::bootstrap"
    DB 19,39,"mro::get_linear_isa"
    DB 14,40,"mro::bootstrap"
    DB 0

; Input HL is the GV view, restored on success. No recursive global lookup.
core51_maybe_slot:
    LD A,(GS32_SLOT)
    CP 3
    JR NZ,core51_slot_unchanged
    LD A,(GS32_MODE)
    CP 1
    JR Z,core51_slot_unchanged
    CP 3
    JR Z,core51_slot_unchanged
    CP 4
    JR Z,core51_slot_unchanged
    PUSH HL
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    CALL global32_index
    CALL av32_get
    JR C,core51_slot_error_pop
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,core51_slot_skip
    CALL core51_name_kind
    JR C,core51_slot_error_pop
    OR A
    JR Z,core51_slot_skip
    LD (C51_LAZY_KIND),A
    LD HL,0
    LD (C51_LAZY_CV),HL
    LD (C51_LAZY_CV+2),HL
    LD (C51_LAZY_RV),HL
    LD (C51_LAZY_RV+2),HL
core51_slot_allocate_cv:
    CALL sv32_new
    JR C,core51_slot_failed
    LD (C51_LAZY_CV),HL
    LD (C51_LAZY_CV+2),DE
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_CV
    INC HL
    SET 6,(HL)
    LD DE,19
    ADD HL,DE
    LD A,(C51_LAZY_KIND)
    LD (HL),A
    LD HL,(C51_LAZY_CV)
    LD DE,(C51_LAZY_CV+2)
core51_slot_allocate_rv:
    CALL sv32_make_rv
    JR C,core51_slot_failed
    LD (C51_LAZY_RV),HL
    LD (C51_LAZY_RV+2),DE
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,(GS32_BORROWED_GV)
    LD DE,(GS32_BORROWED_GV+2)
    CALL sv32_view
    JR C,core51_slot_failed
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    CALL global32_index
    CALL av32_set
    JR C,core51_slot_failed
    CALL core51_slot_clear
    JR C,core51_slot_error_pop
core51_slot_skip:
    POP HL
    ; Allocation may have changed the record window.
    LD HL,(GS32_BORROWED_GV)
    LD DE,(GS32_BORROWED_GV+2)
    JP sv32_view
core51_slot_failed:
    LD (C51_LAZY_ERROR),A
    CALL core51_slot_clear
    LD A,(C51_LAZY_ERROR)
    SCF
core51_slot_error_pop:
    POP HL
    RET
core51_slot_clear:
    LD HL,C51_LAZY_RV
    CALL sv32_clear_owner
    RET C
    LD HL,C51_LAZY_CV
    JP sv32_clear_owner
core51_slot_unchanged:
    XOR A
    RET
