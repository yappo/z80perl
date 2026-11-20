; Perl version components are integers, not a binary floating point value.
; Parse an ordinary scalar to an owned AV of nonnegative components. Decimal
; fractions split into groups of three; dotted versions keep each component.
; Work here cannot call Perl code. Owners are cleared on every failure path.
VR39_TEXT EQU 0xCE00
VR39_PARTS EQU 0xCE04
VR39_INDEX EQU 0xCE08
VR39_RANGE EQU 0xCE0C
VR39_POS EQU 0xCE18
VR39_NUMBER EQU 0xCE1C
VR39_MODE EQU 0xCE20
VR39_DIGITS EQU 0xCE21
VR39_SEEN EQU 0xCE22
VR39_CHAR EQU 0xCE23
VR39_ERROR EQU 0xCE24
VR39_QV EQU 0xCE25
VR39_DOTS EQU 0xCE26
VR39_UNDER EQU 0xCE27
VR39_TEMP EQU 0xCE28
VR39_OUTPUT EQU 0xCE2C
VR39_WIDTH EQU 0xCE30
VR39_SPELLING EQU 0xCE31
VR39_START EQU 0xCE32
VR39_END EQU 0xCE36
VR39_TRIMMED EQU 0xCE3A
VR39_LEFT EQU 0xCE90
VR39_RIGHT EQU 0xCE94
VR39_ORDER EQU 0xCE98
VR39_LEFT_NUMBER EQU 0xCE9C
VR39_LENGTH EQU 0xCEA0
VR39_FORMAT EQU 0xCEA4

version39_init:
    PUSH DE
    PUSH HL
    LD HL,VR39_TEXT
    LD DE,VR39_TEXT+1
    LD BC,48
    LD (HL),0
    LDIR
    POP HL
    POP DE
    RET
version39_clear:
    LD HL,VR39_TEXT
    CALL sv32_clear_owner
    RET C
    LD HL,VR39_PARTS
    CALL sv32_clear_owner
    RET C
    LD HL,VR39_TEMP
    CALL sv32_clear_owner
    RET C
    LD HL,VR39_OUTPUT
    JP sv32_clear_owner
version39_failed:
    LD (VR39_ERROR),A
    CALL version39_clear
    LD A,(VR39_ERROR)
    SCF
    RET
version39_invalid:
    LD HL,version39_invalid_data
    LD BC,16
    JP version39_invalid_message
version39_negative:
    LD HL,version39_invalid_negative
    LD BC,23
    JP version39_invalid_message
; VERSION exposes the spelling accepted by the same parser that compares
; the numeric parts. Preserve decimal zeroes and alpha suffixes.
version39_parse_spelling:
    LD A,1
    JR version39_parse_input
version39_parse:
    XOR A
version39_parse_input:
    LD (VR39_SPELLING),A
    CALL scalar32_capture
    RET C
    CALL version39_is_object
    RET C
    OR A
    JR Z,version39_parse_scalar
    LD A,(VR39_SPELLING)
    OR A
    JP NZ,version39_string
    JP version39_object_parts
version39_parse_scalar:
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL version39_init
    CALL scalar32_string
    JP C,version39_failed
    LD (VR39_TEXT),HL
    LD (VR39_TEXT+2),DE
    CALL scalar32_capture
    JP C,version39_failed
    LD A,(S32_CACHE+3)
    AND 4
    LD (VR39_QV),A
    LD HL,S32_CACHE+8
    LD DE,VR39_RANGE
    LD BC,12
    LDIR
    CALL av32_new
    JP C,version39_failed
    LD (VR39_PARTS),HL
    LD (VR39_PARTS+2),DE
    LD A,(VR39_QV)
    OR A
    JP NZ,version39_bytes
    ; Prescan chooses dotted syntax even without a leading v, as vutil.c.
version39_prescan:
    CALL version39_take
    JP C,version39_failed
    JR Z,version39_scan_done
    CP 46
    JR NZ,version39_scan_v
    LD A,(VR39_DOTS)
    INC A
    JR Z,version39_scan_done
    LD (VR39_DOTS),A
    JR version39_prescan
