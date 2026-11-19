; Literal encoding lives in the compiler context, not global hints.
; Source is decoded only under use utf8. Byte escapes remain Latin-1 until
; a wide escape or a non-ASCII source character promotes this token.
CC51_LITERAL EQU 0xC156
U51_LITERAL_VALUE EQU 0xE8D0
U51_LITERAL_OLD EQU 0xE8D8
U51_LITERAL_TEMP EQU 0xE8DC
U51_LITERAL_FORCE EQU 0xE8E0
U51_LITERAL_INDEX EQU 0xE8E1
U51_SOURCE_MARK EQU 0xE8E4
U51_WORD_KIND EQU 0xE8F0
U51_WORD_BYTE EQU 0xE8F1

unicode51_escape_accumulate:
    LD A,(BL32_BASE)
    CP 16
    LD C,3
    JR NZ,unicode51_escape_shift
    INC C
unicode51_escape_shift:
    LD HL,U51_LITERAL_VALUE
    PUSH BC
    CALL u64_left
    POP BC
    JR C,unicode51_lex_bad
    DEC C
    JR NZ,unicode51_escape_shift
    LD A,(BL32_DIGIT)
    LD HL,U51_LITERAL_VALUE
    OR (HL)
    LD (HL),A
    XOR A
    LD (U51_LITERAL_FORCE),A
    RET
unicode51_lex_bad:
    LD A,MM_E_UTF8
    SCF
    RET

; Decode exactly one source character; the staged bytes may span any page.
unicode51_source_character:
    CALL source32_take
    RET C
unicode59_source_first:
    LD (U51_STAGE),A
    CALL unicode51_width
    JR C,unicode51_lex_bad
    LD (U51_EXPECTED),A
    LD A,1
    LD (U51_STAGED),A
unicode51_source_next:
    LD A,(U51_STAGED)
    LD B,A
    LD A,(U51_EXPECTED)
    CP B
    JR Z,unicode51_source_decode
    CALL source32_take
    JR C,unicode51_lex_bad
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
    JR unicode51_source_next
unicode51_source_decode:
    XOR A
    LD (U50_MODE),A
    LD A,(U51_STAGED)
    LD B,A
    LD HL,U51_STAGE
    CALL u50_decode
    JR C,unicode51_lex_bad
    LD HL,U50_VALUE
    LD DE,U51_LITERAL_VALUE
    LD BC,8
    LDIR
    XOR A
    RET
unicode51_quote_source:
    CALL unicode51_literal_source
    JP C,parser32_failed
    JP quote32_scan
unicode51_qw_source:
    CALL unicode51_literal_source
    JP C,parser32_failed
    JP quote32_qw_scan
unicode51_literal_source:
    CALL unicode59_source_mode
    JR Z,unicode51_source_byte
    CALL unicode51_source_character
    RET C
    LD A,1
    LD (U51_LITERAL_FORCE),A
    JR unicode51_literal_append
unicode51_source_byte:
    LD HL,U51_LITERAL_VALUE
    CALL u64_zero
    CALL source32_take
    RET C
    LD (U51_LITERAL_VALUE),A
    XOR A
    LD (U51_LITERAL_FORCE),A
unicode51_literal_append:
    LD A,(CC51_LITERAL)
    OR A
    JR NZ,unicode51_literal_encode
    LD A,(U51_LITERAL_FORCE)
    OR A
    JR NZ,unicode51_literal_promote
    LD HL,U51_LITERAL_VALUE+1
    LD B,7
    XOR A
unicode51_literal_high:
    OR (HL)
    INC HL
    DJNZ unicode51_literal_high
    JR NZ,unicode51_literal_promote
    LD A,(U51_LITERAL_VALUE)
    JP lexer32_append
