; Character layers stay in Z80. The IO's BUF owns a 64-byte decode queue
; after its existing 512-byte raw read buffer. Ordinary raw I/O is unchanged.
; Queue: cursor,count,ASCII-fallback,raw-consumed, then up to 52 output bytes.
I52_LAYER EQU 0xCE80
I52_END EQU 0xCE81
I52_COUNT EQU 0xCE82
I52_WANT EQU 0xCE83
I52_QUEUE EQU 0xCEA0
I52_BYTES EQU 0xCEE0
I52_CHAR_COUNT EQU 0xCE84
I52_REQUEST EQU 0xCE88
I52_OFFSET EQU 0xCE8C
I52_RESULT EQU 0xCE90
I52_VALUE EQU 0xCE94
I52_EMPTY_LAYER EQU 0xCE98
; Read the current layer without changing the queue. 0 raw,1 utf8,2 encoding.
io52_layer:
    CALL io47_pointer
    RET C
    LD DE,33
    ADD HL,DE
    LD A,(HL)
    LD (I52_LAYER),A
    OR A
    RET
io52_queue_pointer:
    CALL io47_pointer
    RET C
    LD DE,576
    ADD HL,DE
    OR A
    RET
io52_getbyte:
    LD A,1
    LD (I52_END),A
    LD A,(I52_LAYER)
    OR A
    JP Z,io47_getbyte
    CALL io52_queue_pointer
    RET C
    LD DE,I52_QUEUE
    LD BC,64
    LDIR
    LD A,(I52_QUEUE)
    LD B,A
    LD A,(I52_QUEUE+1)
    CP B
    JR NZ,io52_queued
    CALL io52_decode_input
    RET C
io52_queued:
    LD A,(I52_QUEUE)
    LD E,A
    LD D,0
    LD HL,I52_QUEUE+4
    ADD HL,DE
    LD A,(HL)
    LD (I52_VALUE),A
    LD A,(I52_QUEUE)
    INC A
    LD (I52_QUEUE),A
    LD B,A
    LD A,(I52_QUEUE+1)
    CP B
    LD A,1
    JR Z,io52_byte_last
    LD A,(I52_QUEUE+2)
    OR A
    LD A,1
    JR NZ,io52_byte_last
    XOR A
io52_byte_last:
    LD (I52_END),A
    CALL io52_queue_pointer
    RET C
    EX DE,HL
    LD HL,I52_QUEUE
    LD BC,64
    LDIR
    LD A,(I52_VALUE)
    OR A
    RET
io52_decode_input:
    XOR A
    LD (I52_QUEUE),A
    LD (I52_QUEUE+1),A
    LD (I52_QUEUE+2),A
    LD (I52_COUNT),A
    CALL io47_getbyte
    RET C
    LD (I52_BYTES),A
    LD A,1
    LD (I52_COUNT),A
    LD A,(I52_BYTES)
    CP 128
    JR C,io52_input_ready
    CALL unicode51_width
    JR C,io52_input_invalid
    LD (I52_WANT),A
io52_input_more:
    LD A,(I52_COUNT)
    LD B,A
    LD A,(I52_WANT)
    CP B
    JR Z,io52_input_validate
    CALL io47_getbyte
    JR C,io52_input_short
    LD (I52_VALUE),A
    AND 0xC0
    CP 0x80
    JR NZ,io52_input_pushback
    LD A,(I52_COUNT)
    LD E,A
    LD D,0
    LD HL,I52_BYTES
    ADD HL,DE
    LD A,(I52_VALUE)
    LD (HL),A
    LD HL,I52_COUNT
    INC (HL)
    JR io52_input_more
io52_input_short:
    LD A,B
    OR A
    SCF
    RET NZ
    JR io52_input_invalid
io52_input_pushback:
    CALL io52_unget_raw
    RET C
    JR io52_input_invalid
io52_input_validate:
    LD A,(I52_LAYER)
    CP 1
    JR Z,io52_input_ready
    LD A,1
    LD (U50_MODE),A
    LD A,(I52_COUNT)
    LD B,A
    LD HL,I52_BYTES
    CALL u50_decode
    JR C,io52_input_invalid
