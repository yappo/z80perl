; Interpolation and join measure then copy immutable string ranges. No user
; code executes between the passes. Original values remain stack-owned;
; LEFT owns the converted separator, RIGHT the current piece, EXTRA the
; result PV. The output buffer is published to EXTRA before byte copying.
X32_JOIN_BEGIN EQU 0xC118
X32_JOIN_ITEMS EQU 0xC11C
X32_JOIN_END EQU 0xC120
X32_JOIN_INDEX EQU 0xC124
X32_JOIN_LENGTH EQU 0xC128
X32_JOIN_BUFFER EQU 0xC12C
X32_JOIN_OFFSET EQU 0xC130
X32_JOIN_RANGE EQU 0xC134
X32_JOIN_MODE EQU 0xC140
X32_JOIN_STARTED EQU 0xC141
X32_JOIN_SEPARATOR EQU 0xC142
X32_JOIN_ERROR EQU 0xC143

run32_interpolate:
    CALL warning41_numeric_pair
    RET C
    OR A
    RET NZ
; Internal callers have already converted each piece to an owned PV. They
; must not run an operand-warning pass using an unrelated current OP kind.
run32_interpolate_pieces:
    CALL run32_fixed_range
    RET C
run32_join_range:
    LD HL,X32_START
    LD DE,X32_JOIN_BEGIN
    LD BC,4
    LDIR
    LD HL,X32_START
    LD DE,X32_JOIN_ITEMS
    LD BC,4
    LDIR
    LD HL,X32_END
    LD DE,X32_JOIN_END
    LD BC,4
    LDIR
    XOR A
    LD (X32_JOIN_SEPARATOR),A
    JR run32_join_start
run32_string_join:
    CALL run32_mark_pop
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_JOIN_BEGIN
    LD BC,4
    LDIR
    LD HL,X32_LIST_BEGIN
    LD DE,X32_JOIN_ITEMS
    LD BC,4
    LDIR
    LD HL,X32_LIST_END
    LD DE,X32_JOIN_END
    LD BC,4
    LDIR
    LD HL,X32_JOIN_ITEMS
    LD DE,X32_JOIN_INDEX
    LD BC,4
    LDIR
    CALL run32_join_at_end
    JP Z,run32_join_arguments
    CALL run32_join_get
    RET C
    CALL scalar32_string
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    LD HL,X32_JOIN_ITEMS
    CALL run32_inc_cell
    RET C
    LD A,1
    LD (X32_JOIN_SEPARATOR),A
run32_join_start:
    CALL unicode51_join_mode
    RET C
    XOR A
    LD (X51_JOIN_UTF8),A
    LD (X32_JOIN_MODE),A
    LD HL,0
    LD (X32_JOIN_LENGTH),HL
    LD (X32_JOIN_LENGTH+2),HL
run32_join_reset:
    LD HL,X32_JOIN_ITEMS
    LD DE,X32_JOIN_INDEX
    LD BC,4
    LDIR
    XOR A
    LD (X32_JOIN_STARTED),A
run32_join_next:
    CALL run32_join_at_end
    JP Z,run32_join_pass_done
    LD A,(X32_JOIN_STARTED)
    OR A
    JR Z,run32_join_item
    LD A,(X32_JOIN_SEPARATOR)
    OR A
    JR Z,run32_join_item
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL run32_join_piece
    RET C
run32_join_item:
    CALL run32_join_get
    RET C
    CALL scalar32_string
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    CALL run32_join_piece
    RET C
    LD HL,X32_RIGHT
    CALL run32_clear_owner
    RET C
    LD A,1
    LD (X32_JOIN_STARTED),A
    LD HL,X32_JOIN_INDEX
    CALL run32_inc_cell
    RET C
    JR run32_join_next
run32_join_at_end:
    LD HL,(X32_JOIN_INDEX)
    LD DE,(X32_JOIN_END)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    RET NZ
    LD HL,(X32_JOIN_INDEX+2)
    LD DE,(X32_JOIN_END+2)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    RET
run32_join_get:
    LD HL,X32_JOIN_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    JP av32_get
run32_join_piece_bytes:
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,X32_JOIN_RANGE
    LD BC,12
    LDIR
    LD A,(X32_JOIN_MODE)
    CP 1
    JR Z,run32_join_copy
run32_join_piece_measure:
    LD HL,(X32_JOIN_LENGTH)
    LD DE,(X32_JOIN_RANGE+8)
    ADD HL,DE
    LD (X32_JOIN_LENGTH),HL
    LD HL,(X32_JOIN_LENGTH+2)
    LD DE,(X32_JOIN_RANGE+10)
    ADC HL,DE
    JP C,buf_overflow
    LD (X32_JOIN_LENGTH+2),HL
    XOR A
    RET
run32_join_copy:
    LD HL,X32_JOIN_BUFFER
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,X32_JOIN_OFFSET
    LD DE,BF_DST_POS
    LD BC,4
    LDIR
    LD HL,X32_JOIN_RANGE
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,X32_JOIN_RANGE+4
    LD DE,BF_SRC_POS
    LD BC,4
    LDIR
    LD HL,X32_JOIN_RANGE+8
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL buf_copy
    RET C
    LD HL,(X32_JOIN_OFFSET)
    LD DE,(X32_JOIN_RANGE+8)
    ADD HL,DE
    LD (X32_JOIN_OFFSET),HL
    LD HL,(X32_JOIN_OFFSET+2)
    LD DE,(X32_JOIN_RANGE+10)
    ADC HL,DE
    JP C,buf_overflow
    LD (X32_JOIN_OFFSET+2),HL
    XOR A
    RET
run32_join_pass_done:
    LD A,(X32_JOIN_MODE)
    CP 1
    JR Z,run32_join_done
    OR A
    JP Z,unicode51_join_remeasure
run51_join_allocate:
    LD HL,(X32_JOIN_LENGTH)
    LD DE,(X32_JOIN_LENGTH+2)
    CALL buf_new
    RET C
    LD (X32_JOIN_BUFFER),HL
    LD (X32_JOIN_BUFFER+2),DE
    CALL sv32_make_pv
    JR C,run32_join_buffer_failed
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD A,(X51_JOIN_UTF8)
    OR A
    CALL NZ,unicode51_set_utf8
    LD HL,(X32_JOIN_BUFFER)
    LD DE,(X32_JOIN_BUFFER+2)
    CALL buf_release
    RET C
    LD HL,0
    LD (X32_JOIN_OFFSET),HL
    LD (X32_JOIN_OFFSET+2),HL
    LD A,1
    LD (X32_JOIN_MODE),A
    JP run32_join_reset
run32_join_done:
    LD HL,X32_JOIN_BEGIN
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    LD BC,0
    LD (X32_EXTRA),BC
    LD (X32_EXTRA+2),BC
    JP run32_push_owned
run32_join_buffer_failed:
    LD (X32_JOIN_ERROR),A
    LD HL,(X32_JOIN_BUFFER)
    LD DE,(X32_JOIN_BUFFER+2)
    CALL buf_release
    LD A,(X32_JOIN_ERROR)
    SCF
    RET
run32_join_arguments:
    LD A,MM_E_ARGUMENTS
    SCF
    RET
