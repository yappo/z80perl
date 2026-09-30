; An execution value stack is a private AV owning SV IDs. All positions and
; floors are u32 element counts. No CPU pointer is saved as a stack position.
; push(DE:HL stack, ST32_VALUE) retains a borrowed value; push_owned consumes
; the caller's owner only after a successful insertion. pop transfers an
; owner, peek borrows, truncate releases owners down to ST32_COUNT.
; ST32_FLOOR belongs to the active call/expression context, not to the AV.
ST32_STACK EQU 0xE4A0
ST32_VALUE EQU 0xE4A4
ST32_FLOOR EQU 0xE4A8
ST32_DISTANCE EQU 0xE4AC
ST32_COUNT EQU 0xE4B0
ST32_LENGTH EQU 0xE4B4
ST32_MODE EQU 0xE4B8
MM_E_UNDERFLOW EQU 11

stack32_push:
    XOR A
    JR stack32_push_mode
stack32_push_owned:
    LD A,1
stack32_push_mode:
    LD (ST32_MODE),A
    LD (ST32_STACK),HL
    LD (ST32_STACK+2),DE
    CALL av32_length
    RET C
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    LD HL,ST32_VALUE
    LD DE,A32_VALUE
    LD BC,4
    LDIR
    LD HL,(ST32_STACK)
    LD DE,(ST32_STACK+2)
    CALL av32_set
    RET C
    LD A,(ST32_MODE)
    OR A
    RET Z
    LD HL,(ST32_VALUE)
    LD DE,(ST32_VALUE+2)
    JP sv32_release
stack32_pop:
    LD (ST32_STACK),HL
    LD (ST32_STACK+2),DE
    CALL av32_length
    RET C
    LD BC,(ST32_FLOOR)
    OR A
    SBC HL,BC
    PUSH HL
    EX DE,HL
    LD BC,(ST32_FLOOR+2)
    SBC HL,BC
    POP DE
    JP C,stack32_underflow
    LD A,H
    OR L
    OR D
    OR E
    JP Z,stack32_underflow
    LD HL,(ST32_STACK)
    LD DE,(ST32_STACK+2)
    JP av32_pop
stack32_peek:
    LD (ST32_STACK),HL
    LD (ST32_STACK+2),DE
    CALL av32_length
    RET C
    LD BC,(ST32_DISTANCE)
    OR A
    SBC HL,BC
    LD (A32_INDEX),HL
    EX DE,HL
    LD BC,(ST32_DISTANCE+2)
    SBC HL,BC
    JP C,stack32_underflow
    EX DE,HL
    LD HL,(A32_INDEX)
    LD A,H
    OR L
    JR NZ,stack32_peek_last
    LD A,D
    OR E
    JP Z,stack32_underflow
    DEC DE
stack32_peek_last:
    DEC HL
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    LD BC,(ST32_FLOOR)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(ST32_FLOOR+2)
    SBC HL,BC
    JP C,stack32_underflow
    LD HL,(ST32_STACK)
    LD DE,(ST32_STACK+2)
    JP av32_get
stack32_truncate:
    LD (ST32_STACK),HL
    LD (ST32_STACK+2),DE
    CALL av32_length
    RET C
    LD (ST32_LENGTH),HL
    LD (ST32_LENGTH+2),DE
    LD BC,(ST32_COUNT)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(ST32_COUNT+2)
    SBC HL,BC
    JP C,mm_range
    LD HL,(ST32_COUNT)
    LD BC,(ST32_FLOOR)
    OR A
    SBC HL,BC
    LD HL,(ST32_COUNT+2)
    LD BC,(ST32_FLOOR+2)
    SBC HL,BC
    JP C,stack32_underflow
stack32_truncate_next:
    LD HL,(ST32_LENGTH)
    LD DE,(ST32_COUNT)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    JR NZ,stack32_truncate_pop
    LD HL,(ST32_LENGTH+2)
    LD DE,(ST32_COUNT+2)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    RET Z
stack32_truncate_pop:
    LD HL,(ST32_STACK)
    LD DE,(ST32_STACK+2)
    CALL av32_pop
    RET C
    CALL sv32_release
    RET C
    LD HL,(ST32_LENGTH)
    LD A,H
    OR L
    DEC HL
    LD (ST32_LENGTH),HL
    JR NZ,stack32_truncate_next
    LD HL,(ST32_LENGTH+2)
    DEC HL
    LD (ST32_LENGTH+2),HL
    JR stack32_truncate_next
stack32_underflow:
    LD A,MM_E_UNDERFLOW
    SCF
    RET