io52_input_ready:
    LD HL,I52_BYTES
    LD DE,I52_QUEUE+4
    LD A,(I52_COUNT)
    LD (I52_QUEUE+1),A
    LD (I52_QUEUE+3),A
    LD C,A
    LD B,0
    LDIR
    XOR A
    RET
io52_input_invalid:
    LD A,(I52_LAYER)
    CP 1
    JR Z,io52_input_ready
    LD A,1
    LD (I52_QUEUE+2),A
    LD A,(I52_COUNT)
    LD (I52_QUEUE+3),A
    ADD A,A
    ADD A,A
    LD (I52_QUEUE+1),A
    LD HL,I52_BYTES
    LD DE,I52_QUEUE+4
    LD A,(I52_COUNT)
    LD B,A
io52_invalid_byte:
    LD A,92
    LD (DE),A
    INC DE
    LD A,120
    LD (DE),A
    INC DE
    LD A,(HL)
    RRCA
    RRCA
    RRCA
    RRCA
    CALL io52_hex_digit
    LD (DE),A
    INC DE
    LD A,(HL)
    CALL io52_hex_digit
    LD (DE),A
    INC DE
    INC HL
    DJNZ io52_invalid_byte
    XOR A
    RET
io52_hex_digit:
    AND 15
    ADD A,48
    CP 58
    RET C
    ADD A,7
    RET
io52_unget_raw:
    CALL io47_pointer
    RET C
    LD DE,40
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    DEC DE
    LD (HL),D
    DEC HL
    LD (HL),E
    XOR A
    RET
; Used by paragraph lookahead. Raw stream has already advanced, so return
; a decoded queue byte when layered rather than rewinding a raw continuation.
io52_unget:
    CALL io52_layer
    RET C
    OR A
    JP Z,io52_unget_raw
    CALL io52_queue_pointer
    RET C
    DEC (HL)
    XOR A
    RET
io52_clear_queue:
    CALL io52_queue_pointer
    RET C
    LD (HL),0
    INC HL
    LD (HL),0
    XOR A
    RET
; Layer parser consumes a complete sequence. Constants are read only while
; this ROM group is mapped. DE (the open mode) survives every comparison.
io52_parse_layers:
    PUSH DE
    XOR A
    LD (I52_LAYER),A
    JR io52_layer_next
io52_parse_current:
    PUSH DE
io52_layer_next:
    CALL io46_mode_space
    LD A,B
    OR C
    JR Z,io52_layers_done
    PUSH HL
    PUSH BC
    LD DE,io58_perlio_layer
    CALL io52_layer_match
    JR Z,io58_found_perlio
    POP BC
    POP HL
    PUSH HL
    PUSH BC
    LD DE,io58_encoding_layer
    CALL io52_layer_match
    JR Z,io52_found_encoding
    POP BC
    POP HL
    PUSH HL
    PUSH BC
    LD DE,io52_raw
    CALL io52_layer_match
    JR Z,io52_found_raw
    POP BC
    POP HL
    PUSH HL
    PUSH BC
    LD DE,io52_utf8
    CALL io52_layer_match
    JR Z,io52_found_utf8
    POP BC
    POP HL
    PUSH HL
    PUSH BC
    LD DE,io52_encoding
    CALL io52_layer_match
    JR Z,io52_found_encoding
    POP BC
    POP HL
    PUSH HL
    PUSH BC
    LD DE,io52_encoding_short
    CALL io52_layer_match
    JR Z,io52_found_encoding
    POP BC
    POP HL
    POP DE
    JP io46_bad_mode
io58_found_perlio:
    LD A,(I52_LAYER)
    JR io52_found_layer
io58_perlio_layer:
    DB ":perlio",0
io58_encoding_layer:
    DB ":encoding(utf-8-strict)",0
io52_found_raw:
    XOR A
    JR io52_found_layer
io52_found_utf8:
    LD A,(I52_LAYER)
    CP 2
    JR Z,io52_found_layer
    LD A,1
    JR io52_found_layer
io52_found_encoding:
    LD A,2
io52_found_layer:
    LD (I52_LAYER),A
    POP DE
    POP DE
    JR io52_layer_next
