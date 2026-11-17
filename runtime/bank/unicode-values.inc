; Synchronous character traversal over a borrowed PV range. No callback,
; allocation or owner release occurs while RANGE/POS/VALUE are live.
; Buffer positions remain u32 byte offsets; code points are u64.
V51_UTF8 EQU 2
MM_E_UTF8 EQU 59
U51_RANGE EQU 0xE860
U51_FLAGS EQU 0xE86C
U51_POS EQU 0xE870
U51_CHARS EQU 0xE874
U51_SOURCE EQU 0xE878
U51_NEWBUF EQU 0xE87C
U51_DEST EQU 0xE880
U51_LENGTH EQU 0xE884
U51_OUT EQU 0xE888
U51_ERROR EQU 0xE88C
U51_KIND EQU 0xE88D
U51_PASS EQU 0xE88E
U51_SEEN_HIGH EQU 0xE88F
U51_BEFORE EQU 0xE890
U51_STAGE EQU 0xE8A0
U51_STAGED EQU 0xE8AD
U51_EXPECTED EQU 0xE8AE
U51_READ_PAGE EQU 0xE924
U51_READ_LEFT EQU 0xE926
U51_READ_PTR EQU 0xE928

unicode51_capture:
    LD (U51_SOURCE),HL
    LD (U51_SOURCE+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_PV
    JP NZ,av32_type_error
    INC HL
    INC HL
    INC HL
    LD A,(HL)
    AND V51_UTF8
    LD (U51_FLAGS),A
    LD DE,5
    ADD HL,DE
    LD DE,U51_RANGE
    LD BC,12
    LDIR
unicode51_rewind:
    LD HL,0
    LD (U51_READ_LEFT),HL
    LD (U51_POS),HL
    LD (U51_POS+2),HL
    LD (U51_CHARS),HL
    LD (U51_CHARS+2),HL
    XOR A
    RET
unicode51_at_end:
    LD HL,(U51_POS)
    LD DE,(U51_RANGE+8)
    OR A
    SBC HL,DE
    LD HL,(U51_POS+2)
    LD DE,(U51_RANGE+10)
    SBC HL,DE
    RET
; One byte from RANGE/POS; callers test the end first.
unicode51_take:
    LD HL,(U51_READ_LEFT)
    LD A,H
    OR L
    JR NZ,unicode51_take_cached
    LD HL,(U51_POS)
    LD DE,(U51_RANGE+4)
    ADD HL,DE
    LD (BF_POS),HL
    LD HL,(U51_POS+2)
    LD DE,(U51_RANGE+6)
    ADC HL,DE
    JP C,buf_overflow
    LD (BF_POS+2),HL
    LD HL,(U51_RANGE)
    LD DE,(U51_RANGE+2)
    CALL buf_page
    RET C
    LD (U51_READ_PAGE),HL
    LD HL,4096
    OR A
    SBC HL,DE
    LD (U51_READ_LEFT),HL
    LD HL,0xD000
    ADD HL,DE
    LD (U51_READ_PTR),HL
unicode51_take_cached:
    LD HL,(U51_READ_PAGE)
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,(U51_READ_PTR)
    LD A,(HL)
    INC HL
    LD (U51_READ_PTR),HL
    LD HL,(U51_READ_LEFT)
    DEC HL
    LD (U51_READ_LEFT),HL
    PUSH AF
    LD HL,U51_POS
    CALL unicode51_increment
    JR C,unicode51_take_failed
    POP AF
    OR A
    RET
unicode51_take_failed:
    POP BC
    RET
; A=1/NC character (VALUE), A=0/NC end, A=59/C invalid byte sequence.
unicode51_next:
    CALL unicode51_at_end
    JR C,unicode51_inside
    XOR A
    RET
unicode51_inside:
    LD HL,U51_POS
    LD DE,U51_BEFORE
    LD BC,4
    LDIR
    CALL unicode51_take
    RET C
    LD (U51_STAGE),A
    LD B,A
    LD A,(U51_FLAGS)
    OR A
    JR Z,unicode51_single
    BIT 7,B
    JR Z,unicode51_single
    LD A,B
    CALL unicode51_width
    JR C,unicode51_invalid
    LD (U51_EXPECTED),A
    LD A,1
    LD (U51_STAGED),A
unicode51_stage_next:
    LD A,(U51_STAGED)
    LD B,A
    LD A,(U51_EXPECTED)
    CP B
    JR Z,unicode51_decode
    CALL unicode51_at_end
    JR NC,unicode51_invalid
    CALL unicode51_take
    RET C
    PUSH AF
    LD A,(U51_STAGED)
    LD E,A
    LD D,0
    LD HL,U51_STAGE
    ADD HL,DE
    POP AF
    LD (HL),A
    LD HL,U51_STAGED
    INC (HL)
    JR unicode51_stage_next
unicode51_decode:
    XOR A
    LD (U50_MODE),A
    LD A,(U51_STAGED)
    LD B,A
    LD HL,U51_STAGE
    CALL u50_decode
    JR C,unicode51_invalid
    LD A,1
    OR A
    RET
unicode51_single:
    LD HL,U50_VALUE
    LD DE,U50_VALUE+1
    LD (HL),0
    LD BC,7
    LDIR
    LD A,(U51_STAGE)
    LD (U50_VALUE),A
    LD A,1
    LD (U50_LENGTH),A
    OR A
    RET
unicode51_invalid:
    LD HL,0
    LD (U51_READ_LEFT),HL
    LD HL,U51_BEFORE
    LD DE,U51_POS
    LD BC,4
    LDIR
    LD A,MM_E_UTF8
    SCF
    RET
; Leading byte -> length, without accepting an isolated continuation/C0/C1.
unicode51_width:
    CP 128
    JR C,unicode51_width1
    CP 0xC2
    JR C,unicode51_width_bad
    CP 0xE0
    JR C,unicode51_width2
    CP 0xF0
    JR C,unicode51_width3
    CP 0xF8
    JR C,unicode51_width4
    CP 0xFC
    JR C,unicode51_width5
    CP 0xFE
    JR C,unicode51_width6
    CP 0xFF
    JR C,unicode51_width7
    LD A,13
    OR A
    RET
unicode51_width1:
    LD A,1
    OR A
    RET
unicode51_width2:
    LD A,2
    OR A
    RET
unicode51_width3:
    LD A,3
    OR A
    RET
unicode51_width4:
    LD A,4
    OR A
    RET
unicode51_width5:
    LD A,5
    OR A
    RET
unicode51_width6:
    LD A,6
    OR A
    RET
unicode51_width7:
    LD A,7
    OR A
    RET
unicode51_width_bad:
    SCF
    RET

; Borrowed PV -> DE:HL character count. The byte path does not scan.
unicode51_length:
    CALL unicode51_capture
    RET C
    LD A,(U51_FLAGS)
    OR A
    JR NZ,unicode51_length_next
    LD HL,(U51_RANGE+8)
    LD DE,(U51_RANGE+10)
    XOR A
    RET
unicode51_length_next:
    CALL unicode51_next
    RET C
    OR A
    JR Z,unicode51_length_done
    LD HL,U51_CHARS
    CALL unicode51_increment
    RET C
    JR unicode51_length_next
unicode51_length_done:
    LD HL,(U51_CHARS)
    LD DE,(U51_CHARS+2)
    XOR A
    RET

; pp_length uses utf8_length, not a validating decoder. UTF8SKIP advances
; over a whole nominal character, even if its continuation bytes are bad.
; A truncated final character returns the preceding byte position and warns.
; Keep strict decoding in unicode51_next for operations which require it.
U56_LENGTH_BAD EQU 0xE92A
unicode56_length:
    XOR A
    LD (U56_LENGTH_BAD),A
    CALL unicode51_bytes
    RET C
    OR A
    JR NZ,unicode56_length_bytes
    PUSH DE
    PUSH HL
    CALL unicode56_length_cached
    JR C,unicode56_length_cached_return
    OR A
    JR NZ,unicode56_length_cached_return
    POP HL
    POP DE
    CALL unicode51_capture
    RET C
    LD A,(U51_FLAGS)
    OR A
    JR NZ,unicode56_length_next
    LD A,1
    LD (UL56_CACHE_HIT),A
    LD HL,(U51_RANGE+8)
    LD DE,(U51_RANGE+10)
    XOR A
    RET
unicode56_length_bytes:
    LD A,1
    LD (UL56_CACHE_HIT),A
    JP unicode51_runtime_length
unicode56_length_cached_return:
    POP BC
    POP BC
    RET
unicode56_length_next:
    CALL unicode51_at_end
    JP NC,unicode51_length_done
    LD HL,U51_POS
    LD DE,U51_BEFORE
    LD BC,4
    LDIR
    CALL unicode51_take
    RET C
    CP 192
    LD B,1
    JR C,unicode56_length_width
    INC B
    CP 224
    JR C,unicode56_length_width
    INC B
    CP 240
    JR C,unicode56_length_width
    INC B
    CP 248
    JR C,unicode56_length_width
    INC B
    CP 252
    JR C,unicode56_length_width
    INC B
    CP 254
    JR C,unicode56_length_width
    INC B
    CP 255
    JR C,unicode56_length_width
    LD B,13
unicode56_length_width:
    DEC B
    JR Z,unicode56_length_count
    LD E,B
    LD D,0
    LD HL,(U51_POS)
    ADD HL,DE
    LD (U51_POS),HL
    LD HL,(U51_POS+2)
    LD DE,0
    ADC HL,DE
    LD (U51_POS+2),HL
    JR C,unicode56_length_short
    LD HL,0
    LD (U51_READ_LEFT),HL
    CALL unicode51_at_end
    JR C,unicode56_length_count
    JR NZ,unicode56_length_short
    LD HL,(U51_POS)
    LD DE,(U51_RANGE+8)
    OR A
    SBC HL,DE
    JR NZ,unicode56_length_short
unicode56_length_count:
    LD HL,U51_CHARS
    CALL unicode51_increment
    RET C
    JR unicode56_length_next
unicode56_length_short:
    LD A,1
    LD (U56_LENGTH_BAD),A
    LD HL,(U51_BEFORE)
    LD DE,(U51_BEFORE+2)
    XOR A
    RET

; A UTF-8 PV clone owns its buffer; no source byte is modified.
unicode51_upgrade:
    CALL unicode51_capture
    RET C
    LD A,(U51_FLAGS)
    OR A
    JR NZ,unicode51_clone
    LD A,1
    JR unicode51_transform
unicode51_downgrade:
    CALL unicode51_capture
    RET C
    LD A,(U51_FLAGS)
    OR A
    JR Z,unicode51_clone
    LD A,2
unicode51_transform:
    LD (U51_KIND),A
    XOR A
    LD (U51_PASS),A
    LD HL,0
    LD (U51_OUT),HL
    LD (U51_OUT+2),HL
    LD (U51_NEWBUF),HL
    LD (U51_NEWBUF+2),HL
unicode51_transform_next:
    CALL unicode51_next
    JP C,unicode51_transform_failed
    OR A
    JR Z,unicode51_transform_end
    LD A,(U51_KIND)
    CP 2
    JR Z,unicode51_down_char
    XOR A
    LD (U50_MODE),A
    CALL u50_encode
    JP C,unicode51_transform_invalid
    JR unicode51_piece
unicode51_down_char:
    LD HL,U50_VALUE+1
    LD B,7
    XOR A
unicode51_down_check:
    OR (HL)
    INC HL
    DJNZ unicode51_down_check
    JP NZ,unicode51_transform_invalid
    LD A,(U50_VALUE)
    LD (U50_ENCODED),A
    LD A,1
    LD (U50_LENGTH),A
unicode51_piece:
    LD A,(U51_PASS)
    OR A
    JR NZ,unicode51_piece_write
    LD A,(U50_LENGTH)
    LD E,A
    LD D,0
    LD HL,(U51_OUT)
    ADD HL,DE
    LD (U51_OUT),HL
    LD HL,(U51_OUT+2)
    LD DE,0
    ADC HL,DE
    JP C,unicode51_transform_invalid
    LD (U51_OUT+2),HL
    JR unicode51_transform_next
unicode51_piece_write:
    XOR A
    LD (U51_STAGED),A
unicode51_piece_byte:
    LD HL,U51_OUT
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(U51_NEWBUF)
    LD DE,(U51_NEWBUF+2)
    CALL buf_page
    JP C,unicode51_transform_failed
    CALL byte32_map
    PUSH HL
    LD A,(U51_STAGED)
    LD E,A
    LD D,0
    LD HL,U50_ENCODED
    ADD HL,DE
    LD A,(HL)
    POP HL
    LD (HL),A
    LD HL,U51_OUT
    CALL unicode51_increment
    JP C,unicode51_transform_failed
    LD A,(U51_STAGED)
    INC A
    LD (U51_STAGED),A
    LD B,A
    LD A,(U50_LENGTH)
    CP B
    JR NZ,unicode51_piece_byte
    JP unicode51_transform_next
unicode51_transform_end:
    LD A,(U51_PASS)
    OR A
    JR NZ,unicode51_transform_finish
    LD HL,(U51_OUT)
    LD DE,(U51_OUT+2)
    CALL buf_new
    RET C
    LD (U51_NEWBUF),HL
    LD (U51_NEWBUF+2),DE
    CALL unicode51_rewind
    LD HL,0
    LD (U51_OUT),HL
    LD (U51_OUT+2),HL
    LD A,1
    LD (U51_PASS),A
    JP unicode51_transform_next
unicode51_transform_finish:
    LD HL,(U51_NEWBUF)
    LD DE,(U51_NEWBUF+2)
    CALL sv32_make_pv
    JR C,unicode51_transform_failed
    LD (U51_DEST),HL
    LD (U51_DEST+2),DE
    LD A,(U51_KIND)
    CP 1
    CALL Z,unicode51_set_utf8
    LD HL,U51_NEWBUF
    CALL unicode51_clear_buf
    LD HL,(U51_DEST)
    LD DE,(U51_DEST+2)
    XOR A
    RET
unicode51_transform_invalid:
    LD A,MM_E_UTF8
unicode51_transform_failed:
    LD (U51_ERROR),A
    LD HL,U51_NEWBUF
    CALL unicode51_clear_buf
    LD A,(U51_ERROR)
    SCF
    RET
unicode51_clear_buf:
    PUSH HL
    CALL named32_read_id
    CALL buf_release
    POP HL
    XOR A
    LD (HL),A
    INC HL
    LD (HL),A
    INC HL
    LD (HL),A
    INC HL
    LD (HL),A
    RET
unicode51_clone:
    LD HL,(U51_SOURCE)
    LD DE,(U51_SOURCE+2)
    JP sv32_clone
unicode51_set_utf8:
    PUSH DE
    PUSH HL
    CALL sv32_view
    JR C,unicode51_flag_return
    INC HL
    INC HL
    INC HL
    SET 1,(HL)
unicode51_flag_return:
    POP HL
    POP DE
    RET
unicode51_clear_utf8:
    PUSH DE
    PUSH HL
    CALL sv32_view
    JR C,unicode51_flag_return
    INC HL
    INC HL
    INC HL
    RES 1,(HL)
    JR unicode51_flag_return

; Validate raw stored bytes as internal UTF-8, without publishing any change.
; SEEN_HIGH records whether a successfully decoded value needs the UTF8 flag.
unicode51_validate:
    CALL unicode51_capture
    RET C
    LD A,V51_UTF8
    LD (U51_FLAGS),A
    XOR A
    LD (U51_SEEN_HIGH),A
unicode51_validate_next:
    CALL unicode51_next
    RET C
    OR A
    RET Z
    LD A,(U50_LENGTH)
    CP 2
    JR C,unicode51_validate_next
    LD A,1
    LD (U51_SEEN_HIGH),A
    JR unicode51_validate_next

; Character offset (TARGET) -> byte offset in DE:HL. Clamp at string end.
U51_TARGET EQU 0xE8B0
unicode51_offset:
    CALL unicode51_capture
    RET C
    LD A,(U51_FLAGS)
    OR A
    JR NZ,unicode51_offset_next
    LD HL,(U51_TARGET)
    LD DE,(U51_RANGE+8)
    OR A
    SBC HL,DE
    LD HL,(U51_TARGET+2)
    LD DE,(U51_RANGE+10)
    SBC HL,DE
    LD HL,(U51_TARGET)
    LD DE,(U51_TARGET+2)
    JR C,unicode51_offset_byte_done
    LD HL,(U51_RANGE+8)
    LD DE,(U51_RANGE+10)
unicode51_offset_byte_done:
    XOR A
    RET
unicode51_offset_next:
    LD HL,(U51_CHARS)
    LD DE,(U51_TARGET)
    OR A
    SBC HL,DE
    LD HL,(U51_CHARS+2)
    LD DE,(U51_TARGET+2)
    SBC HL,DE
    JR NC,unicode51_offset_done
    CALL unicode51_next
    RET C
    OR A
    JR Z,unicode51_offset_done
    LD HL,U51_CHARS
    CALL unicode51_increment
    RET C
    JR unicode51_offset_next
unicode51_offset_done:
    LD HL,(U51_POS)
    LD DE,(U51_POS+2)
    XOR A
    RET

; Local checked u32 increment for the character walk; no bank gate per byte.
unicode51_increment:
    LD B,4
unicode51_increment_byte:
    INC (HL)
    JR NZ,unicode51_increment_done
    INC HL
    DJNZ unicode51_increment_byte
    JP buf_overflow
unicode51_increment_done:
    XOR A
    RET

; Byte boundary TARGET -> character index. Internal byte ranges stay byte
; ranges; this conversion is used only when returning a Perl position.
unicode51_charpos:
    CALL unicode51_capture
    RET C
    LD A,(U51_FLAGS)
    OR A
    JR Z,unicode51_charpos_byte
unicode51_charpos_next:
    LD HL,(U51_POS)
    LD DE,(U51_TARGET)
    OR A
    SBC HL,DE
    LD HL,(U51_POS+2)
    LD DE,(U51_TARGET+2)
    SBC HL,DE
    JR NC,unicode51_length_done
    CALL unicode51_next
    RET C
    OR A
    JP Z,unicode51_length_done
    LD HL,U51_CHARS
    CALL unicode51_increment
    RET C
    JR unicode51_charpos_next
unicode51_charpos_byte:
    LD HL,(U51_TARGET)
    LD DE,(U51_TARGET+2)
    XOR A
    RET