version39_scan_v:
    CP 118
    JR NZ,version39_prescan
    LD A,1
    LD (VR39_QV),A
    JR version39_prescan
version39_scan_done:
    LD A,(VR39_DOTS)
    CP 2
    JR C,version39_scan_ready
    LD A,1
    LD (VR39_QV),A
version39_scan_ready:
    XOR A
    LD (VR39_TRIMMED),A
    LD HL,0
    LD (VR39_POS),HL
    LD (VR39_POS+2),HL
    LD HL,VR39_RANGE+8
    LD DE,VR39_END
    LD BC,4
    LDIR
version39_leading:
    LD HL,VR39_POS
    LD DE,VR39_START
    LD BC,4
    LDIR
    CALL version39_take
    JP C,version39_failed
    JP Z,version39_required
    CALL version39_space
    JR NZ,version39_first_char
    LD A,1
    LD (VR39_TRIMMED),A
    JR version39_leading
version39_first_char:
    CP 117
    JP Z,version39_undef_text
    CP 118
    JR NZ,version39_character
    CALL version39_take
    JP C,version39_failed
    JP Z,version39_invalid
version39_character:
    CP 45
    JP Z,version39_negative
    LD (VR39_CHAR),A
    CP 48
    JR C,version39_separator
    CP 58
    JR NC,version39_separator
    SUB 48
    LD (VR39_CHAR),A
    CALL version39_decimal_digit
    JP C,version39_failed
    LD A,(VR39_DIGITS)
    INC A
    LD (VR39_DIGITS),A
    LD A,1
    LD (VR39_SEEN),A
    LD A,(VR39_MODE)
    OR A
    JR Z,version39_next
    LD A,(VR39_QV)
    OR A
    JR NZ,version39_next
    LD A,(VR39_DIGITS)
    CP 3
    JR NZ,version39_next
    CALL version39_part
    JP C,version39_failed
version39_next:
    CALL version39_take
    JP C,version39_failed
    JR NZ,version39_character
    JP version39_finish
version39_separator:
    CP 95
    JR Z,version39_underscore
    CP 46
    JR Z,version39_dot
    CALL version39_space
    JP NZ,version39_invalid
    LD A,1
    LD (VR39_TRIMMED),A
    ; The first trailing space has already been consumed.
    LD HL,(VR39_POS)
    LD DE,(VR39_POS+2)
    LD A,H
    OR L
    DEC HL
    JR NZ,version39_end_ready
    DEC DE
version39_end_ready:
    LD (VR39_END),HL
    LD (VR39_END+2),DE
version39_trailing:
    CALL version39_take
    JP C,version39_failed
    JR Z,version39_finish
    CALL version39_space
    JR Z,version39_trailing
    JP version39_invalid
version39_underscore:
    LD A,(VR39_UNDER)
    OR A
    JP NZ,version39_invalid
    LD A,(VR39_MODE)
    OR A
    JP Z,version39_invalid
    LD A,(VR39_INDEX)
    CP 1
    JR NZ,version39_under_store
    LD A,(VR39_DIGITS)
    LD (VR39_WIDTH),A
version39_under_store:
    LD A,1
    LD (VR39_UNDER),A
    JR version39_next
version39_dot:
    LD A,(VR39_UNDER)
    OR A
    JP NZ,version39_invalid
    LD A,(VR39_DIGITS)
    OR A
    JR NZ,version39_dot_part
    LD A,(VR39_SEEN)
    OR A
    JP NZ,version39_invalid
    LD A,1
    LD (VR39_SEEN),A
version39_dot_part:
    CALL version39_part
    JP C,version39_failed
    LD A,1
    LD (VR39_MODE),A
    JP version39_next
version39_finish:
    LD A,(VR39_SEEN)
    OR A
    JP Z,version39_invalid
    LD A,(VR39_DIGITS)
    OR A
    JR Z,version39_parsed
    LD A,(VR39_MODE)
    OR A
    JR Z,version39_final_part
    LD A,(VR39_QV)
    OR A
    JR NZ,version39_final_part
