; An integer token and its private compiler OP keep the 16-bit value inline.
; Materialize a readonly SV only when a reachable runtime CONST or another
; constant-evaluation operation needs one. Kind95 never reaches runops.
; Unlike interning, each published constant still has its own SV identity.
CC32_INLINE_OP EQU 0xC9D0
CC32_INLINE_VALUE EQU 0xC9D4
CC32_INLINE_FLAGS EQU 0xC9D8
CC32_INLINE_ERROR EQU 0xC9D9
O32_DRAFT_IV EQU 95

; Same return view as op32_view, converting a compiler-only integer if needed.
draft32_view:
    LD (CC32_INLINE_OP),HL
    LD (CC32_INLINE_OP+2),DE
    CALL op32_view
    RET C
    LD A,(HL)
    CP O32_DRAFT_IV
    JR Z,draft32_materialize
    XOR A
    RET
draft32_materialize:
    PUSH HL
    LD DE,2
    ADD HL,DE
    LD A,(HL)
    AND 64
    LD (CC32_INLINE_FLAGS),A
    LD DE,14
    ADD HL,DE
    LD C,(HL)
    INC HL
    LD B,(HL)
    POP HL
    CALL sv32_make_iv
    RET C
    LD (CC32_INLINE_VALUE),HL
    LD (CC32_INLINE_VALUE+2),DE
    LD (U32_VALUE),HL
    LD (U32_VALUE+2),DE
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_adopt_constant
    JR C,draft32_failed
    CALL sv32_view
    RET C
    INC HL
    LD A,(CC32_INLINE_FLAGS)
    OR (HL)
    LD (HL),A
    LD HL,(CC32_INLINE_OP)
    LD DE,(CC32_INLINE_OP+2)
    CALL op32_view
    RET C
    PUSH HL
    LD (HL),1
    INC HL
    LD (HL),0
    INC HL
    LD (HL),0
    LD DE,14
    ADD HL,DE
    EX DE,HL
    LD HL,CC32_INLINE_VALUE
    LD BC,4
    LDIR
    POP HL
    XOR A
    RET
draft32_failed:
    LD (CC32_INLINE_ERROR),A
    LD HL,(CC32_INLINE_VALUE)
    LD DE,(CC32_INLINE_VALUE+2)
    CALL sv32_release
    LD A,(CC32_INLINE_ERROR)
    SCF
    RET

; Both leaf operands have already been read and checked by the draft folder.
; The left OP is private to this expression; its original SV, if any, is not
; mutated. Disconnected OPs and token SVs remain owned until ordinary sweep.
draft32_binary_result:
    LD HL,(CC32_FOLD_IV_LEFT)
    LD DE,(CC32_FOLD_IV_RIGHT)
    LD A,(CC32_FOLD_KIND)
    CALL iv32_arithmetic
    RET C
    LD (CC32_INLINE_VALUE),HL
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    CALL draft32_dirty
    RET C
    LD (HL),O32_DRAFT_IV
    INC HL
    LD (HL),0
    INC HL
    LD (HL),64
    INC HL
    RES 6,(HL)
    DEC HL
    LD DE,14
    ADD HL,DE
    LD BC,(CC32_INLINE_VALUE)
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    LD (HL),0
    INC HL
    LD (HL),0
    LD HL,CC32_SEM+8
    LD DE,CC32_NEW_OP
    LD BC,4
    LDIR
    JP semantic32_result

; A previously prepared leaf can become a private integer draft again.
; Move the materialization frontier back to its owning vector slot.
draft32_dirty:
    PUSH HL
    LD DE,28
    ADD HL,DE
    CALL named32_read_id
    PUSH DE
    PUSH HL
    LD BC,(CC32_PREPARED_OPS)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(CC32_PREPARED_OPS+2)
    SBC HL,BC
    POP HL
    POP DE
    JR NC,draft32_dirty_done
    LD (CC32_PREPARED_OPS),HL
    LD (CC32_PREPARED_OPS+2),DE
draft32_dirty_done:
    POP HL
    XOR A
    RET
