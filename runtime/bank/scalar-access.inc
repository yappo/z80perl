; Language-facing scalar access. Inputs are borrowed SV IDs (DE:HL).
; Full numeric conversion lives in numeric-value.inc; scalar32_number is the
; checked signed16 adapter for explicitly bounded byte formats and metadata.
; truth: A=0/1; print: S32_PORT=F0/F1; string: owned immutable-byte PV snapshot.
; Element aliases are resolved first. Public entries preserve IX/IY.
; Page views are consumed before another mapping change. Window 6 is restored.
S32_ID EQU 0xE4C0
S32_CACHE EQU 0xE4C4
S32_BUFFER EQU 0xE4DC
S32_POSITION EQU 0xE4E0
S32_LENGTH EQU 0xE4E4
S32_CHUNK EQU 0xE4E8
S32_PORT EQU 0xE4EA
S32_LAST EQU 0xE4EB
S32_ERROR EQU 0xE4EC
S32_STARTED EQU 0xE4ED
S32_CURSOR EQU 0xE4EE
S32_LOCAL_LENGTH EQU 0xE4F0
S32_WRITTEN EQU 0xE4F2
S32_RESULT EQU 0xE4F4
S32_NEW_BUFFER EQU 0xE4F8
S32_BYTES EQU 0xE500
; Local conversion storage: 24 bytes, enough for TYPE(0x12345678).

scalar32_number:
    JP n39_i16

scalar32_truth:
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    OR A
    RET Z
    CP V32_IV64
    JP NC,n39_truth
    CP V32_IV
    JR Z,scalar32_truth_iv
    CP V32_GV
    JR Z,scalar32_true
    CP V32_RV
    JR Z,scalar32_true
    CP 3
    JR Z,scalar32_true
    CP V32_PV
    JP NZ,av32_type_error
    CALL scalar32_pv_range
    RET C
    LD HL,(S32_LENGTH+2)
    LD A,H
    OR L
    JR NZ,scalar32_true
    LD HL,(S32_LENGTH)
    LD A,H
    OR L
    RET Z
    DEC HL
    LD A,H
    OR L
    JR NZ,scalar32_true
    CALL scalar32_page
    RET C
    PUSH HL
    PUSH DE
    CALL mm_get5
    POP DE
    EX (SP),HL
    PUSH DE
    CALL mm_map5
    POP DE
    LD HL,0x5000
    ADD HL,DE
    LD A,(HL)
    POP HL
    PUSH AF
    CALL mm_map5
    POP AF
    CP 48
    JR Z,scalar32_false
scalar32_true:
    LD A,1
    OR A
    RET
scalar32_truth_iv:
    LD HL,(S32_CACHE+8)
    LD A,H
    OR L
    JR NZ,scalar32_true
scalar32_false:
    XOR A
    RET

; Validate the complete range before printing any byte. Positions/lengths are
; not language IVs: the full unsigned 32-bit extent participates in checks.
scalar32_pv_range:
    LD HL,S32_CACHE+8
    LD DE,S32_BUFFER
    LD BC,12
    LDIR
    LD HL,(S32_BUFFER)
    LD DE,(S32_BUFFER+2)
    CALL buf_length
    RET C
    LD BC,(S32_POSITION)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(S32_POSITION+2)
    SBC HL,BC
    JP C,mm_range
    EX DE,HL
    LD BC,(S32_LENGTH)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(S32_LENGTH+2)
    SBC HL,BC
    JP C,mm_range
    XOR A
    RET
scalar32_page:
    LD HL,S32_POSITION
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(S32_BUFFER)
    LD DE,(S32_BUFFER+2)
    JP buf_page

; Build local ASCII for scalar types other than PV. Reference text uses the
; full referent ID as a stable machine identity, never a mapped CPU pointer.
scalar32_local:
    LD HL,S32_BYTES
    LD (S32_CURSOR),HL
    LD A,(S32_CACHE)
    OR A
    JP Z,scalar32_local_done
    CP V32_IV64
    JP NC,n39_local
    CP V32_IV
    JR Z,scalar32_decimal
    CP V32_RV
    JP Z,scalar32_reference
    JP av32_type_error
scalar32_decimal:
    LD A,(S32_CACHE+1)
    AND 1
    JP NZ,scalar32_local_done
    LD HL,(S32_CACHE+8)
    BIT 7,H
    JR Z,scalar32_magnitude
    LD A,45
    CALL scalar32_byte
    CALL scalar32_negate