version39_fraction_pad:
    LD A,(VR39_DIGITS)
    CP 3
    JR NC,version39_final_part
    XOR A
    LD (VR39_CHAR),A
    CALL version39_decimal_digit
    JP C,version39_failed
    LD A,(VR39_DIGITS)
    INC A
    LD (VR39_DIGITS),A
    JR version39_fraction_pad
version39_final_part:
    CALL version39_part
    JP C,version39_failed
version39_parsed:
    LD A,(VR39_QV)
    OR A
    JR Z,version39_parsed_ready
    LD HL,(VR39_INDEX)
    LD DE,(VR39_INDEX+2)
    LD A,H
    OR D
    OR E
    JR NZ,version39_parsed_ready
    LD A,L
    CP 3
    JR NC,version39_parsed_ready
    CALL version39_part
    JP C,version39_failed
    JR version39_parsed
version39_parsed_ready:
    LD A,(VR39_SPELLING)
    OR A
    JR Z,version39_return_parts
    LD A,(VR39_QV)
    CP 4
    JR NZ,version39_text_range
    CALL version39_return_parts
    RET C
    XOR A
    JP version39_render
version39_text_range:
    LD HL,(VR39_TEXT)
    LD DE,(VR39_TEXT+2)
    CALL version39_original_text
    JP C,version39_failed
    PUSH DE
    PUSH HL
    CALL version39_clear
    POP HL
    POP DE
    RET
; Borrow the validated text; return a new PV containing its version spelling.
; Both VERSION and the version object's original field use these byte bounds.
version39_original_text:
    LD A,(VR39_MODE)
    CP 2
    JR Z,version39_zero_string
    ; The caller already stringified to a private PV. Only a shortened
    ; spelling needs a new descriptor over the underlying buffer.
    LD A,(VR39_TRIMMED)
    OR A
    JP Z,sv32_retain
    PUSH DE
    PUSH HL
    LD HL,VR39_END
    LD DE,VR39_START
    LD BC,P32_COUNT
    CALL substr32_sub
    LD HL,VR39_START
    LD DE,P32_OFFSET
    LD BC,4
    LDIR
    POP HL
    POP DE
    JP pv32_slice
version39_zero_string:
    LD A,48
    LD (S32_BYTES),A
    LD HL,1
    LD (S32_LOCAL_LENGTH),HL
    JP scalar32_local_pv
version39_return_parts:
    LD HL,VR39_TEXT
    CALL sv32_clear_owner
    JP C,version39_failed
    LD HL,(VR39_PARTS)
    LD DE,(VR39_PARTS+2)
    LD BC,0
    LD (VR39_PARTS),BC
    LD (VR39_PARTS+2),BC
    XOR A
    RET
version39_bytes:
    CALL version39_take
    JP C,version39_failed
    JR Z,version39_parsed
    LD L,A
    LD H,0
    LD (VR39_NUMBER),HL
    CALL version39_part
    JP C,version39_failed
    JR version39_bytes
; NC/Z means EOF. Otherwise A is byte, NZ, including byte zero.
version39_take:
    LD HL,(VR39_POS)
    LD DE,(VR39_RANGE+8)
    OR A
    SBC HL,DE
    LD HL,(VR39_POS+2)
    LD DE,(VR39_RANGE+10)
    SBC HL,DE
    JR C,version39_inside
    XOR A
    RET
version39_inside:
    LD HL,(VR39_POS)
    LD DE,(VR39_RANGE+4)
    ADD HL,DE
    LD (BF_POS),HL
    LD HL,(VR39_POS+2)
    LD DE,(VR39_RANGE+6)
    ADC HL,DE
    LD (BF_POS+2),HL
    LD HL,(VR39_RANGE)
    LD DE,(VR39_RANGE+2)
    CALL buf_page
    RET C
    CALL byte32_map
    LD A,(HL)
    PUSH AF
    LD HL,VR39_POS
    CALL run32_inc_cell
    POP BC
    RET C
    LD A,1
    OR A
    LD A,B
    RET
version39_space:
    ; isSPACE in the ASCII version grammar accepts space and 0x09..0x0D.
    CP 32
    RET Z
    CP 9
    RET C
    CP 14
    JR C,version39_space_yes
    CP 1
    RET
