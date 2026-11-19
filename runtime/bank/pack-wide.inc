; l/L/N/V use four bytes, q/Q eight. The virtual machine's native order
; is little endian; N is explicitly big endian. No host integer encoding.
; Operation-local scratch overlaps sprintf/readline, never their execution.
P59_VALUE EQU 0xCE18
P59_WIDTH EQU 0xCE20
P59_INDEX EQU 0xCE21
pack59_wide:
    LD A,(PB32_MODE)
    OR A
    JP NZ,unpack59_wide
pack59_next:
    LD A,(FM32_STAR)
    CP 2
    JR NZ,pack59_count
    CALL format32_arg_end
    JP Z,pack32_next
    JR pack59_value
pack59_count:
    LD HL,FM32_COUNT
    CALL format32_dec
    JP Z,pack32_next
pack59_value:
    CALL format32_arg
    RET C
    CALL n39_integer
    RET C
    LD HL,N39_R
    LD DE,P59_VALUE
    LD BC,8
    LDIR
    CALL pack59_width
pack59_byte:
    CALL pack59_address
    LD A,(HL)
    CALL format32_put
    RET C
    CALL pack59_advance
    JR NZ,pack59_byte
    JR pack59_next
pack59_width:
    LD B,4
    LD A,(PB32_KIND)
    CP 113
    JR Z,pack59_eight
    CP 81
    JR NZ,pack59_width_ready
pack59_eight:
    LD B,8
pack59_width_ready:
    LD A,B
    LD (P59_WIDTH),A
    XOR A
    LD (P59_INDEX),A
    RET
pack59_address:
    LD A,(P59_INDEX)
    LD B,A
    LD A,(PB32_KIND)
    CP 78
    LD A,B
    JR NZ,pack59_address_ready
    XOR 3
pack59_address_ready:
    LD L,A
    LD H,0
    LD DE,P59_VALUE
    ADD HL,DE
    RET
pack59_advance:
    LD HL,P59_INDEX
    INC (HL)
    LD A,(P59_WIDTH)
    CP (HL)
    RET
unpack59_wide:
    CALL pack59_width
    CALL unpack32_remaining
    LD HL,(PB32_LEFT+2)
    LD A,H
    OR L
    JR NZ,unpack59_count
    LD HL,(PB32_LEFT)
    LD A,H
    OR A
    JR NZ,unpack59_count
    LD A,(P59_WIDTH)
    LD B,A
    LD A,L
    CP B
    JP C,pack32_next
unpack59_count:
    LD A,(FM32_STAR)
    CP 2
    JR Z,unpack59_value
    LD HL,FM32_COUNT
    CALL format32_dec
    JP Z,pack32_next
unpack59_value:
    LD HL,P59_VALUE
    CALL u64_zero
unpack59_byte:
    CALL format32_item_get
    RET C
    PUSH AF
    CALL pack59_address
    POP AF
    LD (HL),A
    CALL pack59_advance
    JR NZ,unpack59_byte
    LD A,(PB32_KIND)
    CP 108
    JR NZ,unpack59_copy
    LD A,(P59_VALUE+3)
    RLCA
    SBC A,A
    LD HL,P59_VALUE+4
    LD B,4
unpack59_extend:
    LD (HL),A
    INC HL
    DJNZ unpack59_extend
unpack59_copy:
    LD HL,P59_VALUE
    LD DE,N39_R
    LD BC,8
    LDIR
    XOR A
    LD (N39_R+8),A
    LD A,(PB32_KIND)
    CP 81
    JR NZ,unpack59_publish
    LD A,(N39_R+7)
    RLCA
    JR NC,unpack59_publish
    LD A,1
    LD (N39_R+8),A
unpack59_publish:
    CALL n39_make
    RET C
    CALL run32_push_owned
    RET C
    LD A,(PB32_WANT)
    OR A
    RET Z
    JP unpack59_wide