scalar32_magnitude:
    XOR A
    LD (S32_STARTED),A
    LD DE,10000
    CALL scalar32_digit
    LD DE,1000
    CALL scalar32_digit
    LD DE,100
    CALL scalar32_digit
    LD DE,10
    CALL scalar32_digit
    LD A,1
    LD (S32_STARTED),A
    LD DE,1
    CALL scalar32_digit
    LD A,(S32_CACHE+1)
    AND 2
    JR Z,scalar32_local_done
    LD A,69
    CALL scalar32_byte
    LD A,48
    CALL scalar32_byte
    JR scalar32_local_done
scalar32_digit:
    LD C,48
scalar32_digit_loop:
    OR A
    SBC HL,DE
    JR C,scalar32_digit_ready
    INC C
    JR scalar32_digit_loop
scalar32_digit_ready:
    ADD HL,DE
    LD A,C
    CP 48
    JR NZ,scalar32_digit_emit
    LD A,(S32_STARTED)
    OR A
    RET Z
scalar32_digit_emit:
    LD A,1
    LD (S32_STARTED),A
    LD A,C
    JP scalar32_byte
scalar32_byte:
    PUSH HL
    LD HL,(S32_CURSOR)
    LD (HL),A
    INC HL
    LD (S32_CURSOR),HL
    POP HL
    RET
scalar32_local_done:
    LD HL,(S32_CURSOR)
    LD DE,S32_BYTES
    OR A
    SBC HL,DE
    LD (S32_LOCAL_LENGTH),HL
    XOR A
    RET
scalar32_negate:
    XOR A
    SUB L
    LD L,A
    SBC A,A
    SUB H
    LD H,A
    RET
scalar32_reference:
    CALL scalar32_reference_name
    RET C
    JR scalar32_reference_label
; Borrow the local ASCII prefix for the current RV. Its referent ID stays
; in S32_CACHE across the short-lived value view.
scalar32_reference_name:
    LD HL,(S32_CACHE+8)
    LD DE,(S32_CACHE+10)
    CALL sv32_view
    RET C
    LD A,(HL)
    LD HL,scalar32_label_scalar
    CP V32_POS
    JR Z,scalar37_lvalue_name
    CP V32_SUBSTR
    JR NZ,scalar32_reference_code
scalar37_lvalue_name:
    LD HL,scalar32_label_lvalue
    JR scalar32_refname_ready
scalar32_reference_code:
    CP V32_GV
    JR NZ,scalar32_reference_cv
    LD HL,scalar32_label_glob
    JR scalar32_refname_ready
scalar32_reference_cv:
    CP V32_REGEX
    JR NZ,scalar32_reference_regular_cv
    LD HL,scalar32_label_regex
    JR scalar32_refname_ready
scalar32_reference_regular_cv:
    CP 3
    JR NZ,scalar32_reference_av
    LD HL,scalar32_label_code
    JR scalar32_refname_ready
scalar32_reference_av:
    CP 4
    JR NZ,scalar32_reference_hv
    LD HL,scalar32_label_array
    JR scalar32_refname_ready
scalar32_reference_hv:
    CP 6
    JR NZ,scalar32_reference_rv
    LD HL,scalar32_label_hash
    JR scalar32_refname_ready
scalar32_reference_rv:
    CP V32_RV
    JR NZ,scalar32_refname_ready
    LD HL,scalar32_label_ref
scalar32_refname_ready:
    XOR A
    RET
scalar32_reference_label:
    LD A,(HL)
    OR A
    JR Z,scalar32_reference_hex
    CALL scalar32_byte
    INC HL
    JR scalar32_reference_label
scalar32_reference_hex:
    LD HL,S32_CACHE+11
    LD B,4
scalar32_hex_loop:
    LD A,(HL)
    RRCA
    RRCA
    RRCA
    RRCA
    CALL scalar32_hex_digit
    LD A,(HL)
    CALL scalar32_hex_digit
    DEC HL
    DJNZ scalar32_hex_loop
    LD A,41
    CALL scalar32_byte
    JP scalar32_local_done
scalar32_hex_digit:
    AND 15
    ADD A,48
    CP 58
    JP C,scalar32_byte
    ADD A,39
    JP scalar32_byte
scalar32_label_scalar:
    DB "SCALAR(0x",0
scalar32_label_regex:
    DB "Regexp(0x",0
scalar32_label_code:
    DB "CODE(0x",0
scalar32_label_array:
    DB "ARRAY(0x",0
scalar32_label_hash:
    DB "HASH(0x",0
scalar32_label_ref:
    DB "REF(0x",0

scalar32_print:
    CALL scalar32_capture
    RET C
