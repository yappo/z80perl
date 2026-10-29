; PRINT resumes between arguments. Earlier output is not repeated, and a
; warning hook runs at the point where an undef argument is stringified.
WP41_OP EQU 0xCDA0
WP41_START EQU 0xCDA4
WP41_INDEX EQU 0xCDA8
WP41_END EQU 0xCDAC
warning41_print_resume:
    LD HL,(WP41_OP)
    LD DE,(X32_CURRENT)
    OR A
    SBC HL,DE
    JR NZ,warning41_print_fresh
    LD HL,(WP41_OP+2)
    LD DE,(X32_CURRENT+2)
    SBC HL,DE
    JR NZ,warning41_print_fresh
    LD HL,WP41_START
    LD DE,X32_START
    LD BC,4
    LDIR
    LD HL,WP41_INDEX
    LD DE,X32_INDEX
    LD BC,4
    LDIR
    LD HL,WP41_END
    LD DE,X32_END
    LD BC,4
    LDIR
    LD HL,0
    LD (WP41_OP),HL
    LD (WP41_OP+2),HL
    LD A,1
    OR A
    RET
warning41_print_fresh:
    XOR A
    RET
; Inspect the current argument without consuming it. A=1 means it was undef
; and its warning has handled (or suspended) this output position.
warning41_print_value:
    CALL scalar32_capture
    RET C
    CALL warning42_string_undef
    JR NZ,warning41_print_fresh
    LD A,82
    CALL warning41_enabled
    RET C
    OR A
    RET Z
    CP 2
    LD A,0
    JR NZ,warning41_print_mode
    INC A
warning41_print_mode:
    LD (X32_DIAG_FATAL),A
    LD A,82
    LD (WN41_CATEGORY),A
    LD HL,0
    LD (WN41_NAME),HL
    LD (WN41_NAME+2),HL
    CALL warning41_print_name
    RET C
    LD HL,X32_INDEX
    CALL run32_inc_cell
    LD HL,X32_START
    LD DE,WP41_START
    LD BC,4
    LDIR
    LD HL,X32_INDEX
    LD DE,WP41_INDEX
    LD BC,4
    LDIR
    LD HL,X32_END
    LD DE,WP41_END
    LD BC,4
    LDIR
    CALL warning41_numeric_message
    RET C
    OR A
    JR NZ,warning41_print_suspended
    LD A,0xF0
    LD (S32_PORT),A
    LD A,1
    OR A
    RET
warning41_print_suspended:
    LD A,2
    OR A
    RET
; Source-level argument roots, including MARK, are siblings below PRINT.
; An expression that is not a simple variable has no inferred variable name.
warning41_print_name:
    LD HL,(X32_INDEX)
    LD DE,(X32_START)
    OR A
    SBC HL,DE
    LD (WN41_FREEZE),HL
    LD HL,(X32_INDEX+2)
    LD DE,(X32_START+2)
    SBC HL,DE
    LD (WN41_FREEZE+2),HL
    LD HL,(X32_OP+8)
    LD DE,(X32_OP+10)
warning41_print_name_next:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL op32_view
    RET C
    LD A,(HL)
    CP 54
    JR Z,warning41_print_name_list
    CP 53
    JR Z,warning41_print_name_sibling
    PUSH HL
    LD HL,(WN41_FREEZE)
    LD DE,(WN41_FREEZE+2)
    LD A,H
    OR L
    OR D
    OR E
    POP HL
    JP Z,warning41_operand_node
    PUSH HL
    LD HL,WN41_FREEZE
    CALL slice32_decrement_cell
    POP HL
warning41_print_name_sibling:
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    JR warning41_print_name_next
warning41_print_name_list:
    LD DE,8
    ADD HL,DE
    CALL named32_read_id
    JR warning41_print_name_next
warning41_print_save:
    LD A,3
    LD (VC_ITEM+11),A
    LD HL,WP41_INDEX
    LD DE,VC_ITEM+12
    LD BC,4
    LDIR
    LD HL,WP41_START
    LD DE,VC_ITEM+16
    LD BC,4
    LDIR
    LD HL,WP41_END
    LD DE,VC_ITEM+20
    LD BC,4
    LDIR
    JP io47_print_save
warning41_print_hook_resume:
    LD HL,HK32_RESUME_OP
    LD DE,WP41_OP
    LD BC,4
    LDIR
    LD HL,HK32_RESUME_OP
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    LD HL,HK32_ROW+12
    LD DE,WP41_INDEX
    LD BC,4
    LDIR
    LD HL,HK32_ROW+16
    LD DE,WP41_START
    LD BC,4
    LDIR
    LD HL,HK32_ROW+20
    LD DE,WP41_END
    LD BC,4
    LDIR
    LD HL,HK32_VALUE
    CALL sv32_clear_owner
    RET C
    LD A,1
    OR A
    RET