version39_space_yes:
    CP A
    RET
version39_required:
    LD HL,version39_required_text
    LD BC,16
    JP version39_invalid_message
version39_required_text:
    DB "version required"
version39_undef_text:
    ; vutil.c accepts precisely the remaining text "undef" as version zero.
    LD HL,version39_undef_tail
    LD B,4
version39_undef_next:
    PUSH HL
    PUSH BC
    CALL version39_take
    POP BC
    POP HL
    JP C,version39_failed
    JP Z,version39_invalid
    CP (HL)
    JP NZ,version39_invalid
    INC HL
    DJNZ version39_undef_next
    CALL version39_take
    JP C,version39_failed
    JP NZ,version39_invalid
    LD A,2
    LD (VR39_MODE),A
    CALL version39_part
    JP C,version39_failed
    JP version39_parsed_ready
version39_undef_tail:
    DB "ndef"
version39_decimal_digit:
    ; Component bounds are those of vutil.c's signed 32-bit VERSION_MAX.
    LD HL,(VR39_NUMBER)
    LD DE,(VR39_NUMBER+2)
    LD (N39_R),HL
    LD (N39_R+2),DE
    LD HL,0
    LD (N39_R+4),HL
    LD (N39_R+6),HL
    LD HL,N39_A
    LD DE,N39_R
    CALL u64_copy
    LD HL,N39_R
    CALL u64_left
    LD HL,N39_R
    CALL u64_left
    LD HL,N39_R
    CALL u64_left
    LD HL,N39_A
    CALL u64_left
    LD HL,N39_R
    LD DE,N39_A
    CALL u64_add
    LD HL,N39_A
    CALL u64_zero
    LD A,(VR39_CHAR)
    LD (N39_A),A
    LD HL,N39_R
    LD DE,N39_A
    CALL u64_add
    LD HL,N39_R+4
    LD B,4
    XOR A
version39_component_high:
    OR (HL)
    INC HL
    DJNZ version39_component_high
    JP NZ,mm_range
    LD A,(N39_R+3)
    BIT 7,A
    JP NZ,mm_range
    LD HL,(N39_R)
    LD DE,(N39_R+2)
    LD (VR39_NUMBER),HL
    LD (VR39_NUMBER+2),DE
    XOR A
    RET
version39_part:
    LD HL,(VR39_NUMBER)
    LD DE,(VR39_NUMBER+2)
    CALL n39_from_u32
    CALL n39_make
    RET C
    LD (VR39_TEMP),HL
    LD (VR39_TEMP+2),DE
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,VR39_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(VR39_PARTS)
    LD DE,(VR39_PARTS+2)
    CALL av32_set
    PUSH AF
    LD HL,VR39_TEMP
    CALL sv32_clear_owner
    POP AF
    RET C
    LD HL,VR39_INDEX
    CALL run32_inc_cell
    RET C
    LD HL,0
    LD (VR39_NUMBER),HL
    LD (VR39_NUMBER+2),HL
    XOR A
    LD (VR39_DIGITS),A
    RET

; Compare owned parsed AVs in LEFT/RIGHT. Missing components are zero.
; Clears both owners; C=0 equal,1 less,2 greater.
version39_compare:
    LD HL,0
    LD (VR39_INDEX),HL
    LD (VR39_INDEX+2),HL
    LD (VR39_ORDER),HL
    LD HL,(VR39_LEFT)
    LD DE,(VR39_LEFT+2)
    CALL av32_length
    JP C,version39_compare_failed
    LD (VR39_LENGTH),HL
    LD (VR39_LENGTH+2),DE
    LD HL,(VR39_RIGHT)
    LD DE,(VR39_RIGHT+2)
    CALL av32_length
    JP C,version39_compare_failed
    PUSH DE
    PUSH HL
    LD BC,(VR39_LENGTH)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(VR39_LENGTH+2)
    SBC HL,BC
    POP HL
    POP DE
    JR C,version39_compare_next
    LD (VR39_LENGTH),HL
    LD (VR39_LENGTH+2),DE
