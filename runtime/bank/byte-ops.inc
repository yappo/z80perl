; Scratch lives in the current execution page. Input ranges are borrowed
; from handler-owned LEFT/RIGHT; EXTRA owns the unpublished output PV.
BY32_LEFT EQU 0xCF00
BY32_RIGHT EQU 0xCF0C
BY32_LENGTH EQU 0xCF18
BY32_INDEX EQU 0xCF1C
BY32_BYTE EQU 0xCF20
BY32_MODE EQU 0xCF21
BY32_NUMBER EQU 0xCF22
BY32_BUFFER EQU 0xCF24
BY32_CAPACITY EQU 0xCF28
BY32_DEST EQU 0xCF2C
BY32_RANGE EQU 0xCF30

byte32_binary:
    CALL run32_pop_right
    RET C
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    LD (BY32_MODE),A
    LD HL,S32_CACHE+8
    LD DE,BY32_RIGHT
    LD BC,12
    LDIR
    CALL run32_pop_left
    RET C
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_PV
    JR NZ,byte32_numeric
    LD A,(BY32_MODE)
    CP V32_PV
    JR NZ,byte32_numeric
    LD HL,S32_CACHE+8
    LD DE,BY32_LEFT
    LD BC,12
    LDIR
    LD HL,BY32_LEFT+8
    LD DE,BY32_LENGTH
    LD BC,4
    LDIR
    LD HL,(BY32_LENGTH)
    LD DE,(BY32_RIGHT+8)
    OR A
    SBC HL,DE
    LD HL,(BY32_LENGTH+2)
    LD DE,(BY32_RIGHT+10)
    SBC HL,DE
    LD B,0
    RL B
    LD A,(X32_OP)
    CP 115
    JR Z,byte32_min_length
    LD A,B
    OR A
    JR Z,byte32_string_start
    JR byte32_right_length
byte32_min_length:
    LD A,B
    OR A
    JR NZ,byte32_string_start
byte32_right_length:
    LD HL,BY32_RIGHT+8
    LD DE,BY32_LENGTH
    LD BC,4
    LDIR
    JR byte32_string_start
byte32_numeric:
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL scalar32_number
    RET C
    LD (BY32_NUMBER),HL
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL scalar32_number
    RET C
    LD DE,(BY32_NUMBER)
    LD A,(X32_OP)
    CALL byte32_integer
    JP run32_number
byte32_integer:
    CP 119
    JR NC,byte32_shift
    CP 118
    JR Z,byte32_complement
    LD B,A
    LD A,L
    CP A
    LD A,B
    CP 115
    JR Z,byte32_and
    CP 116
    JR Z,byte32_or
    LD A,L
    XOR E
    LD L,A
    LD A,H
    XOR D
    LD H,A
    XOR A
    RET
byte32_and:
    LD A,L
    AND E
    LD L,A
    LD A,H
    AND D
    LD H,A
    XOR A
    RET
byte32_or:
    LD A,L
    OR E
    LD L,A
    LD A,H
    OR D
    LD H,A
    XOR A
    RET
byte32_complement:
    LD A,L
    CPL
    LD L,A
    LD A,H
    CPL
    LD H,A
    XOR A
    RET
byte32_shift:
    SUB 119
    LD C,A
    BIT 7,D
    JR Z,byte32_shift_positive
    LD A,C
    XOR 1
    LD C,A
    EX DE,HL
    CALL scalar32_negate
    EX DE,HL
byte32_shift_positive:
    LD A,D
    OR A
    JR NZ,byte32_shift_zero
    LD A,E
    CP 16
    JR NC,byte32_shift_zero
    OR A
    RET Z
    LD B,E
    LD A,C
    OR A
    JR NZ,byte32_shift_right
byte32_shift_left:
    ADD HL,HL
    DJNZ byte32_shift_left
    XOR A
    RET
byte32_shift_right:
    SRL H
    RR L
    DJNZ byte32_shift_right
    XOR A
    RET
byte32_shift_zero:
    LD HL,0
    XOR A
    RET
byte32_shift_run:
    JP byte32_numeric_pop
byte32_numeric_pop:
    CALL run32_pop_right
    RET C
    CALL run32_pop_left
    RET C
    JP byte32_numeric
byte32_not:
    CALL run32_pop_left
    RET C
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_PV
    JR Z,byte32_not_string
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL scalar32_number
    RET C
    CALL byte32_complement
    JP run32_number
byte32_not_string:
    LD HL,S32_CACHE+8
    LD DE,BY32_LEFT
    LD BC,12
    LDIR
    LD HL,BY32_LEFT+8
    LD DE,BY32_LENGTH
    LD BC,4
    LDIR