scalar32_print_captured:
    LD A,(S32_CACHE)
    CP V32_RV
    JP Z,object32_print
    CP V32_GV
    JP Z,global32_print_glob
    CP V32_PV
    JR Z,scalar32_print_pv
    CALL scalar32_local
    RET C
    LD HL,S32_BYTES
    LD DE,(S32_LOCAL_LENGTH)
    CALL scalar32_emit
    XOR A
    RET
scalar32_emit:
    LD A,(S32_PORT)
    OR A
    JR Z,scalar32_emit_captured
    LD C,A
    LD B,0
scalar32_emit_loop:
    LD A,D
    OR E
    RET Z
    LD A,(HL)
    LD (S32_LAST),A
    OUT (C),A
    LD A,1
    LD (S32_WRITTEN),A
    INC HL
    DEC DE
    JR scalar32_emit_loop
scalar32_emit_captured:
    LD A,D
    OR E
    RET Z
    LD A,(HL)
    LD (S32_LAST),A
    CALL exception32_emit_byte
    LD A,1
    LD (S32_WRITTEN),A
    INC HL
    DEC DE
    JR scalar32_emit_captured
scalar32_print_pv:
    CALL scalar32_pv_range
    RET C
    JR scalar32_print_buffer_range
; Borrow a complete buffer for output (source filenames, for example).
; This does not allocate an SV or change the buffer's ownership.
scalar32_print_buffer:
    LD (S32_BUFFER),HL
    LD (S32_BUFFER+2),DE
    CALL buf_length
    RET C
    LD (S32_LENGTH),HL
    LD (S32_LENGTH+2),DE
    LD HL,0
    LD (S32_POSITION),HL
    LD (S32_POSITION+2),HL
scalar32_print_buffer_range:
    IN A,(0x8D)
    LD H,A
    IN A,(0x8C)
    LD L,A
    PUSH HL
