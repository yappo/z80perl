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
    CALL stack32_is_active
    JP Z,stack32_direct_push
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
    CALL stack32_is_active
    JP Z,stack32_direct_pop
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
    CALL stack32_is_active
    JP Z,stack32_direct_peek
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
    CALL stack32_is_active
    JP Z,stack32_direct_truncate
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

; B8 private execution stack. The public AV/vector layout remains published.
; Window 8 belongs to this stack during exec32_run; other runtime helpers use
; windows 5/6/7/9/A/B/D and must not select window 8. C holds this context's
; physical views; no pointer survives deletion or a generic vector mutation.
ST32_ACTIVE EQU 0xE4B9
ST32_VALID EQU 0xC600
ST32_DATA_VALID EQU 0xC601
ST32_VECTOR EQU 0xC604
ST32_VECTOR_PAGE EQU 0xC608
ST32_VECTOR_OFFSET EQU 0xC60A
ST32_SIZE EQU 0xC60C
ST32_CAPACITY EQU 0xC610
ST32_BUFFER EQU 0xC614
ST32_DATA_KEY EQU 0xC618
ST32_DATA_PAGE EQU 0xC61C
ST32_DATA_BASE EQU 0xC61E
ST32_INDEX EQU 0xC620
ST32_BYTE_INDEX EQU 0xC624

; Z means the active execution's private stack. DE:HL is preserved.
stack32_is_active:
    LD A,(ST32_ACTIVE)
    OR A
    JR Z,stack32_not_active
    LD A,(0xC004)
    CP L
    RET NZ
    LD A,(0xC005)
    CP H
    RET NZ
    LD A,(0xC006)
    CP E
    RET NZ
    LD A,(0xC007)
    CP D
    RET
stack32_not_active:
    LD A,1
    OR A
    RET
stack32_enter:
    XOR A
    LD (ST32_VALID),A
    LD (ST32_DATA_VALID),A
    INC A
    LD (ST32_ACTIVE),A
    RET
; Dedicated buffer pages are allocated lazily, not at context creation.
stack32_new:
    CALL av32_new
    RET C
    LD (ST32_STACK),HL
    LD (ST32_STACK+2),DE
    CALL av32_load
    RET C
    LD HL,(A32_VECTOR)
    LD DE,(A32_VECTOR+2)
    LD (VC_ID),HL
    LD (VC_ID+2),DE
    CALL vec_load
    RET C
    LD A,1
    LD (VC_CACHE+14),A
    CALL vec_save
    RET C
    LD HL,(ST32_STACK)
    LD DE,(ST32_STACK+2)
    XOR A
    RET
stack32_prepare:
    LD A,(ST32_VALID)
    OR A
    RET NZ
    LD HL,(0xC004)
    LD DE,(0xC006)
    CALL av32_mutable
    RET C
    LD HL,(A32_VECTOR)
    LD DE,(A32_VECTOR+2)
    LD (ST32_VECTOR),HL
    LD (ST32_VECTOR+2),DE
    LD (VC_ID),HL
    LD (VC_ID+2),DE
    PUSH IX
    LD IX,VC_NAMESPACE
    CALL id_get
    POP IX
    RET C
    LD (ST32_VECTOR_PAGE),HL
    LD (ST32_VECTOR_OFFSET),DE
    CALL vec_load
    RET C
    LD HL,VC_CACHE
    LD DE,ST32_SIZE
    LD BC,12
    LDIR
    XOR A
    LD (ST32_DATA_VALID),A
    INC A
    LD (ST32_VALID),A
    XOR A
    RET
; Commit length to the live vector record, without another ID resolution.
stack32_publish:
    LD HL,(ST32_VECTOR_PAGE)
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,(ST32_VECTOR_OFFSET)
    LD DE,0xD000
    ADD HL,DE
    EX DE,HL
    LD HL,ST32_SIZE
    LD BC,4
    LDIR
    XOR A
    RET
