; Lexer scratch and all token locations live in the compiler page. Token
; values borrow readonly scalars from the unit's literal pool; names are PV
; bytes, not pointers into source. Name resolution is a compiler operation.
; Scratch is an owned width-1 vector, lazily created and released at delete.
CC32_LEX_SCRATCH EQU 0xC0E0
CC32_LEX_LENGTH EQU 0xC0E4
CC32_LEX_BUFFER EQU 0xC0E8
CC32_LEX_VALUE EQU 0xC0EC
CC32_LEX_ERROR EQU 0xC0F0
CC32_LEX_CHAR EQU 0xC0F1
CC32_LEX_PREVIOUS EQU 0xC0F2
CC32_LEX_KIND EQU 0xC0F4
CC32_LEX_EXPECT_NAME EQU 0xC0F6
CC32_LEX_SIGIL EQU 0xC0F7
CC32_LEX_NUMBER EQU 0xC0F8
CC32_LEX_LEADING_ZERO EQU 0xC0FA
CC32_LEX_DIGITS EQU 0xC0FB
CC32_LEX_START EQU 0xC100
CC32_LEX_MARK EQU 0xC110
CC32_LEX_PREFIX EQU 0xC120
CC32_LEX_PREFIX_LENGTH EQU 0xC130
CC32_LEX_QUOTE EQU 0xC132
CC32_LEX_CLOSE EQU 0xC133
CC32_LEX_BRACED EQU 0xC134
CC32_LEX_PENDING EQU 0xC135
CC32_LEX_DEPTH EQU 0xC138
CC32_LEX_INTERP EQU 0xC13C
CC32_LEX_QW EQU 0xC13D
CC32_LEX_QW_COMMA EQU 0xC13E
CC32_LEX_OPEN EQU 0xC13F
CC32_LEX_WRITE_PAGE EQU 0xC144
CC32_LEX_WRITE_OFFSET EQU 0xC146
CC32_LEX_WRITE_LEFT EQU 0xC148
CC32_LEX_WRITE_BUFFER EQU 0xC14C
CC32_LEX_INLINE EQU 0xC700
; Trivia scanning can run while this token is live (e.g. a scalar name).
; Keep its state separate from STREAM32_START/COUNT/KIND at C150..C154.
CC32_LEX_SPILLED EQU 0xC155
; Next brace is a term after map/grep/sort opens with another brace.
; C156 is the literal encoding byte; this survives parser reductions.
CC59_LEX_HASH_TERM EQU 0xC157
MM_E_UNSUPPORTED EQU 32