io52_layers_done:
    POP DE
    XOR A
    RET
io52_layer_match:
    LD A,(DE)
    OR A
    RET Z
    LD A,B
    OR C
    JR Z,io52_layer_mismatch
    LD A,(DE)
    CP (HL)
    RET NZ
    INC HL
    INC DE
    DEC BC
    JR io52_layer_match
io52_layer_mismatch:
    LD A,1
    OR A
    RET
io52_raw:
    DB ":raw",0
io52_utf8:
    DB ":utf8",0
io52_encoding:
    DB ":encoding(UTF-8)",0
io52_encoding_short:
    DB ":encoding(utf8)",0
io52_record_attribute:
    CALL io52_layer
    RET C
    OR A
    RET Z
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    JP unicode51_set_utf8
; Print owns its converted value through X32_RESULT until the byte transfer
; completes. Neither the argument nor a separator's scalar is modified.
io52_print_pv:
    LD (I52_RESULT),HL
    LD (I52_RESULT+2),DE
    CALL unicode51_flag
    RET C
    LD (I52_TARGET_CHAR),A
    CALL io52_layer
    RET C
    OR A
    JR Z,io52_print_raw
    LD A,(I52_TARGET_CHAR)
    OR A
    JP NZ,unicode56_print_check
io56_print_layer:
    CALL io52_layer
    RET C
    CP 2
    JP Z,io52_encoding_output
    LD A,(I52_TARGET_CHAR)
    OR A
    JR NZ,io52_print_borrowed
    LD HL,(I52_RESULT)
    LD DE,(I52_RESULT+2)
    CALL unicode51_upgrade
    JR io52_print_converted
io52_print_raw:
    LD A,(I52_TARGET_CHAR)
    OR A
    JR Z,io52_print_borrowed
    LD HL,(I52_RESULT)
    LD DE,(I52_RESULT+2)
    CALL unicode51_downgrade
    JR NC,io52_print_converted
    CP MM_E_UTF8
    RET NZ
    CALL io52_wide_warning
    RET C
    OR A
    RET NZ
io52_print_borrowed:
    LD HL,(I52_RESULT)
    LD DE,(I52_RESULT+2)
    JP io47_print_pv_bytes
io52_print_converted:
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
io52_print_owned:
    CALL io47_print_pv_bytes
    PUSH AF
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    POP AF
    RET
I52_READ_MODE EQU 0xCE99
I52_TARGET_CHAR EQU 0xCE9A
I52_IN_BYTES EQU 0xCE9B
I52_OLD_LENGTH EQU 0xCE9C
; Prepare a frozen string before interpreting the read offset. Character
; handles force a UTF8 destination; raw handles retain its existing flag.
io52_read_prepare:
    CALL unicode51_bytes
    RET C
    LD (I52_IN_BYTES),A
    CALL io52_layer
    RET C
    LD (I52_READ_MODE),A
    LD B,A
    LD A,(I52_IN_BYTES)
    OR A
    JR NZ,io52_read_target_ready
    LD A,B
    OR A
    JR Z,io52_read_target_ready
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL unicode51_upgrade
    RET C
    PUSH DE
    PUSH HL
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
io52_read_target_ready:
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL unicode51_flag
    RET C
    LD B,A
    LD A,(I52_IN_BYTES)
    OR A
    LD A,B
    JR Z,io52_read_target_flag
    XOR A
io52_read_target_flag:
    LD (I52_TARGET_CHAR),A
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL unicode51_runtime_length
    RET C
    LD (I52_OLD_LENGTH),HL
    LD (I52_OLD_LENGTH+2),DE
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    JP io46_range
io52_read_needed:
    LD A,(I52_READ_MODE)
    LD B,A
    LD A,(I52_TARGET_CHAR)
    OR B
    LD B,A
    LD A,(I52_IN_BYTES)
    OR B
    RET
io52_read:
    LD HL,I46_LENGTH
    LD DE,I52_REQUEST
    LD BC,4
    LDIR
    LD A,(I52_IN_BYTES)
    OR A
    JR Z,io52_read_char_offset
    LD HL,I46_OFFSET
    LD DE,I52_OFFSET
    LD BC,4
    LDIR
    JP io52_read_prefix