version39_compare_next:
    LD HL,(VR39_INDEX)
    LD BC,(VR39_LENGTH)
    OR A
    SBC HL,BC
    LD HL,(VR39_INDEX+2)
    LD BC,(VR39_LENGTH+2)
    SBC HL,BC
    JR NC,version39_compare_done
    LD HL,VR39_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(VR39_LEFT)
    LD DE,(VR39_LEFT+2)
    CALL av32_get
    JP C,version39_compare_failed
    CALL n39_load
    JP C,version39_compare_failed
    LD HL,N39_R
    LD DE,VR39_LEFT_NUMBER
    LD BC,4
    LDIR
    LD HL,VR39_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(VR39_RIGHT)
    LD DE,(VR39_RIGHT+2)
    CALL av32_get
    JP C,version39_compare_failed
    CALL n39_load
    JP C,version39_compare_failed
    LD HL,(VR39_LEFT_NUMBER)
    LD DE,(N39_R)
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,(VR39_LEFT_NUMBER+2)
    LD DE,(N39_R+2)
    SBC HL,DE
    JR C,version39_compare_less
    LD A,H
    OR L
    OR B
    OR C
    JR NZ,version39_compare_more
    LD HL,VR39_INDEX
    CALL run32_inc_cell
    JP C,version39_compare_failed
    JR version39_compare_next
version39_compare_less:
    LD A,1
    JR version39_compare_store
version39_compare_more:
    LD A,2
version39_compare_store:
    LD (VR39_ORDER),A
version39_compare_done:
    CALL version39_compare_clear
    RET C
    LD A,(VR39_ORDER)
    LD C,A
    XOR A
    RET
version39_compare_failed:
    PUSH AF
    CALL version39_compare_clear
    POP AF
    RET
version39_compare_clear:
    LD HL,VR39_LEFT
    CALL sv32_clear_owner
    RET C
    LD HL,VR39_RIGHT
    JP sv32_clear_owner

; Render a scalar version as a canonical dotted PV. The AV's ownership is
; transferred to the renderer, including on failure.
version39_normal:
    CALL version39_parse
    RET C
    XOR A
version39_render:
    PUSH AF
    CALL version39_init
    LD (VR39_PARTS),HL
    LD (VR39_PARTS+2),DE
    POP AF
    LD (VR39_FORMAT),A
    CALL av32_length
    JP C,version39_failed
    LD (VR39_LENGTH),HL
    LD (VR39_LENGTH+2),DE
    LD A,D
    OR E
    OR H
    JR NZ,version39_render_start
    LD A,(VR39_FORMAT)
    OR A
    LD A,3
    JR Z,version39_render_min
    DEC A
version39_render_min:
    CP L
    JR C,version39_render_start
    LD L,A
    LD (VR39_LENGTH),HL
version39_render_start:
    LD HL,0
    LD (S32_LOCAL_LENGTH),HL
    LD A,(VR39_FORMAT)
    OR A
    JR NZ,version39_render_empty
    LD A,118
    LD (S32_BYTES),A
    INC HL
    LD (S32_LOCAL_LENGTH),HL
version39_render_empty:
    CALL version39_append_local
    JP C,version39_failed
