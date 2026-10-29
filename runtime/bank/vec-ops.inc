; vec aliases reuse the iterative substring path with flags bit4. They own
; target/cache exactly like substr, but payload+12 is a signed element index
; and +16 the bit width. No CPU recursion is needed for mixed alias chains.
VG32_POS EQU 0xCE80
VG32_BITS EQU 0xCE84
VG32_SHIFT EQU 0xCE85
VG32_MASK EQU 0xCE86
VG32_NEGATIVE EQU 0xCE87
VG32_NUMBER EQU 0xCE88
VG32_RANGE EQU 0xCE8C
VG32_BUFFER EQU 0xCE98
VG32_LENGTH EQU 0xCE9C
VG32_RESULT EQU 0xCEA0
VG32_TARGET EQU 0xCEA4
VG32_ERROR EQU 0xCEA8
VG32_BYTE EQU 0xCEA9

vec32_run:
    CALL run32_pop_right
    RET C
    CALL scalar32_number
    RET C
    LD A,H
    OR A
    JP NZ,byte32_unsupported
    LD A,L
    CALL vec32_width
    RET C
    LD A,L
    LD (VG32_BITS),A
    CALL run32_pop_left
    RET C
    CALL n39_magnitude32
    RET C
    OR A
    JR Z,vec39_index_ready
    LD HL,65535
    LD DE,65535
vec39_index_ready:
    LD (VG32_POS),HL
    LD (VG32_POS+2),DE
    CALL run32_pop
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    ; Resolve an element only for an actual write, retaining its identity.
    LD (VG32_TARGET),HL
    LD (VG32_TARGET+2),DE
    LD HL,VG32_POS
    LD DE,SB32_OFFSET
    LD BC,4
    LDIR
    LD HL,0
    LD (SB32_COUNT),HL
    LD (SB32_COUNT+2),HL
    LD A,(VG32_BITS)
    LD (SB32_COUNT),A
    LD A,16
    LD (SB32_FLAGS),A
    LD HL,(VG32_TARGET)
    LD DE,(VG32_TARGET+2)
    CALL substr32_new
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD A,(X32_OP+2)
    AND 1
    JP NZ,run32_push_borrowed
    CALL substr32_read
    RET C
    JP run32_push_borrowed
vec32_width:
    CP 1
    RET Z
    CP 2
    RET Z
    CP 4
    RET Z
    CP 8
    RET Z
    CP 16
    RET Z
    JP byte32_unsupported
; Convert element position and width to byte position, within-byte shift/mask.
vec32_position:
    XOR A
    LD (VG32_NEGATIVE),A
    LD (VG32_SHIFT),A
    LD HL,(VG32_POS+2)
    BIT 7,H
    JR Z,vec32_positive
    LD A,1
    LD (VG32_NEGATIVE),A
vec32_positive:
    LD A,(VG32_BITS)
    CP 16
    JR Z,vec32_word
    LD A,255
    LD (VG32_MASK),A
    LD A,(VG32_BITS)
    CP 8
    RET Z
    LD C,3
    CP 1
    JR Z,vec39_subbyte
    LD C,2
    CP 2
    JR Z,vec39_subbyte
    LD C,1
vec39_subbyte:
    LD B,A
    DEC A
    LD A,(VG32_POS)
    AND 7
    LD E,A
    LD A,B
    CP 4
    JR Z,vec39_four
    CP 2
    JR Z,vec39_two
    LD A,1
    LD (VG32_MASK),A
    LD A,E
    JR vec39_shift_store
vec39_two:
    LD A,3
    LD (VG32_MASK),A
    LD A,E
    AND 3
    ADD A,A
    JR vec39_shift_store
vec39_four:
    LD A,15
    LD (VG32_MASK),A
    LD A,E
    AND 1
    ADD A,A
    ADD A,A
vec39_shift_store:
    LD (VG32_SHIFT),A