lexer32_destroy:
    LD HL,(CC32_LEX_SCRATCH)
    LD DE,(CC32_LEX_SCRATCH+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP vec_delete
lexer32_clear:
    XOR A
    LD (CC32_LEX_PREFIX_LENGTH),A
    LD (CC51_LITERAL),A
    LD HL,0
    LD (CC32_LEX_LENGTH),HL
    LD (CC32_LEX_LENGTH+2),HL
    LD (CC32_LEX_WRITE_LEFT),HL
    XOR A
    LD (CC32_LEX_SPILLED),A
lexer32_clear_done:
    XOR A
    RET
; The vector reserves chunks; the compiler keeps the logical token length.
; A cached physical range survives remapping, never a live CPU pointer.
lexer32_append:
    LD (CC32_LEX_CHAR),A
    LD A,(CC32_LEX_SPILLED)
    OR A
    JR NZ,lexer32_append_buffer
    LD HL,(CC32_LEX_LENGTH)
    LD A,H
    OR A
    JR NZ,lexer32_append_spill
    LD DE,CC32_LEX_INLINE
    ADD HL,DE
    LD A,(CC32_LEX_CHAR)
    LD (HL),A
    LD HL,(CC32_LEX_LENGTH)
    INC HL
    LD (CC32_LEX_LENGTH),HL
    JP lexer32_append_prefix
lexer32_append_spill:
    LD HL,(CC32_LEX_SCRATCH)
    LD DE,(CC32_LEX_SCRATCH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,lexer32_append_buffer
    LD BC,1
    CALL vec_new
    RET C
    LD (CC32_LEX_SCRATCH),HL
    LD (CC32_LEX_SCRATCH+2),DE
lexer32_append_buffer:
    LD HL,(CC32_LEX_WRITE_LEFT)
    LD A,H
    OR L
    JR NZ,lexer32_append_write
    LD HL,(CC32_LEX_LENGTH)
    LD DE,256
    ADD HL,DE
    LD (VC_COUNT),HL
    LD HL,(CC32_LEX_LENGTH+2)
    LD DE,0
    ADC HL,DE
    LD (VC_COUNT+2),HL
    JR NC,lexer32_append_reserve
    LD HL,65535
    LD (VC_COUNT),HL
    LD (VC_COUNT+2),HL
lexer32_append_reserve:
    LD HL,(CC32_LEX_SCRATCH)
    LD DE,(CC32_LEX_SCRATCH+2)
    CALL vec_resize
    RET C
    LD HL,(CC32_LEX_SCRATCH)
    LD DE,(CC32_LEX_SCRATCH+2)
    CALL vec_length
    RET C
    LD HL,VC_CACHE+8
    LD DE,CC32_LEX_WRITE_BUFFER
    LD BC,4
    LDIR
    LD HL,CC32_LEX_LENGTH
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(CC32_LEX_WRITE_BUFFER)
    LD DE,(CC32_LEX_WRITE_BUFFER+2)
    CALL buf_page
    RET C
    LD (CC32_LEX_WRITE_PAGE),HL
    LD (CC32_LEX_WRITE_OFFSET),DE
    LD HL,4096
    OR A
    SBC HL,DE
    LD DE,256
    OR A
    SBC HL,DE
    JR NC,lexer32_append_full_chunk
    ADD HL,DE
    EX DE,HL
lexer32_append_full_chunk:
    LD (CC32_LEX_WRITE_LEFT),DE
    LD A,(CC32_LEX_SPILLED)
    OR A
    JR NZ,lexer32_append_write
    ; First promotion: the first 256 bytes are still private in compiler RAM.
    ; BF_POS=256 maps the same physical page as byte zero.
    IN A,(0x90)
    LD L,A
    IN A,(0x91)
    LD H,A
    PUSH HL
    LD HL,(CC32_LEX_WRITE_PAGE)
    LD A,L
    OUT (0x90),A
    LD A,H
    OUT (0x91),A
    LD HL,(CC32_LEX_WRITE_OFFSET)
    LD DE,0x7F00
    ADD HL,DE
    EX DE,HL
    LD HL,CC32_LEX_INLINE
    LD BC,256
    LDIR
    POP HL
    LD A,L
    OUT (0x90),A
    LD A,H
    OUT (0x91),A
    LD A,1
    LD (CC32_LEX_SPILLED),A
lexer32_append_write:
    ; Increment is checked before writing and cannot wrap the logical length.
    LD HL,CC32_LEX_LENGTH
    CALL source32_increment
    RET C
    IN A,(0x91)
    LD H,A
    IN A,(0x90)
    LD L,A
    PUSH HL
    LD HL,(CC32_LEX_WRITE_PAGE)
    LD A,L
    OUT (0x90),A
    LD A,H
    OUT (0x91),A
    LD HL,(CC32_LEX_WRITE_OFFSET)
    LD DE,0x8000
    ADD HL,DE
    LD A,(CC32_LEX_CHAR)
    LD (HL),A
    POP HL
    LD A,L
    OUT (0x90),A
    LD A,H
    OUT (0x91),A
    LD HL,(CC32_LEX_WRITE_OFFSET)
    INC HL
    LD (CC32_LEX_WRITE_OFFSET),HL
    LD HL,(CC32_LEX_WRITE_LEFT)
    DEC HL
    LD (CC32_LEX_WRITE_LEFT),HL
lexer32_append_prefix:
    LD A,(CC32_LEX_PREFIX_LENGTH)
    CP 16
    JR NC,lexer32_append_done
    LD E,A
    LD D,0
    LD HL,CC32_LEX_PREFIX
    ADD HL,DE
    LD A,(CC32_LEX_CHAR)
    LD (HL),A
    LD A,E
    INC A
    LD (CC32_LEX_PREFIX_LENGTH),A
lexer32_append_done:
    XOR A
    RET
; Inline text gets its first immutable buffer here. Longer completed text
; transfers the exclusive scratch buffer, with logical PV length separate
; from buffer capacity. No published PV shares later mutable scratch writes.
lexer32_pv:
    LD A,(CC32_LEX_SPILLED)
    OR A
    JP NZ,lexer32_pv_transfer
    LD HL,(CC32_LEX_LENGTH)
    LD DE,0
    CALL buf_new
    RET C
    LD (CC32_LEX_BUFFER),HL
    LD (CC32_LEX_BUFFER+2),DE
    LD BC,(CC32_LEX_LENGTH)
    LD A,B
    OR C
    JR Z,lexer32_pv_copied
    LD BC,0
    LD (BF_POS),BC
    LD (BF_POS+2),BC
    CALL buf_page
    JR C,lexer32_pv_rollback
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    EX DE,HL
    LD HL,CC32_LEX_INLINE
    LD BC,(CC32_LEX_LENGTH)
    LDIR
lexer32_pv_copied:
    LD HL,(CC32_LEX_BUFFER)
    LD DE,(CC32_LEX_BUFFER+2)
    CALL sv32_make_pv
    JR C,lexer32_pv_rollback
    LD (CC32_LEX_VALUE),HL
    LD (CC32_LEX_VALUE+2),DE
lexer32_pv_release_buffer:
    LD HL,(CC32_LEX_BUFFER)
    LD DE,(CC32_LEX_BUFFER+2)
    CALL buf_release
    RET C
    LD HL,(CC32_LEX_VALUE)
    LD DE,(CC32_LEX_VALUE+2)
    LD A,(CC51_LITERAL)
    OR A
    CALL NZ,unicode51_set_utf8
    RET
lexer32_pv_rollback:
    LD (CC32_LEX_ERROR),A
    LD HL,(CC32_LEX_BUFFER)
    LD DE,(CC32_LEX_BUFFER+2)
    CALL buf_release
    LD A,(CC32_LEX_ERROR)
    SCF
    RET
lexer32_pv_transfer:
    LD HL,(CC32_LEX_SCRATCH)
    LD DE,(CC32_LEX_SCRATCH+2)
    CALL vec_length
    RET C
    LD HL,(VC_CACHE+8)
    LD DE,(VC_CACHE+10)
    LD (CC32_LEX_BUFFER),HL
    LD (CC32_LEX_BUFFER+2),DE
    CALL sv32_make_pv
    RET C
    LD (CC32_LEX_VALUE),HL
    LD (CC32_LEX_VALUE+2),DE
    CALL sv32_view
    RET C
    LD DE,16
    ADD HL,DE
    EX DE,HL
    LD HL,CC32_LEX_LENGTH
    LD BC,4
    LDIR
    LD HL,(CC32_LEX_SCRATCH)
    LD DE,(CC32_LEX_SCRATCH+2)
    LD (VC_ID),HL
    LD (VC_ID+2),DE
    CALL vec_load
    JR C,lexer32_pv_transfer_failed
    LD HL,VC_CACHE
    LD DE,VC_CACHE+1
    LD BC,11
    LD (HL),0
    LDIR
    CALL vec_save
    JR C,lexer32_pv_transfer_failed
    LD HL,0
    LD (CC32_LEX_WRITE_LEFT),HL
    XOR A
    LD (CC32_LEX_SPILLED),A
    JP lexer32_pv_release_buffer
lexer32_pv_transfer_failed:
    LD (CC32_LEX_ERROR),A
    LD HL,(CC32_LEX_VALUE)
    LD DE,(CC32_LEX_VALUE+2)
    CALL sv32_release
    LD A,(CC32_LEX_ERROR)
    SCF
    RET
; Consume an owned temporary scalar and publish a borrowed unit constant.
lexer32_constant:
    LD (CC32_LEX_VALUE),HL
    LD (CC32_LEX_VALUE+2),DE
    LD (U32_VALUE),HL
    LD (U32_VALUE+2),DE
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_adopt_constant
    JR C,lexer32_constant_failed
    LD (CC32_TOKEN_VALUE),HL
    LD (CC32_TOKEN_VALUE+2),DE
    XOR A
    RET
lexer32_constant_failed:
    LD (CC32_LEX_ERROR),A
    LD HL,(CC32_LEX_VALUE)
    LD DE,(CC32_LEX_VALUE+2)
    CALL sv32_release
    LD A,(CC32_LEX_ERROR)
    SCF
    RET
lexer32_text_value:
    CALL lexer32_pv
    RET C
    JP lexer32_constant
lexer32_location:
    CALL compiler32_new_location
    RET C
    LD (CC32_TOKEN_LOCATION),HL
    LD (CC32_TOKEN_LOCATION+2),DE
    LD HL,(U32_CHECK_VIEW)
    LD DE,4
    ADD HL,DE
    EX DE,HL
    LD HL,CC32_LEX_START+4
    LD BC,4
    LDIR
    LD HL,CC32_LEX_START
    LD BC,4
    LDIR
    LD HL,CC32_LEX_START+8
    LD BC,4
    LDIR
    LD HL,(U32_CHECK_VIEW)
    LD DE,36
    ADD HL,DE
    EX DE,HL
    LD HL,CC59_LINE_NAME
    LD BC,4
    LDIR
    LD A,(CC59_LINE_ACTIVE)
    LD (DE),A
    XOR A
    RET
lexer32_mark:
    LD HL,CC32_POSITION
    LD DE,CC32_LEX_MARK
    LD BC,12
    LDIR
    RET
lexer32_restore:
    LD HL,CC32_LEX_MARK
    LD DE,CC32_POSITION
    LD BC,12
    LDIR
    XOR A
    LD (CC32_CACHE_VALID),A
    RET
; Look at the immediately following byte, retaining position/line/column.
lexer32_ahead:
    CALL lexer32_mark
    CALL source32_take
    JR C,lexer32_ahead_restore
    CALL source32_peek
lexer32_ahead_restore:
    PUSH AF
    CALL lexer32_restore
    POP AF
    RET
lexer32_unsupported:
    LD A,MM_E_UNSUPPORTED
    JP parser32_failed
lexer32_syntax:
    LD A,MM_E_SYNTAX
    JP parser32_failed

; B8: copy an ordinary quoted run while source/destination windows are held.
; Prefix bytes and escapes/interpolation/delimiters still use the normal path.
; Z means no bytes copied; NZ means a run copied. Carry is a real failure.
QB32_SOURCE EQU 0xC880
QB32_DEST EQU 0xC882
QB32_LIMIT EQU 0xC884
QB32_COUNT EQU 0xC886
QB32_CLOSE EQU 0xC888
quote32_bulk:
    LD A,(CC32_LEX_PREFIX_LENGTH)
    CP 16
    JP C,bulk32_none
    LD HL,(CC32_LEX_WRITE_LEFT)
    LD A,H
    OR L
    JP Z,bulk32_none
    ; At most 256 bytes. Preserve original bytewise overflow/error ordering.
    LD HL,(CC32_COLUMN+2)
    LD A,H
    AND L
    CP 255
    JR NZ,bulk32_column_safe
    LD HL,(CC32_COLUMN)
    LD DE,0xF000
    OR A
    SBC HL,DE
    JP NC,bulk32_none
bulk32_column_safe:
    LD HL,(CC32_LEX_LENGTH+2)
    LD A,H
    AND L
    CP 255
    JR NZ,bulk32_length_safe
    LD HL,(CC32_LEX_LENGTH)
    LD DE,0xFF00
    OR A
    SBC HL,DE
    JP NC,bulk32_none
bulk32_length_safe:
    LD A,(CC32_BYTE)
    CALL bulk32_ordinary
    JP NC,bulk32_none
    LD HL,(CC32_CACHE_COUNT)
    LD DE,(CC32_DELTA)
    OR A
    SBC HL,DE
    LD DE,(CC32_LEX_WRITE_LEFT)
    OR A
    SBC HL,DE
    JR NC,bulk32_limit
    ADD HL,DE
    EX DE,HL
bulk32_limit:
    LD (QB32_LIMIT),DE
    LD HL,(CC32_CACHE_OFFSET)
    LD BC,(CC32_DELTA)
    ADD HL,BC
    LD BC,0x6000
    ADD HL,BC
    LD (QB32_SOURCE),HL
    LD HL,(CC32_LEX_WRITE_OFFSET)
    LD DE,0x8000
    ADD HL,DE
    LD (QB32_DEST),HL
    IN A,(0x8C)
    LD L,A
    IN A,(0x8D)
    LD H,A
    PUSH HL
    IN A,(0x90)
    LD L,A
    IN A,(0x91)
    LD H,A
    PUSH HL
    LD HL,(CC32_CACHE_PAGE)
    LD A,L
    OUT (0x8C),A
    LD A,H
    OUT (0x8D),A
    LD HL,(CC32_LEX_WRITE_PAGE)
    LD A,L
    OUT (0x90),A
    LD A,H
    OUT (0x91),A
    LD HL,(QB32_SOURCE)
    LD DE,(QB32_DEST)
    LD A,(CC32_LEX_CLOSE)
    LD C,A
    LD A,(QB32_LIMIT)
    LD B,A
bulk32_copy:
    LD A,(HL)
    CP 32
    JR C,bulk32_copied
    CP 127
    JR NC,bulk32_copied
    CP C
    JR Z,bulk32_copied
    CP 92
    JR Z,bulk32_copied
    CP 36
    JR Z,bulk32_copied
    CP 64
    JR Z,bulk32_copied
    CP 40
    JR Z,bulk32_copied
    CP 91
    JR Z,bulk32_copied
    CP 60
    JR Z,bulk32_copied
    CP 123
    JR Z,bulk32_copied
    CP 125
    JR Z,bulk32_copied
    LD (DE),A
    INC HL
    INC DE
    DJNZ bulk32_copy
bulk32_copied:
    LD DE,(QB32_SOURCE)
    OR A
    SBC HL,DE
    LD (QB32_COUNT),HL
    POP HL
    LD A,L
    OUT (0x90),A
    LD A,H
    OUT (0x91),A
    POP HL
    LD A,L
    OUT (0x8C),A
    LD A,H
    OUT (0x8D),A
    LD BC,(QB32_COUNT)
    LD HL,CC32_POSITION
    CALL bulk32_add_count
    LD HL,CC32_COLUMN
    CALL bulk32_add_count
    LD HL,CC32_LEX_LENGTH
    CALL bulk32_add_count
    LD HL,(CC32_LEX_WRITE_OFFSET)
    ADD HL,BC
    LD (CC32_LEX_WRITE_OFFSET),HL
    LD HL,(CC32_LEX_WRITE_LEFT)
    OR A
    SBC HL,BC
    LD (CC32_LEX_WRITE_LEFT),HL
    LD A,B
    OR C
    RET
bulk32_none:
    XOR A
    RET
; Small additions are checked by the caller, with source length as a bound.
bulk32_add_count:
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    ADD HL,BC
    EX DE,HL
    LD (HL),D
    DEC HL
    LD (HL),E
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    PUSH DE
    LD DE,0
    ADC HL,DE
    POP DE
    EX DE,HL
    LD (HL),D
    DEC HL
    LD (HL),E
    RET
bulk32_ordinary:
    CP 32
    JR C,bulk32_not_ordinary
    CP 127
    JR NC,bulk32_not_ordinary
    LD B,A
    LD A,(CC32_LEX_CLOSE)
    CP B
    JR Z,bulk32_not_ordinary
    LD A,B
    CP 92
    JR Z,bulk32_not_ordinary
    CP 36
    JR Z,bulk32_not_ordinary
    CP 64
    JR Z,bulk32_not_ordinary
    CP 40
    JR Z,bulk32_not_ordinary
    CP 91
    JR Z,bulk32_not_ordinary
    CP 60
    JR Z,bulk32_not_ordinary
    CP 123
    JR Z,bulk32_not_ordinary
    CP 125
    JR Z,bulk32_not_ordinary
    SCF
    RET
bulk32_not_ordinary:
    OR A
    RET

; Recognize pseudo-constants only after ordinary name/autoquote decisions.
lexer32_source_constant:
    LD A,(CC32_LEX_EXPECT_NAME)
    OR A
    JR NZ,lexer32_source_not_constant
    LD A,(CC32_LEX_PREFIX_LENGTH)
    CP 8
    JR NZ,lexer32_source_not_constant
    LD HL,CC32_LEX_PREFIX
    LD DE,lexer32_file_word
    LD B,8
    CALL lexer32_source_match
    JR Z,lexer32_source_file
    LD HL,CC32_LEX_PREFIX
    LD DE,lexer32_line_word
    LD B,8
    CALL lexer32_source_match
    JR NZ,lexer32_source_not_constant
    LD HL,(CC32_LEX_START+4)
    LD DE,(CC32_LEX_START+6)
    CALL n39_from_u32
    CALL n39_make
    RET C
    CALL lexer32_constant
    RET C
    LD A,TOK_NUMBER
    JP lexer32_emit
lexer32_source_file:
    CALL line59_current_name
    RET C
    CALL sv32_make_pv
    RET C
    CALL lexer32_constant
    RET C
    LD A,TOK_STRING
    JP lexer32_emit
lexer32_source_match:
    LD A,(DE)
    CP (HL)
    RET NZ
    INC HL
    INC DE
    DJNZ lexer32_source_match
    RET
lexer32_source_not_constant:
    XOR A
    RET
lexer32_file_word:
    DB "__FILE__"
lexer32_line_word:
    DB "__LINE__"
