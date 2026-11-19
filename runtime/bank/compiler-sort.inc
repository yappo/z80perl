; Recognize exactly ENTER, global a, global b, numeric/string comparison,
; list capture, LEAVE. All other blocks retain ordinary runops evaluation.
; The compiler has already resolved each binding; lexical names cannot match
; these global IDs. Modes: 0 block, 1 numeric, 2 numeric reverse,
; 3 string, 4 string reverse. No evaluation runs on the build host.
; Keep these beside the list-production scratch. C9BC is the compiler's
; persistent diagnostic-vector owner; a binding ID must never overwrite it.
CC32_SORT_MODE EQU 0xC534
CC32_SORT_LEFT EQU 0xC538
CC32_SORT_RIGHT EQU 0xC53C
compiler32_sort_mode:
    XOR A
    LD (CC32_SORT_MODE),A
    LD A,(CC32_LIST_MODE)
    CP 2
    JP NZ,compiler32_sort_generic
    LD HL,(CC32_LIST_BODY)
    LD DE,(CC32_LIST_BODY+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,compiler32_sort_enter
    LD A,3
    LD (CC32_SORT_MODE),A
    XOR A
    RET
compiler32_sort_enter:
    CALL op32_view
    RET C
    LD A,(HL)
    CP 15
    JR NZ,compiler32_sort_generic
    CALL compiler32_sort_next
    RET C
    LD A,(HL)
    CP 4
    JR NZ,compiler32_sort_generic
    PUSH HL
    LD DE,16
    ADD HL,DE
    LD DE,CC32_SORT_LEFT
    LD BC,4
    LDIR
    POP HL
    CALL compiler32_sort_next
    RET C
    LD A,(HL)
    CP 4
    JR NZ,compiler32_sort_generic
    PUSH HL
    LD DE,16
    ADD HL,DE
    LD DE,CC32_SORT_RIGHT
    LD BC,4
    LDIR
    POP HL
    CALL compiler32_sort_next
    RET C
    LD A,(HL)
    CP 40
    LD B,1
    JR Z,compiler32_sort_compare
    CP 47
    JR NZ,compiler32_sort_generic
    LD B,3
compiler32_sort_compare:
    LD A,B
    LD (CC32_SORT_MODE),A
    CALL compiler32_sort_next
    RET C
    LD A,(HL)
    CP 94
    JR NZ,compiler32_sort_generic
    CALL compiler32_sort_next
    RET C
    LD A,(HL)
    CP 16
    JR NZ,compiler32_sort_generic
    LD DE,4
    ADD HL,DE
    LD A,(HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    JR NZ,compiler32_sort_generic
    LD HL,CC32_SORT_LEFT
    LD DE,CC32_LIST_BIND_A
    CALL compiler32_sort_match
    JR NZ,compiler32_sort_reverse
    LD HL,CC32_SORT_RIGHT
    LD DE,CC32_LIST_BIND_B
    CALL compiler32_sort_match
    JR NZ,compiler32_sort_generic
    XOR A
    RET
compiler32_sort_reverse:
    LD HL,CC32_SORT_LEFT
    LD DE,CC32_LIST_BIND_B
    CALL compiler32_sort_match
    JR NZ,compiler32_sort_generic
    LD HL,CC32_SORT_RIGHT
    LD DE,CC32_LIST_BIND_A
    CALL compiler32_sort_match
    JR NZ,compiler32_sort_generic
    LD HL,CC32_SORT_MODE
    INC (HL)
    XOR A
    RET
compiler32_sort_generic:
    XOR A
    LD (CC32_SORT_MODE),A
    RET
compiler32_sort_match:
    LD B,4
compiler32_sort_match_byte:
    LD A,(DE)
    CP (HL)
    RET NZ
    INC HL
    INC DE
    DJNZ compiler32_sort_match_byte
    RET
compiler32_sort_next:
    LD DE,4
    ADD HL,DE
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD H,B
    LD L,C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,mm_range
    JP op32_view