; ST32_INDEX in the allocated capacity -> selected window8 address in HL.
; A cache hit performs no selector IN or OUT. Other windows may be remapped.
stack32_address:
    LD A,(ST32_INDEX+3)
    AND 0xC0
    JP NZ,buf_overflow
    LD HL,(ST32_INDEX)
    ADD HL,HL
    ADD HL,HL
    LD (ST32_BYTE_INDEX),HL
    ; u32 element index / 1024: drop the first byte, then shift twice.
    LD HL,(ST32_INDEX+1)
    LD A,(ST32_INDEX+3)
    LD E,A
    LD D,0
    SRL E
    RR H
    RR L
    SRL E
    RR H
    RR L
    LD A,(ST32_DATA_VALID)
    OR A
    JR Z,stack32_resolve_page
    LD BC,(ST32_DATA_KEY)
    OR A
    SBC HL,BC
    JR NZ,stack32_resolve_page
    EX DE,HL
    LD BC,(ST32_DATA_KEY+2)
    OR A
    SBC HL,BC
    JR NZ,stack32_resolve_page
    JR stack32_address_ready
stack32_resolve_page:
    LD HL,(ST32_INDEX+1)
    LD A,(ST32_INDEX+3)
    LD E,A
    LD D,0
    SRL E
    RR H
    RR L
    SRL E
    RR H
    RR L
    LD (ST32_DATA_KEY),HL
    LD (ST32_DATA_KEY+2),DE
    LD HL,(ST32_INDEX)
    LD DE,(ST32_INDEX+2)
    ADD HL,HL
    RL E
    RL D
    ADD HL,HL
    RL E
    RL D
    LD (BF_POS),HL
    LD (BF_POS+2),DE
    LD HL,(ST32_BUFFER)
    LD DE,(ST32_BUFFER+2)
    CALL buf_page
    RET C
    LD (ST32_DATA_PAGE),HL
    LD A,L
    OUT (0x90),A
    LD A,H
    OUT (0x91),A
    LD HL,(ST32_BYTE_INDEX)
    LD A,H
    AND 15
    LD H,A
    EX DE,HL
    OR A
    SBC HL,DE
    LD (ST32_DATA_BASE),HL
    LD A,1
    LD (ST32_DATA_VALID),A
stack32_address_ready:
    LD HL,(ST32_BYTE_INDEX)
    LD A,H
    AND 15
    LD H,A
    LD DE,(ST32_DATA_BASE)
    ADD HL,DE
    LD DE,0x8000
    ADD HL,DE
    XOR A
    RET
stack32_direct_length:
    CALL stack32_prepare
    RET C
    LD HL,(ST32_SIZE)
    LD DE,(ST32_SIZE+2)
    XOR A
    RET
stack32_direct_push:
    CALL stack32_prepare
    RET C
    ; Check the input without taking an owner on an owned push.
    LD HL,(ST32_VALUE)
    LD DE,(ST32_VALUE+2)
    LD A,(ST32_MODE)
    OR A
    JR NZ,stack32_push_owned_check
    CALL sv32_retain
    RET C
    JR stack32_push_capacity
stack32_push_owned_check:
    CALL sv32_view
    RET C
stack32_push_capacity:
    LD HL,ST32_SIZE
    LD DE,ST32_INDEX
    LD BC,4
    LDIR
    LD HL,(ST32_SIZE)
    LD DE,(ST32_SIZE+2)
    INC HL
    LD A,H
    OR L
    JR NZ,stack32_push_count
    INC DE
    LD A,D
    OR E
    JP Z,stack32_push_overflow
stack32_push_count:
    LD (VC_COUNT),HL
    LD (VC_COUNT+2),DE
    LD BC,(ST32_CAPACITY)
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    EX DE,HL
    LD DE,(ST32_CAPACITY+2)
    SBC HL,DE
    JR C,stack32_push_room
    LD A,H
    OR L
    OR B
    OR C
    JR Z,stack32_push_room
    LD HL,(ST32_VECTOR)
    LD DE,(ST32_VECTOR+2)
    CALL vec_resize
    JP C,stack32_push_failed
    ; The generic grow operation invalidated our physical/buffer view and
    ; published count. Restore the previous count before direct publication.
    CALL stack32_prepare
    JP C,stack32_push_failed
    LD HL,ST32_INDEX
    LD DE,ST32_SIZE
    LD BC,4
    LDIR
    CALL stack32_publish