vec39_index_shift:
    LD HL,VG32_POS+3
    SRL (HL)
    DEC HL
    RR (HL)
    DEC HL
    RR (HL)
    DEC HL
    RR (HL)
    DEC C
    JR NZ,vec39_index_shift
    RET
vec32_word:
    LD HL,VG32_POS
    SLA (HL)
    INC HL
    RL (HL)
    INC HL
    RL (HL)
    INC HL
    RL (HL)
    RET
; HL alias view, AR32_VALUE is already a converted PV. Return owned IV.
vec32_read_alias:
    LD DE,12
    ADD HL,DE
    LD DE,VG32_POS
    LD BC,4
    LDIR
    LD A,(HL)
    LD (VG32_BITS),A
    CALL vec32_position
    LD A,(VG32_NEGATIVE)
    OR A
    LD BC,0
    JP NZ,sv32_make_iv
    LD HL,(AR32_VALUE)
    LD DE,(AR32_VALUE+2)
    CALL vec32_capture
    RET C
    CALL vec32_get
    RET C
    LD (VG32_BYTE),A
    LD A,(VG32_BITS)
    CP 16
    JR NZ,vec32_read_byte
    LD HL,VG32_POS
    CALL run32_inc_cell
    RET C
    CALL vec32_get
    RET C
    LD C,A
    LD A,(VG32_BYTE)
    LD H,A
    LD L,C
    LD DE,0
    CALL n39_from_u32
    JP n39_make
vec32_read_byte:
    LD A,(VG32_SHIFT)
    LD B,A
    LD A,(VG32_BYTE)
    INC B
    JR vec32_read_shift_test
vec32_read_shift:
    SRL A
vec32_read_shift_test:
    DJNZ vec32_read_shift
    LD B,A
    LD A,(VG32_MASK)
    AND B
    LD C,A
    LD B,0
    JP sv32_make_iv
vec32_capture:
    CALL unicode51_require_bytes
    RET C
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,VG32_RANGE
    LD BC,12
    LDIR
    XOR A
    RET
vec32_get:
    LD HL,(VG32_POS)
    LD DE,(VG32_RANGE+8)
    OR A
    SBC HL,DE
    LD HL,(VG32_POS+2)
    LD DE,(VG32_RANGE+10)
    SBC HL,DE
    JR C,vec32_inside
    XOR A
    RET
vec32_inside:
    LD HL,(VG32_POS)
    LD DE,(VG32_RANGE+4)
    ADD HL,DE
    LD (BF_POS),HL
    LD HL,(VG32_POS+2)
    LD DE,(VG32_RANGE+6)
    ADC HL,DE
    LD (BF_POS+2),HL
    LD HL,(VG32_RANGE)
    LD DE,(VG32_RANGE+2)
    CALL buf_page
    RET C
    CALL byte32_map
    LD A,(HL)
    OR A
    RET
; AW32_SOURCE owns the base PV; AW32_REPL is the numeric replacement.
vec32_write_value:
    LD HL,AW32_ENTRY+4
    LD DE,VG32_POS
    LD BC,4
    LDIR
    LD A,(AW32_ENTRY+8)
    LD (VG32_BITS),A
    CALL vec32_position
    LD A,(VG32_NEGATIVE)
    OR A
    JP NZ,byte32_unsupported
    LD HL,(AW32_REPL)
    LD DE,(AW32_REPL+2)
    CALL n39_integer
    RET C
    LD HL,(N39_R)
    LD (VG32_NUMBER),HL
    LD HL,(AW32_SOURCE)
    LD DE,(AW32_SOURCE+2)
    CALL vec32_capture
    RET C
    LD HL,VG32_POS
    LD DE,VG32_LENGTH
    LD BC,4
    LDIR
    LD HL,VG32_LENGTH
    CALL run32_inc_cell
    RET C
    LD A,(VG32_BITS)
    CP 16
    JR NZ,vec32_required
    LD HL,VG32_LENGTH
    CALL run32_inc_cell
    RET C
