; Diagnostic descriptors borrow source PVs or name a ROM prototype.
; They live only until the message is complete, before a user hook runs.
; kind0 none, kind1 PV(+4), kind2 ROM enum(+1).
P56_OLD EQU 0xEAE0
P56_NEW EQU 0xEAE8
P56_OLD_POS EQU 0xEAF0
P56_NEW_POS EQU 0xEAF4
P56_DESC EQU 0xEAF8
P56_NORMAL EQU 0xEAFA
P56_SIDE EQU 0xEAFB
P56_CHAR EQU 0xEAFC
prototype56_descriptor:
    PUSH BC
    LD H,B
    LD L,C
    LD B,8
    XOR A
prototype56_descriptor_zero:
    LD (HL),A
    INC HL
    DJNZ prototype56_descriptor_zero
    LD A,(FN32_CACHE+63)
    OR A
    JR NZ,prototype56_descriptor_rom
    LD A,(FN32_CACHE+62)
    BIT 2,A
    JR Z,prototype56_descriptor_legacy
    LD HL,(FN32_CACHE)
    LD DE,(FN32_CACHE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,prototype56_descriptor_legacy
    CALL prototype56_cached
    JR C,prototype56_descriptor_error
    LD A,H
    OR L
    OR D
    OR E
    JR Z,prototype56_descriptor_legacy
    POP BC
    PUSH DE
    PUSH HL
    LD H,B
    LD L,C
    LD (HL),1
    LD DE,4
    ADD HL,DE
    POP BC
    POP DE
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    LD (HL),E
    INC HL
    LD (HL),D
    XOR A
    RET
prototype56_descriptor_legacy:
    LD A,(FN32_CACHE+24)
    BIT 1,A
    LD A,1
    JR NZ,prototype56_descriptor_rom
    LD A,(FN32_CACHE+24)
    BIT 5,A
    LD A,2
    JR NZ,prototype56_descriptor_rom
    POP BC
    XOR A
    RET
prototype56_descriptor_rom:
    POP HL
    LD (HL),2
    INC HL
    LD (HL),A
    XOR A
    RET
prototype56_descriptor_error:
    POP BC
    RET
prototype56_reset:
    LD HL,P56_OLD_POS
    LD DE,P56_OLD_POS+1
    LD BC,7
    LD (HL),0
    LDIR
    RET
; A=0 equal, 1 different; carry is a real storage error.
prototype56_compare:
    LD A,(P56_OLD)
    OR A
    JR NZ,prototype56_compare_present
    LD A,(P56_NEW)
    OR A
    RET
prototype56_compare_present:
    LD A,(P56_NEW)
    OR A
    JR Z,prototype56_different
    CALL prototype56_reset
    LD A,1
    LD (P56_NORMAL),A
prototype56_compare_next:
    XOR A
    LD (P56_SIDE),A
    CALL prototype56_next
    RET C
    LD (P56_CHAR),A
    LD A,1
    LD (P56_SIDE),A
    CALL prototype56_next
    RET C
    LD B,A
    LD A,(P56_CHAR)
    CP B
    JR NZ,prototype56_different
    OR A
    JR NZ,prototype56_compare_next
    RET
prototype56_different:
    LD A,1
    OR A
    RET
prototype56_next:
    LD A,(P56_SIDE)
    ADD A,A
    ADD A,A
    ADD A,A
    LD E,A
    LD D,0
    LD HL,P56_OLD
    ADD HL,DE
    LD (P56_DESC),HL
    LD A,(HL)
    CP 2
    JR Z,prototype56_rom_byte
    LD DE,4
    ADD HL,DE
    CALL named32_read_id
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,U51_RANGE
    LD BC,12
    LDIR
    CALL prototype56_position
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(BF_POS)
    LD DE,(U51_RANGE+8)
    OR A
    SBC HL,DE
    LD HL,(BF_POS+2)
    LD DE,(U51_RANGE+10)
    SBC HL,DE
    JR NC,prototype56_end
    LD HL,(BF_POS)
    LD DE,(U51_RANGE+4)
    ADD HL,DE
    LD (BF_POS),HL
    LD HL,(BF_POS+2)
    LD DE,(U51_RANGE+6)
    ADC HL,DE
    LD (BF_POS+2),HL
    LD HL,(U51_RANGE)
    LD DE,(U51_RANGE+2)
    CALL buf_page
    RET C
    CALL byte32_map
    LD A,(HL)
    JR prototype56_byte_ready
prototype56_rom_byte:
    INC HL
    LD A,(HL)
    DEC A
    ADD A,A
    LD E,A
    LD D,0
    LD HL,prototype56_rom_table
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    PUSH DE
    CALL prototype56_position
    LD C,(HL)
    INC HL
    LD B,(HL)
    POP HL
    ADD HL,BC
    LD A,(HL)
prototype56_byte_ready:
    OR A
    RET Z
    PUSH AF
    CALL prototype56_position
    CALL source32_increment
    POP BC
    RET C
    LD A,(P56_NORMAL)
    OR A
    LD A,B
    JR Z,prototype56_byte_return
    CALL prototype56_space
    JP Z,prototype56_next
prototype56_byte_return:
    OR A
    RET
prototype56_end:
    XOR A
    RET
prototype56_position:
    LD A,(P56_SIDE)
    ADD A,A
    ADD A,A
    LD E,A
    LD D,0
    LD HL,P56_OLD_POS
    ADD HL,DE
    RET
prototype56_tail:
    CALL prototype56_reset
    LD A,(P56_OLD)
    OR A
    JR NZ,prototype56_tail_space
    LD A,58
    CALL exception32_emit_byte
prototype56_tail_space:
    LD A,32
    CALL exception32_emit_byte
    XOR A
    LD (P56_SIDE),A
    LD A,1
    LD (P56_NORMAL),A
    CALL prototype56_print
    RET C
    LD HL,prototype56_vs
    CALL prototype56_text
    LD A,1
    LD (P56_SIDE),A
    LD A,(P56_OLD)
    OR A
    LD A,0
    JR Z,prototype56_new_normal
    INC A
prototype56_new_normal:
    LD (P56_NORMAL),A
    JP prototype56_print
prototype56_print:
    LD A,(P56_SIDE)
    OR A
    LD A,(P56_OLD)
    JR Z,prototype56_print_kind
    LD A,(P56_NEW)
prototype56_print_kind:
    OR A
    LD HL,prototype56_none
    JP Z,prototype56_text
    LD A,40
    CALL exception32_emit_byte
prototype56_print_next:
    CALL prototype56_next
    RET C
    OR A
    JR Z,prototype56_print_end
    CALL exception32_emit_byte
    JR prototype56_print_next
prototype56_print_end:
    LD A,41
    CALL exception32_emit_byte
    XOR A
    RET
prototype56_text:
    LD A,(HL)
    OR A
    RET Z
    CALL exception32_emit_byte
    INC HL
    JR prototype56_text
prototype56_rom_table:
    DW prototype56_empty,prototype56_scalar,prototype56_default
    DW prototype56_index,prototype56_substr
    DW prototype59_first
prototype59_first:
    DB "&@",0
prototype56_empty:
    DB 0
prototype56_scalar:
    DB "$",0
prototype56_default:
    DB "_",0
prototype56_index:
    DB "$$;$",0
prototype56_substr:
    DB "$$;$$",0
prototype56_none:
    DB "none",0
prototype56_vs:
    DB " vs ",0
