; Compilation only. Free folded execution nodes, retain constants referenced by
; remaining OPs, units, lookahead and conservative parser semantic words.
; Runtime SV reference counts are independent of these free lists and marks.
gc_free_fragment:
    LD HL,(SEM_FIRST)
gc_free_next:
    LD DE,(SEM_ROOT)
    OR A
    SBC HL,DE
    RET Z
    ADD HL,DE
    PUSH HL
    CALL resolve_op
    PUSH HL
    POP IX
    LD (IX+0),0
    LD L,(IX+4)
    LD H,(IX+5)
    LD DE,(GC_OP_FREE)
    LD (IX+4),E
    LD (IX+5),D
    POP DE
    LD (GC_OP_FREE),DE
    JR gc_free_next

gc_new_constant:
    LD HL,(GC_SV_FREE)
    LD A,H
    OR L
    JR Z,gc_grow_constants
    PUSH HL
    CALL resolve_sv
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (GC_SV_FREE),DE
    POP HL
    JR gc_constant_slot
gc_grow_constants:
    LD HL,(IMAGE_SV_COUNT)
    INC HL
    LD DE,SV_CAPACITY+1
    OR A
    SBC HL,DE
    JP NC,m2_error_sv_capacity
    ADD HL,DE
    LD (IMAGE_SV_COUNT),HL
gc_constant_slot:
    LD (TOKEN_VALUE),HL
    LD (GC_ALLOC_ID),HL
    CALL resolve_sv
    PUSH HL
    LD B,8
    XOR A
gc_zero_constant:
    LD (HL),A
    INC HL
    DJNZ gc_zero_constant
    POP HL
    RET

gc_collect:
    LD HL,(CONST_PTR)
    LD DE,(GC_CONST_PEAK)
    OR A
    SBC HL,DE
    JR C,gc_peak_ready
    LD HL,(CONST_PTR)
    LD (GC_CONST_PEAK),HL
gc_peak_ready:
    LD HL,(TOKEN_VALUE)
    CALL gc_mark
    LD IY,OP_BASE
    LD BC,(IMAGE_OP_COUNT)
gc_mark_ops:
    LD A,B
    OR C
    JR Z,gc_units
    LD A,(IY+0)
    CP OP_CONST
    JR NZ,gc_mark_op_next
    LD L,(IY+10)
    LD H,(IY+11)
    CALL gc_mark
gc_mark_op_next:
    LD DE,OP_SIZE
    ADD IY,DE
    DEC BC
    JR gc_mark_ops
gc_units:
    LD IY,UNIT_BASE
    LD BC,(UNIT_COUNT)
gc_mark_units:
    LD A,B
    OR C
    JR Z,gc_parser
    BIT 2,(IY+1)
    JR Z,gc_mark_unit_next
    LD L,(IY+6)
    LD H,(IY+7)
    CALL gc_mark
gc_mark_unit_next:
    LD DE,8
    ADD IY,DE
    DEC BC
    JR gc_mark_units
gc_parser:
    LD IY,PARSER_BASE
gc_parser_word:
    PUSH IY
    POP HL
    LD DE,(PARSER_SP)
    OR A
    SBC HL,DE
    JR NC,gc_sweep
    LD L,(IY+0)
    LD H,(IY+1)
    CALL gc_mark
    INC IY
    INC IY
    JR gc_parser_word
gc_sweep:
    LD IY,SV_BASE
    LD BC,1
gc_sweep_next:
    LD HL,(IMAGE_SV_COUNT)
    OR A
    SBC HL,BC
    JR C,gc_compact
    LD A,(IY+0)
    CP 255
    JR Z,gc_sweep_skip
    LD A,(IY+7)
    OR A
    JR Z,gc_unused
    LD (IY+7),0
    JR gc_sweep_skip
gc_unused:
    LD (IY+0),255
    LD HL,(GC_SV_FREE)
    LD (IY+6),L
    LD (IY+7),H
    LD (GC_SV_FREE),BC
gc_sweep_skip:
    LD DE,8
    ADD IY,DE
    INC BC
    JR gc_sweep_next
; Borrowed possible constant ID; preserve BC/IY. Marks never change readonly.
gc_mark:
    LD A,H
    OR L
    RET Z
    LD DE,(IMAGE_SV_COUNT)
    OR A
    SBC HL,DE
    JR C,gc_mark_valid
    RET NZ
gc_mark_valid:
    ADD HL,DE
    CALL resolve_sv
    LD A,(HL)
    CP 255
    RET Z
    LD DE,7
    ADD HL,DE
    LD (HL),1
    RET

; Non-empty static PVs are allocated separately. Compact by old address,
; not SV ID order, since reclaimed IDs can point at newer strings.
gc_compact:
    LD HL,CONST_BASE
    LD (GC_PV_CURSOR),HL
    LD (GC_PV_DEST),HL
gc_compact_next:
    LD HL,CONST_END
    LD (GC_PV_BEST),HL
    LD HL,0
    LD (GC_PV_ID),HL
    LD IY,SV_BASE
    LD BC,1
gc_find_pv:
    LD HL,(IMAGE_SV_COUNT)
    OR A
    SBC HL,BC
    JR C,gc_move_pv
    LD A,(IY+0)
    CP SV_PV
    JR NZ,gc_find_next
    LD A,(IY+4)
    OR (IY+5)
    JR Z,gc_find_next
    LD L,(IY+2)
    LD H,(IY+3)
    LD DE,(GC_PV_CURSOR)
    OR A
    SBC HL,DE
    JR C,gc_find_next
    ADD HL,DE
    LD DE,(GC_PV_BEST)
    OR A
    SBC HL,DE
    JR NC,gc_find_next
    ADD HL,DE
    LD (GC_PV_BEST),HL
    LD (GC_PV_ID),BC
gc_find_next:
    LD DE,8
    ADD IY,DE
    INC BC
    JR gc_find_pv
gc_move_pv:
    LD HL,(GC_PV_ID)
    LD A,H
    OR L
    JR Z,gc_compact_done
    CALL resolve_sv
    PUSH HL
    POP IX
    LD C,(IX+4)
    LD B,(IX+5)
    LD HL,(GC_PV_BEST)
    PUSH HL
    ADD HL,BC
    LD (GC_PV_CURSOR),HL
    LD DE,(GC_PV_DEST)
    LD (IX+2),E
    LD (IX+3),D
    POP HL
    LDIR
    LD (GC_PV_DEST),DE
    JP gc_compact_next
gc_compact_done:
    LD HL,(GC_PV_DEST)
    LD (CONST_PTR),HL
    RET