vec32_required:
    LD HL,(VG32_RANGE+8)
    LD DE,(VG32_LENGTH)
    OR A
    SBC HL,DE
    LD HL,(VG32_RANGE+10)
    LD DE,(VG32_LENGTH+2)
    SBC HL,DE
    JR C,vec32_new_buffer
    LD HL,VG32_RANGE+8
    LD DE,VG32_LENGTH
    LD BC,4
    LDIR
vec32_new_buffer:
    LD HL,(VG32_LENGTH)
    LD DE,(VG32_LENGTH+2)
    CALL buf_new
    RET C
    LD (VG32_BUFFER),HL
    LD (VG32_BUFFER+2),DE
    CALL sv32_make_pv
    PUSH AF
    PUSH DE
    PUSH HL
    LD HL,(VG32_BUFFER)
    LD DE,(VG32_BUFFER+2)
    CALL buf_release
    POP HL
    POP DE
    POP AF
    RET C
    LD (AW32_NEW),HL
    LD (AW32_NEW+2),DE
    LD HL,VG32_BUFFER
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    XOR A
    LD (BF_FILL),A
    LD HL,VG32_LENGTH
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL buf_fill
    RET C
    LD HL,VG32_RANGE
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD DE,BF_SRC_POS
    LD BC,4
    LDIR
    LD HL,VG32_RANGE+8
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL buf_copy
    RET C
    CALL vec32_get
    RET C
    LD (VG32_BYTE),A
    LD A,(VG32_BITS)
    CP 16
    JR Z,vec32_write_word
    LD A,(VG32_MASK)
    LD B,A
    LD A,(VG32_NUMBER)
    AND B
    LD C,A
    LD A,(VG32_SHIFT)
    LD E,A
    INC E
    JR vec32_write_shift_test
vec32_write_shift:
    SLA B
    SLA C
vec32_write_shift_test:
    DEC E
    JR NZ,vec32_write_shift
    LD A,B
    CPL
    LD B,A
    LD A,(VG32_BYTE)
    AND B
    OR C
    JP vec32_put
vec32_write_word:
    LD A,(VG32_NUMBER+1)
    CALL vec32_put
    RET C
    LD HL,VG32_POS
    CALL run32_inc_cell
    RET C
    LD A,(VG32_NUMBER)
vec32_put:
    PUSH AF
    LD HL,VG32_POS
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(VG32_BUFFER)
    LD DE,(VG32_BUFFER+2)
    CALL buf_page
    JR C,vec32_put_error
    CALL byte32_map
    POP AF
    LD (HL),A
    XOR A
    RET
vec32_put_error:
    POP BC
    RET

; Outward traversal may carry an IV from an inner vec; convert only when
; treating that result as the next outer byte string.
vec32_read_string:
    CALL scalar32_string
    RET C
    LD (AR32_NEW),HL
    LD (AR32_NEW+2),DE
    LD HL,AR32_VALUE
    CALL sv32_clear_owner
    RET C
    LD HL,AR32_NEW
    LD DE,AR32_VALUE
    LD BC,4
    LDIR
    LD HL,0
    LD (AR32_NEW),HL
    LD (AR32_NEW+2),HL
    LD HL,(AR32_VALUE)
    LD DE,(AR32_VALUE+2)
    XOR A
    RET
vec32_replacement_string:
    LD HL,(AW32_REPL)
    LD DE,(AW32_REPL+2)
    CALL scalar32_string
    RET C
    LD (AW32_NEW),HL
    LD (AW32_NEW+2),DE
    LD HL,AW32_REPL
    CALL sv32_clear_owner
    RET C
    LD HL,AW32_NEW
    LD DE,AW32_REPL
    LD BC,4
    LDIR
    LD HL,0
    LD (AW32_NEW),HL
    LD (AW32_NEW+2),HL
    XOR A
    RET