byte32_string_start:
    CALL byte32_allocate
    RET C
    LD HL,0
    LD (BY32_INDEX),HL
    LD (BY32_INDEX+2),HL
byte32_string_loop:
    CALL byte32_at_end
    JP Z,byte32_output
    LD HL,BY32_LEFT
    CALL byte32_get
    RET C
    LD (BY32_BYTE),A
    LD A,(X32_OP)
    CP 118
    JR Z,byte32_not_byte
    LD HL,BY32_RIGHT
    CALL byte32_get
    RET C
    LD B,A
    LD A,(X32_OP)
    CP 115
    JR Z,byte32_and_byte
    CP 116
    JR Z,byte32_or_byte
    LD A,(BY32_BYTE)
    XOR B
    JR byte32_emit_byte
byte32_and_byte:
    LD A,(BY32_BYTE)
    AND B
    JR byte32_emit_byte
byte32_or_byte:
    LD A,(BY32_BYTE)
    OR B
    JR byte32_emit_byte
byte32_not_byte:
    LD A,(BY32_BYTE)
    CPL
byte32_emit_byte:
    CALL byte32_put
    RET C
    LD HL,BY32_INDEX
    CALL run32_inc_cell
    RET C
    JR byte32_string_loop
byte32_ord:
    CALL run32_pop_left
    RET C
    CALL scalar32_string
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    CALL scalar32_capture
    RET C
    LD HL,S32_CACHE+8
    LD DE,BY32_LEFT
    LD BC,12
    LDIR
    LD HL,0
    LD (BY32_INDEX),HL
    LD (BY32_INDEX+2),HL
    LD HL,BY32_LEFT
    CALL byte32_get
    RET C
    LD L,A
    LD H,0
    JP run32_number
byte32_chr:
    CALL run32_pop_left
    RET C
    CALL scalar32_number
    RET C
    LD A,H
    OR A
    JP NZ,byte32_unsupported
    LD A,L
    LD (BY32_BYTE),A
    LD HL,1
    LD (BY32_LENGTH),HL
    DEC HL
    LD (BY32_LENGTH+2),HL
    LD (BY32_INDEX),HL
    LD (BY32_INDEX+2),HL
    CALL byte32_allocate
    RET C
    LD A,(BY32_BYTE)
    CALL byte32_put
    RET C
byte32_output:
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    JP run32_push_borrowed
byte32_unsupported:
    LD A,MM_E_UNSUPPORTED
    SCF
    RET
byte32_at_end:
    LD HL,(BY32_INDEX)
    LD DE,(BY32_LENGTH)
    OR A
    SBC HL,DE
    RET NZ
    LD HL,(BY32_INDEX+2)
    LD DE,(BY32_LENGTH+2)
    SBC HL,DE
    RET
; Read range at BY32_INDEX; past its length returns a zero byte.
byte32_get:
    LD DE,BY32_RANGE
    LD BC,12
    LDIR
    LD HL,(BY32_INDEX)
    LD DE,(BY32_RANGE+8)
    OR A
    SBC HL,DE
    LD HL,(BY32_INDEX+2)
    LD DE,(BY32_RANGE+10)
    SBC HL,DE
    JR C,byte32_get_inside
    XOR A
    RET
byte32_get_inside:
    LD HL,(BY32_INDEX)
    LD DE,(BY32_RANGE+4)
    ADD HL,DE
    LD (BF_POS),HL
    LD HL,(BY32_INDEX+2)
    LD DE,(BY32_RANGE+6)
    ADC HL,DE
    LD (BF_POS+2),HL
    LD HL,(BY32_RANGE)
    LD DE,(BY32_RANGE+2)
    CALL buf_page
    RET C
    CALL byte32_map
    LD A,(HL)
    OR A
    RET
byte32_map:
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    RET
byte32_put:
    PUSH AF
    LD HL,BY32_INDEX
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(BY32_BUFFER)
    LD DE,(BY32_BUFFER+2)
    CALL buf_page
    JR C,byte32_put_failed
    CALL byte32_map
    POP AF
    LD (HL),A
    XOR A
    RET
byte32_put_failed:
    POP BC
    RET
byte32_allocate:
    LD HL,(BY32_LENGTH)
    LD DE,(BY32_LENGTH+2)
    CALL buf_new
    RET C
    LD (BY32_BUFFER),HL
    LD (BY32_BUFFER+2),DE
    CALL sv32_make_pv
    PUSH AF
    PUSH DE
    PUSH HL
    LD HL,(BY32_BUFFER)
    LD DE,(BY32_BUFFER+2)
    CALL buf_release
    POP HL
    POP DE
    POP AF
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    XOR A
    RET
