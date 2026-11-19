 ; GV+29 is its compile-use state: 0 unseen, 1 first enabled occurrence,
; 2 multiple/exempt. The first token's location+36 borrows the GV from
; the unit symbol pool; +40 is its warning mode. The compiler clears this
; temporary association before collection. Neither field is an SV owner.
CC56_ONCE_GV EQU 0xCA60
CC56_ONCE_LOCATION EQU 0xCA64
CC56_ONCE_MODE EQU 0xCA68
CC56_ONCE_NAME EQU 0xCA6C
CC56_ONCE_OFFSET EQU 0xCA70
CC56_ONCE_CHAR EQU 0xCA74
CC56_ONCE_VECTOR EQU 0xCA78
CC56_ONCE_INDEX EQU 0xCA7C
CC56_ONCE_LENGTH EQU 0xCA80
CC56_ONCE_PENDING EQU 0xCA84
CC56_ONCE_NAME_LENGTH EQU 0xCA88
CC56_ONCE_START EQU 0xCA8C
; Only a source binding created now starts a potential once warning.
; GVs installed by the runtime or a previous compilation are acknowledged.
warning56_once_registered:
    LD A,(GS32_CREATED)
    OR A
    RET Z
    LD HL,(GS32_BORROWED_GV)
    LD DE,(GS32_BORROWED_GV+2)
    CALL sv32_view
    RET C
    LD DE,29
    ADD HL,DE
    LD (HL),0
    XOR A
    RET
warning56_once_acknowledge:
    CALL sv32_view
    RET C
    LD DE,29
    ADD HL,DE
    LD (HL),2
    XOR A
    RET
; A declaration acknowledges the GV immediately, including when an earlier
; occurrence is waiting for a once warning. Preserve namespace parser state
; across ordinary symbol-table lookup, just as package binding publication.
warning56_once_our:
    LD HL,NS32_RAW
    LD B,43
warning56_our_save:
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH DE
    DJNZ warning56_our_save
    LD HL,(NS32_OUR_TARGET)
    LD DE,(NS32_OUR_TARGET+2)
    CALL binding32_view
    JR C,warning56_our_restore
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,warning56_our_restore
    LD A,6
    CALL global32_access
    CALL NC,warning56_once_acknowledge
warning56_our_restore:
    PUSH AF
    POP BC
    LD (PG32_ERROR),BC
    LD HL,NS32_RAW+85
    LD B,43
warning56_our_pop:
    POP DE
    LD (HL),D
    DEC HL
    LD (HL),E
    DEC HL
    DJNZ warning56_our_pop
    LD BC,(PG32_ERROR)
    PUSH BC
    POP AF
    RET
