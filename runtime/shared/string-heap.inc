; ABI 10 immutable PV buffers. Physical blocks: size:u16, owners:u16, bytes.
; owners counts SV objects, not individual stack references to the same SV.
pv_heap_init:
    LD HL,M10_STATE_BASE
    LD DE,M10_STATE_BASE+1
    LD BC,M10_STATE_END-M10_STATE_BASE-1
    LD (HL),0
    LDIR
    JP m11_init
pv_storage_init:
    LD HL,HEAP_CAPACITY
    LD (HEAP_BASE),HL
    LD HL,0
    LD (HEAP_BASE+2),HL
    RET
; HL=payload, carry iff it points into the dynamic heap. Preserve HL,BC.
pv_is_dynamic:
    PUSH HL
    LD DE,HEAP_BASE
    OR A
    SBC HL,DE
    JR C,pv_static
    LD DE,HEAP_CAPACITY
    OR A
    SBC HL,DE
    JR NC,pv_static
    POP HL
    SCF
    RET
pv_static:
    POP HL
    OR A
    RET
; HL=payload -> header address. Validate physical block identity and owners.
pv_header:
    LD DE,4
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,HEAP_BASE
pv_header_scan:
    PUSH HL
    OR A
    SBC HL,BC
    POP HL
    JR Z,pv_header_found
    JP NC,error_string
    LD E,(HL)
    INC HL
    LD D,(HL)
    DEC HL
    LD A,D
    OR E
    JP Z,error_string
    ADD HL,DE
    JP C,error_string
    LD DE,HEAP_END
    PUSH HL
    OR A
    SBC HL,DE
    POP HL
    JP NC,error_string
    JR pv_header_scan
pv_header_found:
    PUSH HL
    INC HL
    INC HL
    LD A,(HL)
    INC HL
    OR (HL)
    POP HL
    JP Z,error_string
    RET
; SV address in HL; preserve BC,DE,HL,IX. Const PV bytes need no count.
pv_retain_value:
    PUSH BC
    PUSH DE
    PUSH HL
    LD A,(HL)
    CP SV_RV
    JP Z,m18_retain_rv
    CP SV_CODE
    JR Z,pv_retain_payload
    CP SV_PV
    JR NZ,pv_owner_done
pv_retain_payload:
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL pv_is_dynamic
    JR NC,pv_owner_done
    CALL pv_header
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC DE
    LD A,D
    OR E
    JP Z,sv_error_refcount
    LD (HL),D
    DEC HL
    LD (HL),E
pv_owner_done:
    POP HL
    POP DE
    POP BC
    RET
pv_release_value:
    PUSH BC
    PUSH DE
    PUSH HL
    LD A,(HL)
    CP SV_SUBSTR
    JP Z,m19_release_alias
    CP SV_RV
    JP Z,m18_release_rv
    CP SV_HALIAS
    JP Z,m17_release_alias
    CP SV_HV
    JP Z,m14_release_array
    CP SV_ALIAS
    JP Z,m15_release_alias
    CP SV_AV
    JP Z,m14_release_array
    CP SV_CODE
    JP Z,m12_release_code_value
    CP SV_PV
    JR NZ,pv_owner_done
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL pv_is_dynamic
    JR NC,pv_owner_done
    CALL pv_header
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    DEC DE
    LD (HL),D
    DEC HL
    LD (HL),E
    LD A,D
    OR E
    JR NZ,pv_owner_done
    LD HL,(HEAP_USED)
    OR A
    SBC HL,BC
    LD (HEAP_USED),HL
    LD HL,(HEAP_LIVE)
    DEC HL
    LD (HEAP_LIVE),HL
    CALL pv_coalesce
    JR pv_owner_done
; Coalesce adjacent free blocks in physical order. No free-list links needed.
pv_coalesce:
    LD HL,HEAP_BASE
pv_coalesce_scan:
    LD (HEAP_CURSOR),HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD HL,(HEAP_CURSOR)
    ADD HL,BC
    PUSH HL
    LD A,D
    OR E
    JR NZ,pv_coalesce_next
    LD DE,HEAP_END
    OR A
    SBC HL,DE
    JR Z,pv_coalesce_end
    POP HL
    PUSH HL
    INC HL
    INC HL
    LD A,(HL)
    INC HL
    OR (HL)
    JR NZ,pv_coalesce_next
    POP HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD H,B
    LD L,C
    ADD HL,DE
    EX DE,HL
    LD HL,(HEAP_CURSOR)
    LD (HL),E
    INC HL
    LD (HL),D
    DEC HL
    JR pv_coalesce_scan
pv_coalesce_next:
    POP HL
    LD DE,HEAP_END
    PUSH HL
    OR A
    SBC HL,DE
    POP HL
    RET Z
    JR pv_coalesce_scan
pv_coalesce_end:
    POP HL
    RET
; BC=length -> HL=owned payload. Empty strings use the program's empty slice.
; Clobbers AF,BC,DE. On failure the interpreter stops without unwinding.
pv_alloc:
    LD A,(FOLD_ACTIVE)
    OR A
    JP NZ,fold_pv_alloc
    LD A,B
    OR C
    JP Z,pv_alloc_empty
    LD H,B
    LD L,C
    LD DE,HEAP_MAX_STRING+1
    OR A
    SBC HL,DE
    JP NC,pv_error_capacity
    LD H,B
    LD L,C
    LD DE,4
    ADD HL,DE
    LD (HEAP_REQUEST),HL
    LD HL,HEAP_BASE
pv_alloc_scan:
    LD (HEAP_CURSOR),HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD A,(HL)
    INC HL
    OR (HL)
    JR NZ,pv_alloc_next
    LD H,B
    LD L,C
    LD DE,(HEAP_REQUEST)
    OR A
    SBC HL,DE
    JR C,pv_alloc_next
    ; HL=remainder. Split only when another useful block (header+byte) fits.
    PUSH HL
    LD DE,5
    OR A
    SBC HL,DE
    POP HL
    JR C,pv_alloc_whole
    PUSH HL
    LD HL,(HEAP_CURSOR)
    LD DE,(HEAP_REQUEST)
    ADD HL,DE
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    LD (HL),0
    INC HL
    LD (HL),0
    LD BC,(HEAP_REQUEST)
pv_alloc_whole:
    LD HL,(HEAP_CURSOR)
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    LD (HL),1
    INC HL
    LD (HL),0
    INC HL
    PUSH HL
    LD HL,(HEAP_USED)
    ADD HL,BC
    LD (HEAP_USED),HL
    PUSH HL
    LD DE,(HEAP_HIGH_WATER)
    OR A
    SBC HL,DE
    POP HL
    JR C,pv_alloc_peak_done
    LD (HEAP_HIGH_WATER),HL
pv_alloc_peak_done:
    LD HL,(HEAP_LIVE)
    INC HL
    LD (HEAP_LIVE),HL
    POP HL
    RET
pv_alloc_next:
    LD HL,(HEAP_CURSOR)
    ADD HL,BC
    LD DE,HEAP_END
    PUSH HL
    OR A
    SBC HL,DE
    POP HL
    JR NC,pv_error_capacity
    JR pv_alloc_scan
pv_alloc_empty:
    LD HL,CONST_BASE
    RET
pv_error_capacity:
    LD A,E_HEAP
    LD HL,pv_msg_capacity
    JP m2_fail
pv_msg_capacity: DB "Z80 string heap capacity error",0
