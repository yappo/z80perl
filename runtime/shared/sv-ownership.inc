; M9 ownership. Retain/release preserve BC, DE, HL and IX, clobber AF.
; ID 0 is program-owned undef; 1..256 are immutable program constants.
; 257..768 are pool slots. Free slots have tag FF, next ID at +2, count 0.
sv_pool_init:
    LD HL,M9_STATE_BASE
    LD DE,M9_STATE_BASE+1
    LD BC,M9_STATE_END-M9_STATE_BASE-1
    LD (HL),0
    LDIR
    JP pv_heap_init
sv_pool_slots_init:
    LD HL,0
    LD (RELEASE_HEAD),HL
    LD (RELEASE_ACTIVE),HL
    LD HL,POOL_BASE
    LD DE,POOL_BASE+1
    LD BC,POOL_END-POOL_BASE-1
    LD (HL),0
    LDIR
    LD HL,POOL_BASE
    LD DE,258
    LD BC,POOL_CAPACITY
sv_pool_init_loop:
    LD (HL),255
    INC HL
    INC HL
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    INC HL
    INC HL
    INC HL
    INC HL
    INC DE
    DEC BC
    LD A,B
    OR C
    JR NZ,sv_pool_init_loop
    LD HL,0
    LD (POOL_END-6),HL
    LD HL,257
    LD (POOL_FREE_HEAD),HL
    RET
; Validate a pool ID and calculate its address, including free slots.
sv_pool_address:
    LD DE,257
    OR A
    SBC HL,DE
    JP C,error_sv
    PUSH HL
    LD DE,POOL_CAPACITY
    OR A
    SBC HL,DE
    JP NC,error_sv
    POP HL
    LD DE,POOL_BASE
    JP m3_sv_address
; Carry means a dynamic ID; constants/undef are validated but never counted.
sv_is_dynamic:
    LD A,H
    CP 1
    JR C,sv_is_static
    JR NZ,sv_is_pool
    LD A,L
    OR A
    JR Z,sv_is_static
sv_is_pool:
    SCF
    RET
sv_is_static:
    PUSH HL
    CALL resolve_sv_raw
    POP HL
    OR A
    RET
sv_retain:
    PUSH BC
    PUSH DE
    PUSH HL
    CALL sv_is_dynamic
    JR NC,sv_owner_done
    CALL resolve_sv_raw
    LD DE,6
    ADD HL,DE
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
sv_owner_done:
    POP HL
    POP DE
    POP BC
    RET
sv_release:
    PUSH BC
    PUSH DE
    PUSH HL
    CALL sv_is_dynamic
    JR NC,sv_owner_done
    LD B,H
    LD C,L
    CALL resolve_sv_raw
    PUSH HL
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    DEC DE
    LD (HL),D
    DEC HL
    LD (HL),E
    LD A,D
    OR E
    POP HL
    JR NZ,sv_owner_done
    ; The released SV has no remaining owners. Reuse +6 for a pending link.
    PUSH HL
    LD DE,6
    ADD HL,DE
    LD DE,(RELEASE_HEAD)
    LD (HL),E
    INC HL
    LD (HL),D
    LD (RELEASE_HEAD),BC
    POP HL
    LD A,(RELEASE_ACTIVE)
    OR A
    JR NZ,sv_owner_done
    INC A
    LD (RELEASE_ACTIVE),A
sv_release_pending:
    LD HL,(RELEASE_HEAD)
    LD A,H
    OR L
    JR Z,sv_release_finished
    LD B,H
    LD C,L
    ; Pending entries intentionally have no reference count; use the checked
    ; pool address, not the resolver for live/owned values.
    CALL sv_pool_address
    PUSH HL
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (RELEASE_HEAD),DE
    LD (HL),0
    DEC HL
    LD (HL),0
    POP HL
    CALL pv_release_value
    LD (HL),255
    INC HL
    LD (HL),0
    INC HL
    LD DE,(POOL_FREE_HEAD)
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    LD (HL),0
    INC HL
    LD (HL),0
    LD (POOL_FREE_HEAD),BC
    LD HL,(POOL_LIVE)
    DEC HL
    LD (POOL_LIVE),HL
    JR sv_release_pending
sv_release_finished:
    LD (RELEASE_ACTIVE),A
    JP sv_owner_done
; Return HL=id with one owner, initialized to undef. Clobber AF,BC,DE.
sv_alloc:
    LD A,(FOLD_ACTIVE)
    OR A
    JP NZ,fold_sv_alloc
    LD HL,(POOL_FREE_HEAD)
    LD A,H
    OR L
    JP Z,sv_error_pool
    PUSH HL
    CALL sv_pool_address
    LD A,(HL)
    CP 255
    JP NZ,error_sv
    PUSH HL
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (POOL_FREE_HEAD),DE
    POP HL
    LD B,6
    XOR A
sv_alloc_zero:
    LD (HL),A
    INC HL
    DJNZ sv_alloc_zero
    LD (HL),1
    INC HL
    LD (HL),0
    LD HL,(POOL_LIVE)
    INC HL
    LD (POOL_LIVE),HL
    PUSH HL
    LD DE,(POOL_HIGH_WATER)
    OR A
    SBC HL,DE
    POP HL
    JR C,sv_alloc_done
    LD (POOL_HIGH_WATER),HL
sv_alloc_done:
    POP HL
    RET
; HL=binding operand, return address of its runtime SV ID. No allocation.
; Compile pad operands 257..384; global operands 385..512.
binding_slot:
    LD DE,ARG_BINDING
    OR A
    SBC HL,DE
    JP Z,m15_argument_slot
    ADD HL,DE
    LD DE,257
    OR A
    SBC HL,DE
    JP C,error_sv
    LD DE,128
    OR A
    SBC HL,DE
    JR C,binding_pad
    PUSH HL
    LD DE,(GLOBAL_COUNT)
    OR A
    SBC HL,DE
    JP NC,error_sv
    POP HL
    LD DE,GLOBAL_BASE+2
    JP m3_sv_address
binding_pad:
    ADD HL,DE
    PUSH HL
    LD DE,(PAD_COUNT)
    OR A
    SBC HL,DE
    JP NC,error_sv
    POP HL
    LD DE,PAD_BASE+4
    JP m3_sv_address
sv_error_pool:
    LD A,E_POOL
    LD HL,sv_msg_pool
    JP m2_fail
sv_error_refcount:
    LD A,E_REFCOUNT
    LD HL,sv_msg_refcount
    JP m2_fail
sv_msg_pool: DB "Z80 SV pool capacity error",0
sv_msg_refcount: DB "Z80 SV reference count overflow",0

; Copy a value into an ordinary mutable destination, never its ownership.
; HL=source address, DE=destination address; clobbers AF, BC, DE, HL.
sv_copy_payload:
    LD BC,6
    LDIR
    EX DE,HL
    LD DE,-5
    ADD HL,DE
    RES 7,(HL)
    RET
sv_alloc_readonly_undef:
    CALL sv_alloc
    PUSH HL
    CALL resolve_sv_raw
    INC HL
    LD (HL),128
    POP HL
    RET