unicode51_literal_promote:
    LD HL,(CC32_LEX_LENGTH)
    LD DE,(CC32_LEX_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,unicode51_literal_promoted
    CALL lexer32_pv
    RET C
    LD (U51_LITERAL_OLD),HL
    LD (U51_LITERAL_OLD+2),DE
    CALL unicode51_upgrade
    PUSH AF
    PUSH DE
    PUSH HL
    LD HL,U51_LITERAL_OLD
    CALL sv32_clear_owner
    POP HL
    POP DE
    POP AF
    RET C
    LD (U51_LITERAL_TEMP),HL
    LD (U51_LITERAL_TEMP+2),DE
    CALL unicode51_capture
    RET C
    CALL lexer32_clear
unicode51_literal_copy:
    CALL unicode51_at_end
    JR NC,unicode51_literal_copied
    CALL unicode51_take
    JR C,unicode51_literal_failed
    CALL lexer32_append
    JR C,unicode51_literal_failed
    JR unicode51_literal_copy
unicode51_literal_copied:
    LD HL,U51_LITERAL_TEMP
    CALL sv32_clear_owner
    RET C
unicode51_literal_promoted:
    LD A,V51_UTF8
    LD (CC51_LITERAL),A
unicode51_literal_encode:
    LD HL,U51_LITERAL_VALUE
    LD DE,U50_VALUE
    LD BC,8
    LDIR
    XOR A
    LD (U50_MODE),A
    CALL u50_encode
    JP C,unicode51_lex_bad
    XOR A
    LD (U51_LITERAL_INDEX),A
unicode51_literal_emit:
    LD A,(U51_LITERAL_INDEX)
    LD E,A
    LD D,0
    LD HL,U50_ENCODED
    ADD HL,DE
    LD A,(HL)
    CALL lexer32_append
    RET C
    LD A,(U51_LITERAL_INDEX)
    INC A
    LD (U51_LITERAL_INDEX),A
    LD B,A
    LD A,(U50_LENGTH)
    CP B
    JR NZ,unicode51_literal_emit
    XOR A
    RET
unicode51_literal_failed:
    PUSH AF
    LD HL,U51_LITERAL_TEMP
    CALL sv32_clear_owner
    POP AF
    RET

; Identifier classification peeks a complete character without consuming it.
; Perl's IDFIRST/IDCONT use XID_Start/XID_Continue intersected with Word.
unicode51_word_start:
    LD (U51_WORD_BYTE),A
    LD A,1
    JR unicode51_word_check
unicode51_word_continue:
    LD (U51_WORD_BYTE),A
    XOR A
unicode51_word_check:
    LD (U51_WORD_KIND),A
    CALL unicode59_source_mode
    JR Z,unicode51_word_no
    LD HL,CC32_POSITION
    LD DE,U51_SOURCE_MARK
    LD BC,12
    LDIR
    CALL unicode51_source_character
    JR C,unicode51_word_error
    LD HL,U51_LITERAL_VALUE+4
    LD B,4
    XOR A
unicode51_word_upper:
    OR (HL)
    INC HL
    DJNZ unicode51_word_upper
    JR NZ,unicode51_word_restore_no
    LD HL,U51_LITERAL_VALUE
    LD DE,U50_PROP_VALUE
    LD BC,4
    LDIR
    LD A,(U51_WORD_KIND)
    OR A
    LD HL,U51_XID_START_PAGE
    LD DE,U51_XID_START_COUNT
    JR NZ,unicode51_word_table
    LD HL,U51_XID_CONTINUE_PAGE
    LD DE,U51_XID_CONTINUE_COUNT
unicode51_word_table:
    LD (U50_PROP_PAGE),HL
    LD (U50_PROP_COUNT),DE
    CALL u50_property
    OR A
    JR Z,unicode51_word_restore_no
    LD HL,U51_WORD_PAGE
    LD (U50_PROP_PAGE),HL
    LD HL,U51_WORD_COUNT
    LD (U50_PROP_COUNT),HL
    CALL u50_property
    OR A
    JR Z,unicode51_word_restore_no
    CALL unicode51_word_restore
    LD A,(U51_WORD_BYTE)
    SCF
    RET
unicode51_word_error:
    LD (CC32_ERRNO),A
unicode51_word_restore_no:
    CALL unicode51_word_restore
unicode51_word_no:
    LD A,(U51_WORD_BYTE)
    OR A
    RET
unicode51_word_restore:
    LD HL,U51_SOURCE_MARK
    LD DE,CC32_POSITION
    LD BC,12
    LDIR
    XOR A
    LD (CC32_CACHE_VALID),A
    RET
unicode51_name_character:
    CALL unicode51_source_character
    JP C,parser32_failed
    LD A,1
    LD (U51_LITERAL_FORCE),A
    CALL unicode51_literal_append
    JP C,parser32_failed
    JP lexer51_word_peek

; toke.c UTF: a Unicode eval source supplies character semantics independently
; of the caller's utf8 pragma. Do not change $^H just to mark the source.
; Under bytes, only the explicit utf8 hint enables source decoding.
unicode59_source_mode:
    LD A,(CC32_HINTS+2)
    BIT 7,A
    RET NZ
    LD A,(CC32_HINTS)
    AND 8
    JR NZ,unicode59_source_bytes
    LD A,(CC59_SOURCE_UTF8)
    OR A
    RET
unicode59_source_bytes:
    XOR A
    RET

; The first byte after a backslash was already consumed. Decode the complete
; character before classification; a continuation byte is not a new character.
unicode59_quoted_escape:
    CALL unicode59_source_mode
    LD A,(CC32_LEX_CHAR)
    JP Z,quote59_escape_ascii
    LD A,(CC32_LEX_QUOTE)
    CP 2
    JR NZ,unicode59_escape_character
    LD A,(CC32_LEX_CHAR)
    PUSH AF
    LD A,92
    CALL lexer32_append
    POP BC
    JP C,parser32_failed
    LD A,B
    LD (CC32_LEX_CHAR),A
    JR unicode59_escape_character
unicode59_double_escape:
    CALL unicode59_source_mode
    LD A,(CC32_LEX_CHAR)
    JP Z,quote32_append
unicode59_escape_character:
    LD A,(CC32_LEX_CHAR)
    CALL unicode59_source_first
    JP C,parser32_failed
    LD A,1
    LD (U51_LITERAL_FORCE),A
    CALL unicode51_literal_append
    JP C,parser32_failed
    JP quote32_scan