version39_render_next:
    LD HL,(VR39_INDEX)
    LD BC,(VR39_LENGTH)
    OR A
    SBC HL,BC
    LD HL,(VR39_INDEX+2)
    LD BC,(VR39_LENGTH+2)
    SBC HL,BC
    JP NC,version39_render_done
    LD HL,(VR39_INDEX)
    LD DE,(VR39_INDEX+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,version39_render_number
    LD A,(VR39_FORMAT)
    OR A
    JR Z,version39_render_dot
    DEC HL
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,version39_render_number
version39_render_dot:
    LD A,46
    LD (S32_BYTES),A
    LD HL,1
    LD (S32_LOCAL_LENGTH),HL
    CALL version39_append_local
    JP C,version39_failed
version39_render_number:
    LD HL,VR39_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(VR39_PARTS)
    LD DE,(VR39_PARTS+2)
    CALL av32_get
    JP C,version39_failed
    CALL n39_load
    JP C,version39_failed
    LD HL,N39_A
    LD DE,N39_R
    CALL n39_copy_slot
    CALL n39_format
    JP C,version39_failed
    LD A,(VR39_FORMAT)
    OR A
    JR Z,version39_render_piece
    LD HL,(VR39_INDEX)
    LD DE,(VR39_INDEX+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,version39_render_piece
version39_render_pad:
    LD BC,(S32_LOCAL_LENGTH)
    LD A,C
    CP 3
    JR NC,version39_render_piece
    LD HL,S32_BYTES
    ADD HL,BC
    LD D,H
    LD E,L
    DEC HL
    LDDR
    LD A,48
    LD (S32_BYTES),A
    LD HL,(S32_LOCAL_LENGTH)
    INC HL
    LD (S32_LOCAL_LENGTH),HL
    JR version39_render_pad
version39_render_piece:
    CALL version39_append_local
    JP C,version39_failed
    LD HL,VR39_INDEX
    CALL run32_inc_cell
    JP C,version39_failed
    JP version39_render_next
version39_render_done:
    LD HL,VR39_PARTS
    CALL sv32_clear_owner
    JP C,version39_failed
    LD HL,(VR39_OUTPUT)
    LD DE,(VR39_OUTPUT+2)
    LD BC,0
    LD (VR39_OUTPUT),BC
    LD (VR39_OUTPUT+2),BC
    XOR A
    RET
version39_append_local:
    CALL scalar32_local_pv
    RET C
    LD (VR39_TEMP),HL
    LD (VR39_TEMP+2),DE
    LD HL,(VR39_OUTPUT)
    LD DE,(VR39_OUTPUT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,version39_append_first
    LD HL,VR39_TEMP
    LD DE,P32_OTHER
    LD BC,4
    LDIR
    LD HL,(VR39_OUTPUT)
    LD DE,(VR39_OUTPUT+2)
    CALL pv32_concat
    RET C
    PUSH DE
    PUSH HL
    LD HL,VR39_TEMP
    CALL sv32_clear_owner
    LD HL,VR39_OUTPUT
    CALL NC,sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (VR39_TEMP),HL
    LD (VR39_TEMP+2),DE
version39_append_first:
    LD HL,VR39_TEMP
    LD DE,VR39_OUTPUT
    LD BC,4
    LDIR
    LD HL,0
    LD (VR39_TEMP),HL
    LD (VR39_TEMP+2),HL
    XOR A
    RET

; Invalid versions use the same catchable diagnostic storage as VERSION.
; Text pointers stay in this ROM group and are copied in short local pieces.
version39_invalid_message:
    PUSH BC
    PUSH HL
    CALL version39_clear
    POP HL
    POP BC
    RET C
    LD (VR39_LEFT_NUMBER),HL
    LD (VR39_LENGTH),BC
    LD HL,version39_invalid_prefix
    LD DE,S32_BYTES
    LD BC,24
    LDIR
    LD HL,24
    LD (S32_LOCAL_LENGTH),HL
    CALL version39_append_local
    JP C,version39_message_failed
    LD HL,(VR39_LEFT_NUMBER)
    LD BC,(VR39_LENGTH)
    LD (S32_LOCAL_LENGTH),BC
    LD DE,S32_BYTES
    LDIR
    CALL version39_append_local
    JP C,version39_message_failed
    LD A,41
    LD (S32_BYTES),A
    LD HL,1
    LD (S32_LOCAL_LENGTH),HL
    CALL version39_append_local
    JP C,version39_message_failed
    LD HL,(VR39_OUTPUT)
    LD DE,(VR39_OUTPUT+2)
    CALL sv32_view
    CALL NC,sv32_payload_id
    CALL NC,symbolref32_error_buffer
    PUSH AF
    LD HL,VR39_OUTPUT
    CALL sv32_clear_owner
    POP AF
    CP MM_E_UNDEFINED_SUB
    RET NZ
    LD A,47
    SCF
    RET
version39_invalid_prefix:
    DB "Invalid version format ("
version39_invalid_data:
    DB "non-numeric data"
version39_invalid_negative:
    DB "negative version number"