scalar32_print_chunk:
    LD HL,(S32_LENGTH)
    LD DE,(S32_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,scalar32_print_restore
    CALL scalar32_page
    JR C,scalar32_print_restore
    LD A,L
    OUT (0x8C),A
    LD A,H
    OUT (0x8D),A
    LD HL,4096
    OR A
    SBC HL,DE
    LD (S32_CHUNK),HL
    LD HL,(S32_LENGTH+2)
    LD A,H
    OR L
    JR NZ,scalar32_print_extent
    LD HL,(S32_LENGTH)
    LD BC,(S32_CHUNK)
    OR A
    SBC HL,BC
    JR NC,scalar32_print_extent
    LD HL,(S32_LENGTH)
    LD (S32_CHUNK),HL
scalar32_print_extent:
    LD HL,0x6000
    ADD HL,DE
    LD DE,(S32_CHUNK)
    CALL scalar32_emit
    LD HL,(S32_POSITION)
    LD DE,(S32_CHUNK)
    ADD HL,DE
    LD (S32_POSITION),HL
    LD HL,(S32_POSITION+2)
    LD DE,0
    ADC HL,DE
    LD (S32_POSITION+2),HL
    LD HL,(S32_LENGTH)
    LD BC,(S32_CHUNK)
    OR A
    SBC HL,BC
    LD (S32_LENGTH),HL
    LD HL,(S32_LENGTH+2)
    LD BC,0
    SBC HL,BC
    LD (S32_LENGTH+2),HL
    JR scalar32_print_chunk
scalar32_print_restore:
    PUSH AF
    POP BC
    POP HL
    LD A,L
    OUT (0x8C),A
    LD A,H
    OUT (0x8D),A
    PUSH BC
    POP AF
    RET

scalar32_string:
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_RV
    JP Z,object32_string
    CP V32_GV
    JP Z,glob32_string
    CP V32_PV
    JR NZ,scalar32_string_local
    CALL scalar32_pv_range
    RET C
    ; capture already resolved and checked this PV. Range validation cannot
    ; call Perl or change S32_CACHE; reuse the payload, with fresh ownership.
    LD HL,S32_CACHE
    LD DE,V32_COPY_CACHE
    LD BC,24
    LDIR
    XOR A
    LD (V32_COPY_FLAGS),A
    JP sv55_clone_captured
scalar32_string_local:
    CALL scalar32_local
    RET C
scalar32_local_pv:
    CALL intern53_slot
    RET C
    OR A
    JR Z,scalar53_local_new
    LD (S32_NEW_BUFFER),HL
    LD (S32_NEW_BUFFER+2),DE
    JP scalar32_string_value
scalar53_local_new:
    LD HL,(S32_LOCAL_LENGTH)
    LD DE,0
    CALL buf_new
    RET C
    LD (S32_NEW_BUFFER),HL
    LD (S32_NEW_BUFFER+2),DE
    LD HL,(S32_LOCAL_LENGTH)
    LD A,H
    OR L
    JR Z,scalar53_local_publish
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    LD HL,(S32_NEW_BUFFER)
    LD DE,(S32_NEW_BUFFER+2)
    CALL buf_page
    JR C,scalar32_string_failed
    PUSH HL
    PUSH DE
    CALL mm_get5
    POP DE
    EX (SP),HL
    PUSH DE
    CALL mm_map5
    POP DE
    LD HL,0x5000
    ADD HL,DE
    EX DE,HL
    LD HL,S32_BYTES
    LD BC,(S32_LOCAL_LENGTH)
    LDIR
    POP HL
    CALL mm_map5
scalar53_local_publish:
    CALL intern53_publish
    JR C,scalar32_string_failed
scalar32_string_value:
    LD HL,(S32_NEW_BUFFER)
    LD DE,(S32_NEW_BUFFER+2)
    CALL sv32_make_pv
    JR C,scalar32_string_failed
    LD (S32_RESULT),HL
    LD (S32_RESULT+2),DE
    LD HL,(S32_NEW_BUFFER)
    LD DE,(S32_NEW_BUFFER+2)
    CALL buf_release
    RET C
    LD HL,(S32_RESULT)
    LD DE,(S32_RESULT+2)
    XOR A
    RET
scalar32_string_failed:
    LD (S32_ERROR),A
    LD HL,(S32_NEW_BUFFER)
    LD DE,(S32_NEW_BUFFER+2)
    CALL buf_release
    LD A,(S32_ERROR)
    SCF
    RET

; Canonical hash key: an owned PV whose range is the whole immutable buffer.
; Full-buffer strings are shared. Slices copy only their selected bytes.
S32_KEY_RESULT EQU 0xE518
scalar32_key:
    CALL scalar32_string
    RET C
    LD (S32_RESULT),HL
    LD (S32_RESULT+2),DE
    CALL scalar32_capture
    JP C,scalar32_key_failed
    CALL unicode51_key_capture
    CALL scalar32_pv_range
    JP C,scalar32_key_failed
    LD HL,(S32_POSITION)
    LD DE,(S32_POSITION+2)
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,scalar32_key_copy
    LD HL,(S32_BUFFER)
    LD DE,(S32_BUFFER+2)
    CALL buf_length
    JP C,scalar32_key_failed
    LD BC,(S32_LENGTH)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    JP NZ,scalar32_key_copy
    EX DE,HL
    LD BC,(S32_LENGTH+2)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    JP NZ,scalar32_key_copy
    CALL unicode51_key_share
    JP NZ,scalar32_key_copy
    LD HL,(S32_RESULT)
    LD DE,(S32_RESULT+2)
    XOR A
    RET
scalar32_key_copy:
    LD HL,(S32_LENGTH)
    LD DE,(S32_LENGTH+2)
    CALL buf_new
    JP C,scalar32_key_failed
    LD (S32_NEW_BUFFER),HL
    LD (S32_NEW_BUFFER+2),DE
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    LD HL,S32_BUFFER
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,S32_POSITION
    LD DE,BF_SRC_POS
    LD BC,4
    LDIR
    LD HL,S32_LENGTH
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    CALL buf_copy
    JP C,scalar32_key_buffer_failed
    LD HL,(S32_NEW_BUFFER)
    LD DE,(S32_NEW_BUFFER+2)
    CALL sv32_make_pv
    JP C,scalar32_key_buffer_failed
    LD (S32_KEY_RESULT),HL
    LD (S32_KEY_RESULT+2),DE
    CALL unicode51_key_publish
    LD HL,(S32_RESULT)
    LD DE,(S32_RESULT+2)
    CALL sv32_release
    LD HL,(S32_NEW_BUFFER)
    LD DE,(S32_NEW_BUFFER+2)
    CALL buf_release
    LD HL,(S32_KEY_RESULT)
    LD DE,(S32_KEY_RESULT+2)
    XOR A
    RET
scalar32_key_buffer_failed:
    LD (S32_ERROR),A
    LD HL,(S32_NEW_BUFFER)
    LD DE,(S32_NEW_BUFFER+2)
    CALL buf_release
    LD A,(S32_ERROR)
scalar32_key_failed:
    LD (S32_ERROR),A
    LD HL,(S32_RESULT)
    LD DE,(S32_RESULT+2)
    CALL sv32_release
    LD A,(S32_ERROR)
    SCF
    RET

scalar32_label_lvalue:
    DB "LVALUE(0x",0

scalar32_label_glob:
    DB "GLOB(0x",0
