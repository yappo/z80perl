; Weak RVs use flag +3 bit4 and borrow target+8, next+12, previous+16.
; The machine list does not own its entries. No allocation or Perl callback
; occurs while links are edited. HEAD alone survives destructor restoration.
WR57_HEAD EQU 0xE170
WR57_NEXT EQU 0xE174
WR57_PREV EQU 0xE178
WR57_TARGET EQU 0xE17C

; HL=raw RV view. Preserve HL and its A-window page across neighbor views.
; Leave the weak flag set, so release_payload still skips the borrowed target.
weak57_unlink:
    PUSH HL
    IN A,(0x94)
    LD C,A
    IN A,(0x95)
    LD B,A
    PUSH BC
    LD DE,12
    ADD HL,DE
    LD DE,WR57_NEXT
    LD BC,8
    LDIR
    LD HL,(WR57_NEXT)
    LD DE,(WR57_NEXT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,weak57_unlink_previous
    CALL sv32_raw_view
    JR C,weak57_unlink_restore
    LD DE,16
    ADD HL,DE
    EX DE,HL
    LD HL,WR57_PREV
    LD BC,4
    LDIR
weak57_unlink_previous:
    LD HL,(WR57_PREV)
    LD DE,(WR57_PREV+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,weak57_unlink_head
    CALL sv32_raw_view
    JR C,weak57_unlink_restore
    LD DE,12
    ADD HL,DE
    EX DE,HL
    JR weak57_unlink_write
weak57_unlink_head:
    LD DE,WR57_HEAD
weak57_unlink_write:
    LD HL,WR57_NEXT
    LD BC,4
    LDIR
    XOR A
weak57_unlink_restore:
    EX AF,AF'
    POP BC
    LD A,C
    OUT (0x94),A
    LD A,B
    OUT (0x95),A
    POP HL
    EX AF,AF'
    RET

; HL=destination view. Called after retaining the new payload, before copy.
weak57_before_assign:
    LD A,(HL)
    CP V32_RV
    JR NZ,weak57_noop
    PUSH HL
    LD DE,3
    ADD HL,DE
    BIT 4,(HL)
    POP HL
    JP NZ,weak57_unlink
weak57_noop:
    XOR A
    RET

; The zero-refcount record is still present. DESTROY has already had the
; opportunity to resurrect it. Unlink itself first, then invalidate aliases.
weak57_before_drop:
    CALL weak57_before_assign
    RET C
    LD HL,V32_DROPPING
    LD DE,WR57_TARGET
    LD BC,4
    LDIR
    LD HL,(WR57_HEAD)
    LD DE,(WR57_HEAD+2)
weak57_drop_next:
    LD A,H
    OR L
    OR D
    OR E
    JR Z,weak57_drop_done
    CALL sv32_raw_view
    RET C
    PUSH HL
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    POP BC
    PUSH DE
    PUSH HL
    LD H,B
    LD L,C
    PUSH HL
    LD DE,8
    ADD HL,DE
    LD DE,WR57_TARGET
    LD B,4
weak57_drop_compare:
    LD A,(DE)
    CP (HL)
    JR NZ,weak57_drop_skip
    INC HL
    INC DE
    DJNZ weak57_drop_compare
    POP HL
    CALL weak57_unlink
    JR C,weak57_drop_error
    LD (HL),0
    INC HL
    INC HL
    INC HL
    RES 4,(HL)
    LD DE,5
    ADD HL,DE
    LD B,16
weak57_drop_zero:
    LD (HL),0
    INC HL
    DJNZ weak57_drop_zero
    JR weak57_drop_continue
weak57_drop_skip:
    POP HL
weak57_drop_continue:
    POP HL
    POP DE
    JR weak57_drop_next
weak57_drop_error:
    POP HL
    POP DE
    RET
weak57_drop_done:
    LD HL,(V32_DROPPING)
    LD DE,(V32_DROPPING+2)
    JP sv32_raw_view

; A weak payload never releases its referent. ALIAS uses a separate branch.
weak57_release_rv:
    PUSH HL
    LD DE,3
    ADD HL,DE
    BIT 4,(HL)
    POP HL
    JP Z,sv32_release_rv
    XOR A
    RET

; sv.c do_clean_objs removes weak references to objects without decrementing
; the target. The global traversal order is not a language guarantee.
; DE:HL is the referent; preserve it for the strong-reference path.
weak57_global_reference:
    PUSH DE
    PUSH HL
    LD HL,(DG35_SCAN)
    LD DE,(DG35_SCAN+2)
    CALL sv32_raw_view
    JR C,weak57_global_done
    PUSH HL
    LD DE,3
    ADD HL,DE
    BIT 4,(HL)
    POP HL
    JR NZ,weak57_global_clear
    XOR A
    JR weak57_global_done
weak57_global_clear:
    CALL weak57_unlink
    JR C,weak57_global_done
    LD (HL),0
    LD DE,3
    ADD HL,DE
    RES 4,(HL)
    LD DE,5
    ADD HL,DE
    LD B,16
weak57_global_zero:
    LD (HL),0
    INC HL
    DJNZ weak57_global_zero
    LD A,1
    OR A
weak57_global_done:
    POP HL
    POP DE
    RET