stack32_push_room:
    CALL stack32_address
    JR C,stack32_push_failed
    EX DE,HL
    LD HL,ST32_VALUE
    LD BC,4
    LDIR
    LD HL,ST32_SIZE
    CALL stack32_increment
    JP stack32_publish
stack32_push_overflow:
    LD A,MM_E_OVERFLOW
stack32_push_failed:
    PUSH AF
    LD A,(ST32_MODE)
    OR A
    JR NZ,stack32_push_failed_return
    LD HL,(ST32_VALUE)
    LD DE,(ST32_VALUE+2)
    CALL sv32_release
stack32_push_failed_return:
    POP AF
    SCF
    RET
stack32_increment:
    INC (HL)
    RET NZ
    INC HL
    INC (HL)
    RET NZ
    INC HL
    INC (HL)
    RET NZ
    INC HL
    INC (HL)
    RET
stack32_direct_pop:
    CALL stack32_direct_length
    RET C
    LD BC,(ST32_FLOOR)
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    EX DE,HL
    LD DE,(ST32_FLOOR+2)
    SBC HL,DE
    JP C,stack32_underflow
    LD A,H
    OR L
    OR B
    OR C
    JP Z,stack32_underflow
    LD HL,(ST32_SIZE)
    LD DE,(ST32_SIZE+2)
    LD A,H
    OR L
    DEC HL
    JR NZ,stack32_pop_index
    DEC DE
stack32_pop_index:
    LD (ST32_INDEX),HL
    LD (ST32_INDEX+2),DE
    CALL stack32_address
    RET C
    LD DE,ST32_VALUE
    LD BC,4
    LDIR
    LD HL,(ST32_BYTE_INDEX)
    LD A,H
    AND 15
    LD H,A
    LD DE,(ST32_DATA_BASE)
    ADD HL,DE
    LD DE,0x8000
    ADD HL,DE
    LD (HL),0
    INC HL
    LD (HL),0
    INC HL
    LD (HL),0
    INC HL
    LD (HL),0
    LD HL,ST32_INDEX
    LD DE,ST32_SIZE
    LD BC,4
    LDIR
    CALL stack32_publish
    LD HL,(ST32_VALUE)
    LD DE,(ST32_VALUE+2)
    XOR A
    RET
stack32_direct_peek:
    CALL stack32_direct_length
    RET C
    LD BC,(ST32_DISTANCE)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(ST32_DISTANCE+2)
    SBC HL,BC
    JP C,stack32_underflow
    EX DE,HL
    LD A,H
    OR L
    OR D
    OR E
    JP Z,stack32_underflow
    LD A,H
    OR L
    DEC HL
    JR NZ,stack32_peek_index
    DEC DE
stack32_peek_index:
    LD (ST32_INDEX),HL
    LD (ST32_INDEX+2),DE
    LD BC,(ST32_FLOOR)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(ST32_FLOOR+2)
    SBC HL,BC
    JP C,stack32_underflow
    JP stack32_read_index
; AV reads of the private stack bypass the AV/vector/buffer lookup chain.
stack32_direct_get:
    CALL stack32_direct_length
    RET C
    LD BC,(A32_INDEX)
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    EX DE,HL
    LD DE,(A32_INDEX+2)
    SBC HL,DE
    JP C,av32_absent
    LD A,H
    OR L
    OR B
    OR C
    JP Z,av32_absent
    LD HL,A32_INDEX
    LD DE,ST32_INDEX
    LD BC,4
    LDIR
stack32_read_index:
    CALL stack32_address
    RET C
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD A,(HL)
    INC HL
    LD H,(HL)
    LD L,A
    EX DE,HL
    XOR A
    RET
stack32_direct_truncate:
    CALL stack32_direct_length
    RET C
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
stack32_direct_drop:
    CALL stack32_direct_length
    RET C
    LD BC,(ST32_COUNT)
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    EX DE,HL
    LD DE,(ST32_COUNT+2)
    SBC HL,DE
    LD A,H
    OR L
    OR B
    OR C
    RET Z
    CALL stack32_direct_pop
    RET C
    CALL sv32_release
    RET C
    JR stack32_direct_drop
