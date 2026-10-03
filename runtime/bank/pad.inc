; A runtime pad maps full binding IDs to owned SV IDs. IDs are not dense
; array indices: separate units and high-word identities need no huge holes.
; The vector keeps encountered binding keys; leaving scope sets their SV to
; zero, so repeated entry reuses the same key slot but creates a fresh SV.
; new -> owned pad SV. get/ensure/set take pad ID and C32_BINDING; set also
; takes C32_VALUE. get/ensure return a borrowed SV, never a slot pointer.
PD32_ID EQU 0xE5C0
PD32_NEW EQU 0xE5C4
PD32_UNIT EQU 0xE5C8
PD32_SCOPE EQU 0xE5CC
PD32_ERRNO EQU 0xE5D0

pad32_new:
    LD BC,8
    CALL vec_new
    RET C
    LD (C32_VECTOR),HL
    LD (C32_VECTOR+2),DE
    CALL sv32_new
    JR C,pad32_new_failed
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_PAD
    LD DE,8
    ADD HL,DE
    EX DE,HL
    LD HL,C32_VECTOR
    LD BC,4
    LDIR
    POP HL
    POP DE
    XOR A
    RET
pad32_new_failed:
    LD (PD32_ERRNO),A
    LD HL,(C32_VECTOR)
    LD DE,(C32_VECTOR+2)
    CALL vec_delete
    LD A,(PD32_ERRNO)
    SCF
    RET
pad32_load:
    LD (C32_ID),HL
    LD (C32_ID+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_PAD
    JP NZ,av32_type_error
    INC HL
    BIT 7,(HL)
    DEC HL
    JP NZ,sv32_assign_readonly
    CALL sv32_payload_id
    LD (C32_VECTOR),HL
    LD (C32_VECTOR+2),DE
    XOR A
    RET
pad32_find:
    CALL pad32_load
    RET C
    JP cv32_find_loaded
pad32_get:
    CALL pad32_find
    RET C
    LD A,(C32_FOUND)
    OR A
    JP Z,av32_absent
    LD HL,(C32_OLD_VALUE)
    LD DE,(C32_OLD_VALUE+2)
    XOR A
    RET
pad32_set:
    CALL pad32_find
    RET C
    LD A,(C32_FOUND)
    OR A
    JP Z,cv32_capture_append
pad32_set_found:
    LD HL,(C32_VALUE)
    LD DE,(C32_VALUE+2)
    CALL sv32_retain
    RET C
    LD HL,C32_BINDING
    LD DE,VC_ITEM
    LD BC,8
    LDIR
    LD HL,C32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(C32_VECTOR)
    LD DE,(C32_VECTOR+2)
    CALL vec_write
    JP C,cv32_capture_rollback
    LD HL,(C32_OLD_VALUE)
    LD DE,(C32_OLD_VALUE+2)
    JP sv32_release
pad32_ensure:
    LD (PD32_ID),HL
    LD (PD32_ID+2),DE
    CALL pad32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    CALL sv32_new
    RET C
    LD (PD32_NEW),HL
    LD (PD32_NEW+2),DE
    LD (C32_VALUE),HL
    LD (C32_VALUE+2),DE
    LD HL,(PD32_ID)
    LD DE,(PD32_ID+2)
    CALL pad32_set
    LD (PD32_ERRNO),A
    PUSH AF
    LD HL,(PD32_NEW)
    LD DE,(PD32_NEW+2)
    CALL sv32_release
    POP AF
    RET

; Release only the current unit/scope's pad owners. Escaping RVs and CV
; captures retain their SVs. No raw D-window pointer survives sv32_release.
pad32_leave:
    CALL pad32_load
    RET C
    LD HL,(C32_VECTOR)
    LD DE,(C32_VECTOR+2)
    CALL vec_length
    RET C
    LD (C32_LENGTH),HL
    LD (C32_LENGTH+2),DE
    LD HL,0
    LD (C32_INDEX),HL
    LD (C32_INDEX+2),HL
pad32_leave_loop:
    LD HL,(C32_INDEX)
    LD DE,(C32_LENGTH)
    OR A
    SBC HL,DE
    LD HL,(C32_INDEX+2)
    LD DE,(C32_LENGTH+2)
    SBC HL,DE
    JP NC,pad32_leave_done
    LD HL,C32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(C32_VECTOR)
    LD DE,(C32_VECTOR+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,C32_BINDING
    LD BC,8
    LDIR
    LD HL,(C32_VALUE)
    LD DE,(C32_VALUE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,pad32_leave_next
    LD HL,(C32_BINDING)
    LD DE,(C32_BINDING+2)
    CALL binding32_read
    RET C
    LD HL,(B32_CACHE+16)
    LD DE,(PD32_UNIT)
    OR A
    SBC HL,DE
    JR NZ,pad32_leave_next
    LD HL,(B32_CACHE+18)
    LD DE,(PD32_UNIT+2)
    OR A
    SBC HL,DE
    JR NZ,pad32_leave_next
    LD HL,(B32_CACHE+4)
    LD DE,(PD32_SCOPE)
    OR A
    SBC HL,DE
    JR NZ,pad32_leave_next
    LD HL,(B32_CACHE+6)
    LD DE,(PD32_SCOPE+2)
    OR A
    SBC HL,DE
    JR NZ,pad32_leave_next
    LD HL,C32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,C32_BINDING
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,0
    LD (VC_ITEM+4),HL
    LD (VC_ITEM+6),HL
    LD HL,(C32_VECTOR)
    LD DE,(C32_VECTOR+2)
    CALL vec_write
    RET C
    LD HL,(C32_VALUE)
    LD DE,(C32_VALUE+2)
    CALL sv32_release
    RET C
pad32_leave_next:
    LD HL,(C32_INDEX)
    INC HL
    LD (C32_INDEX),HL
    LD A,H
    OR L
    JP NZ,pad32_leave_loop
    LD HL,(C32_INDEX+2)
    INC HL
    LD (C32_INDEX+2),HL
    JP pad32_leave_loop
pad32_leave_done:
    XOR A
    RET
