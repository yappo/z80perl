; op.c's void constant diagnostic uses pv_pretty(...,32,PRETTY_DUMP|
; UNI_DETECT). The limit counts escaped bytes, with ellipsis outside quotes.
; Detect valid UTF8 bytes independently of the scalar's UTF8 flag.
VP56_TEXT EQU 0xCA90
VP56_SIZE EQU 0xCAB0
VP56_TOTAL EQU 0xCAB1
VP56_DIGIT EQU 0xCAB2
VP56_SEEN EQU 0xCAB3
VP56_CHAR EQU 0xCAB4
VP56_PAD EQU 0xCAB5
warning56_pretty:
    CALL unicode51_validate
    JR NC,warning56_pretty_unicode
    CP MM_E_UTF8
    JR Z,warning56_pretty_bytes
    SCF
    RET
warning56_pretty_bytes:
    XOR A
    LD (U51_FLAGS),A
warning56_pretty_unicode:
    CALL unicode51_rewind
    XOR A
    LD (VP56_TOTAL),A
    LD A,34
    CALL exception32_emit_byte
warning56_pretty_next:
    CALL unicode51_next
    RET C
    OR A
    JR Z,warning56_pretty_done
    XOR A
    LD (VP56_SIZE),A
    LD HL,U50_VALUE+1
    LD B,7
warning56_pretty_high:
    OR (HL)
    INC HL
    DJNZ warning56_pretty_high
    CALL NZ,warning56_pretty_hex
    JR NZ,warning56_pretty_ready
    CALL warning56_pretty_byte
    RET C
warning56_pretty_ready:
    LD A,(VP56_SIZE)
    LD B,A
    LD A,(VP56_TOTAL)
    ADD A,B
    CP 33
    JR NC,warning56_pretty_more
    LD (VP56_TOTAL),A
    LD HL,VP56_TEXT
warning56_pretty_emit:
    LD A,(HL)
    CALL exception32_emit_byte
    INC HL
    DJNZ warning56_pretty_emit
    JR warning56_pretty_next
warning56_pretty_more:
    LD A,34
    CALL exception32_emit_byte
    LD A,46
    CALL exception32_emit_byte
    CALL exception32_emit_byte
    CALL exception32_emit_byte
    XOR A
    RET
warning56_pretty_done:
    LD A,34
    CALL exception32_emit_byte
    XOR A
    RET
warning56_pretty_put:
    PUSH HL
    PUSH DE
    PUSH AF
    LD A,(VP56_SIZE)
    LD E,A
    LD D,0
    INC A
    LD (VP56_SIZE),A
    LD HL,VP56_TEXT
    ADD HL,DE
    POP AF
    LD (HL),A
    POP DE
    POP HL
    RET
warning56_pretty_hex:
    LD A,92
    CALL warning56_pretty_put
    LD A,120
    CALL warning56_pretty_put
    LD A,123
    CALL warning56_pretty_put
    LD A,15
    LD (VP56_DIGIT),A
    XOR A
    LD (VP56_SEEN),A
warning56_pretty_hex_next:
    LD A,(VP56_DIGIT)
    SRL A
    LD E,A
    LD D,0
    LD HL,U50_VALUE
    ADD HL,DE
    LD B,(HL)
    LD A,(VP56_DIGIT)
    AND 1
    LD A,B
    JR Z,warning56_pretty_nibble
    RRCA
    RRCA
    RRCA
    RRCA
warning56_pretty_nibble:
    AND 15
    LD B,A
    LD A,(VP56_SEEN)
    OR B
    JR Z,warning56_pretty_hex_skip
    LD A,1
    LD (VP56_SEEN),A
    LD A,B
    ADD A,48
    CP 58
    JR C,warning56_pretty_hex_put
    ADD A,39
warning56_pretty_hex_put:
    CALL warning56_pretty_put
warning56_pretty_hex_skip:
    LD A,(VP56_DIGIT)
    OR A
    JR Z,warning56_pretty_hex_end
    DEC A
    LD (VP56_DIGIT),A
    JR warning56_pretty_hex_next
warning56_pretty_hex_end:
    LD A,125
    CALL warning56_pretty_put
    LD A,1
    OR A
    RET
warning56_pretty_byte:
    LD A,(U50_VALUE)
    LD (VP56_CHAR),A
    CP 92
    JR Z,warning56_pretty_escape_self
    CP 34
    JR Z,warning56_pretty_escape_self
    CP 9
    LD B,116
    JR Z,warning56_pretty_escape
    CP 10
    LD B,110
    JR Z,warning56_pretty_escape
    CP 11
    LD B,118
    JR Z,warning56_pretty_escape
    CP 12
    LD B,102
    JR Z,warning56_pretty_escape
    CP 13
    LD B,114
    JR Z,warning56_pretty_escape
    CP 32
    JP C,warning56_pretty_octal
    CP 127
    JP NC,warning56_pretty_octal
    CALL warning56_pretty_put
    XOR A
    RET
warning56_pretty_escape_self:
    LD B,A
warning56_pretty_escape:
    LD A,92
    CALL warning56_pretty_put
    LD A,B
    CALL warning56_pretty_put
    XOR A
    RET
warning56_pretty_octal:
    XOR A
    LD (VP56_PAD),A
    CALL unicode51_at_end
    JR NC,warning56_pretty_octal_digits
    LD HL,(U51_POS+2)
    PUSH HL
    LD HL,(U51_POS)
    PUSH HL
    CALL unicode51_take
    POP HL
    LD (U51_POS),HL
    POP HL
    LD (U51_POS+2),HL
    LD HL,0
    LD (U51_READ_LEFT),HL
    RET C
    CP 48
    JR C,warning56_pretty_octal_digits
    CP 58
    JR NC,warning56_pretty_octal_digits
    LD A,1
    LD (VP56_PAD),A
warning56_pretty_octal_digits:
    LD A,92
    CALL warning56_pretty_put
    LD A,(VP56_CHAR)
    RLCA
    RLCA
    AND 3
    LD B,A
    LD A,(VP56_PAD)
    OR B
    JR Z,warning56_pretty_octal_middle
    LD A,1
    LD (VP56_PAD),A
    LD A,B
    ADD A,48
    CALL warning56_pretty_put
warning56_pretty_octal_middle:
    LD A,(VP56_CHAR)
    RRCA
    RRCA
    RRCA
    AND 7
    LD B,A
    LD A,(VP56_PAD)
    OR B
    JR Z,warning56_pretty_octal_last
    LD A,B
    ADD A,48
    CALL warning56_pretty_put
warning56_pretty_octal_last:
    LD A,(VP56_CHAR)
    AND 7
    ADD A,48
    CALL warning56_pretty_put
    XOR A
    RET