warning56_once_use:
    LD HL,(CC32_NODE+24)
    LD DE,(CC32_NODE+26)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD (CC56_ONCE_GV),HL
    LD (CC56_ONCE_GV+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_GV
    RET NZ
    LD DE,29
    ADD HL,DE
    LD A,(HL)
    OR A
    JR Z,warning56_once_first
    LD (HL),2
    XOR A
    RET
warning56_once_first:
    LD (HL),2
    LD A,28
    LD B,0
    CALL warning41_compile_enabled
    RET C
    OR A
    RET Z
    LD (CC56_ONCE_MODE),A
    ; An our declaration explicitly acknowledges the package variable.
    LD HL,(NS32_OUR_TARGET)
    LD DE,(CC32_NODE+16)
    OR A
    SBC HL,DE
    JR NZ,warning56_once_name
    LD HL,(NS32_OUR_TARGET+2)
    LD DE,(CC32_NODE+18)
    SBC HL,DE
    RET Z
warning56_once_name:
    LD HL,(CC56_ONCE_GV)
    LD DE,(CC56_ONCE_GV+2)
    CALL sv32_view
    RET C
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    LD (CC56_ONCE_NAME),HL
    LD (CC56_ONCE_NAME+2),DE
    CALL buf_length
    RET C
    LD (CC56_ONCE_NAME_LENGTH),HL
    LD (CC56_ONCE_NAME_LENGTH+2),DE
    LD (CC56_ONCE_OFFSET),HL
    LD (CC56_ONCE_OFFSET+2),DE
    ; %:: names the root stash: its canonical symbol name is empty.
    ; A trailing :: likewise has no variable component to warn about.
    XOR A
    LD (CC56_ONCE_CHAR),A
    LD A,H
    OR L
    OR D
    OR E
    RET Z
warning56_once_last_component:
    LD HL,CC56_ONCE_OFFSET
    CALL slice32_decrement_cell
    LD HL,CC56_ONCE_OFFSET
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(CC56_ONCE_NAME)
    LD DE,(CC56_ONCE_NAME+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    LD A,(HL)
    CP 58
    JR Z,warning56_once_component_start
    LD (CC56_ONCE_CHAR),A
    LD HL,(CC56_ONCE_OFFSET)
    LD DE,(CC56_ONCE_OFFSET+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,warning56_once_last_component
    JR warning56_once_first_char
warning56_once_component_start:
    LD HL,CC56_ONCE_OFFSET
    CALL source32_increment
    RET C
warning56_once_first_char:
    LD A,(CC56_ONCE_CHAR)
    CP 95
    RET Z
    CP 65
    JR C,warning56_once_ignore
    CP 91
    JR C,warning56_once_record
    CP 97
    JR C,warning56_once_ignore
    CP 123
    JR C,warning56_once_record
    CP 128
    JR NC,warning56_once_record
warning56_once_ignore:
    XOR A
    RET
warning56_once_record:
    CALL warning56_once_magic
    RET C
    OR A
    RET NZ
    LD A,1
    LD (CC56_ONCE_PENDING),A
    LD HL,(CC56_ONCE_GV)
    LD DE,(CC56_ONCE_GV+2)
    CALL sv32_view
    RET C
    LD DE,29
    ADD HL,DE
    LD (HL),1
    LD HL,(CC32_NODE+20)
    LD DE,(CC32_NODE+22)
    CALL location32_view
    RET C
    LD DE,36
    ADD HL,DE
    EX DE,HL
    LD HL,CC56_ONCE_GV
    LD BC,4
    LDIR
    LD A,(CC56_ONCE_MODE)
    LD (DE),A
    XOR A
    RET
warning56_once_finish:
    LD A,(CC56_ONCE_PENDING)
    OR A
    RET Z
    XOR A
    LD (CC56_ONCE_PENDING),A
    LD HL,CC32_SEM
    LD DE,CC41_SAVED_SEM
    LD BC,28
    LDIR
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_view
    RET C
    LD DE,8
    ADD HL,DE
    CALL named32_read_id
    LD (CC56_ONCE_VECTOR),HL
    LD (CC56_ONCE_VECTOR+2),DE
    CALL vec_length
    RET C
    LD (CC56_ONCE_LENGTH),HL
    LD (CC56_ONCE_LENGTH+2),DE
    LD HL,0
    LD (CC56_ONCE_INDEX),HL
    LD (CC56_ONCE_INDEX+2),HL
warning56_once_next:
    LD HL,(CC56_ONCE_INDEX)
    LD DE,(CC56_ONCE_LENGTH)
    OR A
    SBC HL,DE
    LD HL,(CC56_ONCE_INDEX+2)
    LD DE,(CC56_ONCE_LENGTH+2)
    SBC HL,DE
    JP NC,warning56_once_done
    LD HL,CC56_ONCE_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,CC56_ONCE_INDEX
    CALL source32_increment
    RET C
    LD HL,(CC56_ONCE_VECTOR)
    LD DE,(CC56_ONCE_VECTOR+2)
    CALL vec_read
    RET C
    LD HL,(VC_ITEM)
    LD DE,(VC_ITEM+2)
    LD (CC56_ONCE_LOCATION),HL
    LD (CC56_ONCE_LOCATION+2),DE
    CALL location32_view
    RET C
    LD DE,36
    ADD HL,DE
    LD DE,CC56_ONCE_GV
    LD BC,4
    LDIR
    LD A,(HL)
    LD (CC56_ONCE_MODE),A
    DEC HL
    LD B,4
warning56_once_clear_location:
    LD (HL),0
    DEC HL
    DJNZ warning56_once_clear_location
    LD HL,(CC56_ONCE_GV)
    LD DE,(CC56_ONCE_GV+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,warning56_once_next
    CALL sv32_view
    RET C
    LD DE,29
    ADD HL,DE
    LD A,(HL)
    CP 1
    JP NZ,warning56_once_next
    LD (HL),2
    LD HL,(CC56_ONCE_LOCATION)
    LD DE,(CC56_ONCE_LOCATION+2)
    LD A,(CC56_ONCE_MODE)
    CALL warning41_compile_begin
    RET C
    LD HL,warning56_once_prefix
    CALL warning41_compile_text
    LD HL,(CC56_ONCE_GV)
    LD DE,(CC56_ONCE_GV+2)
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    CALL named32_read_id
    LD (S32_BUFFER),HL
    LD (S32_BUFFER+2),DE
    CALL buf_length
    RET C
    LD A,H
    OR L
    DEC HL
    JR NZ,warning56_once_display_length
    DEC DE
warning56_once_display_length:
    LD (S32_LENGTH),HL
    LD (S32_LENGTH+2),DE
    LD HL,1
    LD (S32_POSITION),HL
    DEC HL
    LD (S32_POSITION+2),HL
    CALL scalar32_print_buffer_range
    RET C
    LD HL,warning56_once_suffix
    CALL warning41_compile_text
    LD HL,(CC41_DIAG_LOCATION)
    LD DE,(CC41_DIAG_LOCATION+2)
    CALL fold32_warning_location
    RET C
    CALL warning41_compile_finish
    RET C
    JP warning56_once_next
warning56_once_done:
    LD HL,CC41_SAVED_SEM
    LD DE,CC32_SEM
    LD BC,28
    LDIR
    XOR A
    RET
warning56_once_prefix:
    DB "Name ",34,0
warning56_once_suffix:
    DB 34," used only once: possible typo",0

; gv.c:gv_magicalize marks these named variables as acknowledged. Main's
; SIG/ARGVOUT differ from e.g. A::SIG. This is name metadata, not use counts.
warning56_once_magic:
    LD HL,CC56_ONCE_OFFSET
    LD DE,CC56_ONCE_START
    LD BC,4
    LDIR
    LD HL,warning56_once_magic_names
warning56_once_magic_next:
    LD A,(HL)
    OR A
    RET Z
    LD B,A
    INC HL
    LD C,(HL)
    INC HL
    PUSH HL
    PUSH BC
    LD HL,(CC56_ONCE_NAME_LENGTH)
    LD DE,(CC56_ONCE_START)
    OR A
    SBC HL,DE
    LD (CC56_ONCE_OFFSET),HL
    LD HL,(CC56_ONCE_NAME_LENGTH+2)
    LD DE,(CC56_ONCE_START+2)
    SBC HL,DE
    LD A,H
    OR L
    POP BC
    POP HL
    JR NZ,warning56_once_magic_skip
    LD DE,(CC56_ONCE_OFFSET)
    LD A,D
    OR A
    JR NZ,warning56_once_magic_skip
    LD A,E
    CP B
    JR NZ,warning56_once_magic_skip
    LD A,C
    OR A
    JR Z,warning56_once_magic_compare
    LD DE,(CC56_ONCE_START)
    LD A,D
    OR E
    JR NZ,warning56_once_magic_skip
    LD DE,(CC56_ONCE_START+2)
    LD A,D
    OR E
    JR NZ,warning56_once_magic_skip
warning56_once_magic_compare:
    PUSH HL
    PUSH BC
    LD HL,CC56_ONCE_START
    LD DE,CC56_ONCE_OFFSET
    LD BC,4
    LDIR
    POP BC
    POP HL
warning56_once_magic_byte:
    PUSH BC
    PUSH HL
    LD HL,CC56_ONCE_OFFSET
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,CC56_ONCE_OFFSET
    CALL source32_increment
    LD HL,(CC56_ONCE_NAME)
    LD DE,(CC56_ONCE_NAME+2)
    CALL buf_page
    JR C,warning56_once_magic_failed
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    LD A,(HL)
    POP HL
    POP BC
    CP (HL)
    JR NZ,warning56_once_magic_skip
    INC HL
    DJNZ warning56_once_magic_byte
    LD A,1
    OR A
    RET
warning56_once_magic_skip:
    LD E,B
    LD D,0
    ADD HL,DE
    JR warning56_once_magic_next
warning56_once_magic_failed:
    POP HL
    POP BC
    RET
warning56_once_magic_names:
    DB 3,1,"SIG",7,1,"ARGVOUT"
    DB 6,0,"EXPORT",9,0,"EXPORT_OK",11,0,"EXPORT_FAIL",11,0,"EXPORT_TAGS"
    DB 3,0,"ISA",7,0,"VERSION",0