io52_read_char_offset:
    LD HL,I46_OFFSET
    LD DE,U51_TARGET
    LD BC,4
    LDIR
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL unicode51_offset
    RET C
    LD (I52_OFFSET),HL
    LD (I52_OFFSET+2),DE
    ; OFFSET beyond the old character length contributes one zero byte per
    ; missing character. The clamped byte offset covers the old prefix.
    LD HL,(I46_OFFSET)
    LD DE,(I52_OLD_LENGTH)
    OR A
    SBC HL,DE
    LD (I46_TEMP),HL
    LD HL,(I46_OFFSET+2)
    LD DE,(I52_OLD_LENGTH+2)
    SBC HL,DE
    LD (I46_TEMP+2),HL
    JR C,io52_read_prefix
    LD HL,(I52_OFFSET)
    LD DE,(I46_TEMP)
    ADD HL,DE
    LD (I52_OFFSET),HL
    LD HL,(I52_OFFSET+2)
    LD DE,(I46_TEMP+2)
    ADC HL,DE
    JP C,buf_overflow
    LD (I52_OFFSET+2),HL
io52_read_prefix:
    CALL io47_builder_init
    RET C
    LD HL,0
    LD (I52_CHAR_COUNT),HL
    LD (I52_CHAR_COUNT+2),HL
    LD (I46_DONE),HL
    LD (I46_DONE+2),HL
io52_prefix_next:
    LD HL,(R47_LENGTH)
    LD DE,(I52_OFFSET)
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,(R47_LENGTH+2)
    LD DE,(I52_OFFSET+2)
    SBC HL,DE
    LD A,H
    OR L
    OR B
    OR C
    JR Z,io52_read_character
    LD HL,I46_RANGE
    LD DE,R47_LENGTH
    CALL format32_read
    RET C
    LD B,A
    LD A,(FM32_SEEN)
    OR A
    LD A,B
    JR NZ,io52_prefix_byte
    XOR A
io52_prefix_byte:
    CALL io47_builder_put
    RET C
    JR io52_prefix_next
io52_read_character:
    LD HL,(I52_CHAR_COUNT)
    LD DE,(I52_REQUEST)
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,(I52_CHAR_COUNT+2)
    LD DE,(I52_REQUEST+2)
    SBC HL,DE
    LD A,H
    OR L
    OR B
    OR C
    JR Z,io52_read_finish
    CALL io52_getbyte
    JR C,io52_read_end
    PUSH AF
    LD A,(I52_IN_BYTES)
    OR A
    JR NZ,io52_read_input_byte
    LD A,(I52_READ_MODE)
    OR A
    JR NZ,io52_read_input_byte
    LD A,(I52_TARGET_CHAR)
    OR A
    JR Z,io52_read_input_byte
    POP AF
    CP 128
    JR C,io52_read_keep_byte
    LD (I52_VALUE),A
    RRCA
    RRCA
    RRCA
    RRCA
    RRCA
    RRCA
    AND 3
    OR 0xC0
    CALL io47_builder_put
    RET C
    LD A,(I52_VALUE)
    AND 0x3F
    OR 0x80
    JR io52_read_keep_byte
io52_read_input_byte:
    POP AF
io52_read_keep_byte:
    CALL io47_builder_put
    RET C
    LD A,(I52_IN_BYTES)
    LD B,A
    LD A,(I52_END)
    OR B
    JR Z,io52_read_character
    LD HL,I52_CHAR_COUNT
    CALL run32_inc_cell
    RET C
    JR io52_read_character
io52_read_end:
    LD A,B
    OR A
    JP NZ,io46_file_error
io52_read_finish:
    CALL io47_builder_finish
    RET C
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    LD A,(I52_IN_BYTES)
    OR A
    CALL Z,unicode51_set_utf8
    RET C
    LD (V32_SOURCE_ID),HL
    LD (V32_SOURCE_ID+2),DE
    LD HL,(I46_TARGET)
    LD DE,(I46_TARGET+2)
    CALL sv32_assign
    RET C
    LD HL,(I52_CHAR_COUNT)
    LD DE,(I52_CHAR_COUNT+2)
    JP io46_return_count
; Encoding(UTF-8) writes Unicode scalar values. Values outside that domain
; use Encode's default backslash representation, rather than extended UTF-8.
io52_encoding_output:
    LD HL,(I52_RESULT)
    LD DE,(I52_RESULT+2)
    CALL unicode51_capture
    RET C
    CALL io47_builder_init
    RET C
io52_encoding_next:
    CALL unicode51_next
    RET C
    OR A
    JR Z,io52_encoding_finish
    LD A,1
    LD (U50_MODE),A
    CALL u50_encode
    JR C,io52_encoding_escape
    LD A,(U50_LENGTH)
    LD (I52_COUNT),A
    XOR A
    LD (I52_VALUE),A
io52_encoding_bytes:
    LD A,(I52_VALUE)
    LD E,A
    LD D,0
    LD HL,U50_ENCODED
    ADD HL,DE
    LD A,(HL)
    CALL io47_builder_put
    RET C
    LD A,(I52_VALUE)
    INC A
    LD (I52_VALUE),A
    LD B,A
    LD A,(I52_COUNT)
    CP B
    JR NZ,io52_encoding_bytes
    JR io52_encoding_next
io52_encoding_escape:
    LD A,92
    CALL io47_builder_put
    RET C
    LD A,120
    CALL io47_builder_put
    RET C
    LD A,123
    CALL io47_builder_put
    RET C
    LD A,15
    LD (I52_COUNT),A
    XOR A
    LD (I52_VALUE),A
io52_encoding_hex:
    LD A,(I52_COUNT)
    SRL A
    LD E,A
    LD D,0
    LD HL,U50_VALUE
    ADD HL,DE
    LD B,(HL)
    LD A,(I52_COUNT)
    AND 1
    LD A,B
    JR Z,io52_encoding_nibble
    RRCA
    RRCA
    RRCA
    RRCA
io52_encoding_nibble:
    AND 15
    LD B,A
    LD A,(I52_VALUE)
    OR A
    LD A,B
    JR NZ,io52_encoding_emit_hex
    OR A
    JR Z,io52_encoding_next_hex
io52_encoding_emit_hex:
    CALL io52_hex_digit
    CALL io47_builder_put
    RET C
    LD A,1
    LD (I52_VALUE),A
io52_encoding_next_hex:
    LD A,(I52_COUNT)
    OR A
    JR Z,io52_encoding_close
    DEC A
    LD (I52_COUNT),A
    JR io52_encoding_hex
io52_encoding_close:
    LD A,125
    CALL io47_builder_put
    RET C
    JP io52_encoding_next
io52_encoding_finish:
    CALL io47_builder_finish
    RET C
    LD HL,X32_EXTRA
    LD DE,X32_RESULT
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),HL
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    JP io52_print_owned

; Readline compares encoded bytes, so normalize a byte-valued separator only
; for a character handle. X32_LEFT owns the snapshot, never the user's $/.
io52_separator:
    CALL io52_layer
    RET C
    OR A
    JR Z,io52_separator_ready
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL unicode51_upgrade
    RET C
    PUSH DE
    PUSH HL
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
io52_separator_ready:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    JP sv32_view
; Return unconsumed decoded bytes. eof must see these even if raw input ended.
io52_pending:
    CALL io52_queue_pointer
    RET C
    LD B,(HL)
    INC HL
    LD A,(HL)
    SUB B
    RET
io52_tell:
    CALL io47_logical_position
    RET C
    PUSH DE
    PUSH HL
    CALL io52_pending
    LD C,A
    LD B,0
    POP HL
    POP DE
    RET C
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,0
    SBC HL,BC
    EX DE,HL
    PUSH AF
    CALL n39_from_u32
    POP AF
    JR NC,io52_tell_value
    LD HL,N39_R+4
    LD B,4
io52_tell_negative:
    LD (HL),255
    INC HL
    DJNZ io52_tell_negative
io52_tell_value:
    CALL n39_make
    RET C
    JP run32_string_return
