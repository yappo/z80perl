; Tokenize from source32, without a host parser or CPU source pointer.
; Public next preserves IX/IY. NC means a token (EOF is token 0); carry is a
; sticky compiler error. Token value/location are borrowed from the unit.
lexer32_next:
    PUSH IX
    PUSH IY
    CALL lexer32_inner
    POP IY
    POP IX
    RET
lexer32_inner:
    LD A,(CC32_ERRNO)
    OR A
    JP NZ,parser32_sticky_error
    LD HL,(CC32_TOKEN)
    LD (CC32_LEX_PREVIOUS),HL
    LD HL,0
    LD (CC32_TOKEN_VALUE),HL
    LD (CC32_TOKEN_VALUE+2),HL
    LD A,(RL36_ACTIVE)
    OR A
    JR NZ,lexer32_piece_start
    LD A,(CC32_LEX_QW)
    OR A
    JR NZ,lexer32_piece_start
    LD A,(CC32_LEX_QUOTE)
    OR A
    JR NZ,lexer32_piece_start
    XOR A
    LD (CC32_IN_TOKEN),A
    CALL lexer32_trivia
    LD A,(CC32_ERRNO)
    OR A
    JP NZ,parser32_sticky_error
lexer32_piece_start:
    LD HL,CC32_LEX_START
    LD DE,CC42_PREVIOUS_TOKEN
    LD BC,4
    LDIR
    LD A,1
    LD (CC32_IN_TOKEN),A
    LD HL,CC32_POSITION
    LD DE,CC32_LEX_START
    LD BC,12
    LDIR
    CALL lexer32_location
    JP C,parser32_failed
    LD A,(RL36_ACTIVE)
    OR A
    JP NZ,regexlex36_next
    LD A,(CC32_LEX_QW)
    OR A
    JP NZ,quote32_qw_next
    LD A,(CC32_LEX_QUOTE)
    OR A
    JP NZ,quote32_next
    CALL source32_peek
    JP C,lexer32_eof
lexer38_character:
    CP 40
    JR Z,lexer51_prototype_check
    CP 58
    JR NZ,lexer51_character_ready
lexer51_prototype_check:
    PUSH AF
    CALL prototype51_lex
    POP BC
    RET C
    RET NZ
    LD A,B
lexer51_character_ready:
    CP 39
    JP Z,quote32_open
    CP 34
    JP Z,quote32_open
    CP 36
    JP Z,lexer32_scalar
    CP 64
    JP Z,lexer32_array
    CP 37
    JP Z,lexer32_hash
    CP 123
    JP Z,lexer32_lbrace
    CP 92
    JP Z,lexer32_refgen
    CP 46
    JR NZ,lexer39_digit_start
    CALL lexer32_ahead
    CP 48
    JR C,lexer39_dot_operator
    CP 58
    JP C,lexer39_number
lexer39_dot_operator:
    LD A,46
lexer39_digit_start:
    CP 48
    JR C,lexer32_nonnumber
    CP 58
    JP C,lexer32_integer
lexer32_nonnumber:
    CP 58
    JP Z,lexer32_leading_name
    CALL lexer32_is_word
    JP C,lexer32_word
    JP lexer32_operator
lexer32_emit:
    LD C,A
    LD A,(CC32_USE_HEAD)
    CP 1
    JR Z,lexer32_use_name_token
    CP 2
    JR NZ,lexer32_use_token_done
    LD A,C
    CP TOK_INT
    JP Z,lexer39_module_version_token
    CP TOK_NUMBER
    JP Z,lexer39_module_version_token
    CP TOK_VSTRING
    JP Z,lexer39_module_version_token
lexer32_use_token_done:
    XOR A
    LD (CC32_USE_HEAD),A
    LD A,C
    CP TOK_USE
    JR Z,lexer32_use_start
    CP TOK_NO
    JR NZ,lexer32_emit_ready
lexer32_use_start:
    LD A,1
    LD (CC32_USE_HEAD),A
    LD A,C
    JR lexer32_emit_ready
lexer32_use_name_token:
    LD A,C
    CP TOK_INT
    JP Z,lexer39_version_token
    CP TOK_NUMBER
    JP Z,lexer39_version_token
    CP TOK_VSTRING
    JP Z,lexer39_version_token
    LD A,2
    LD (CC32_USE_HEAD),A
    LD A,C
lexer32_emit_ready:
    LD L,A
    LD H,0
    LD (CC32_TOKEN),HL
    CALL quote42_token
    RET C
    LD A,(CC32_TOKEN)
    OUT (0xF6),A
    OR A
    RET
; A is unchanged, carry iff a word character under the active source hints.
lexer32_is_word:
    CP 128
    JP NC,unicode51_word_continue
    CP 95
    JR Z,lexer32_yes_word
    CP 48
    JR C,lexer32_no_word
    CP 58
    RET C
    CP 65
    JR C,lexer32_no_word
    CP 91
    RET C
    CP 97
    JR C,lexer32_no_word
    CP 123
    RET C
lexer32_no_word:
    OR A
    RET
lexer32_yes_word:
    SCF
    RET
lexer32_identifier_start:
    CP 128
    JP NC,unicode51_word_start
    CP 48
    JR C,lexer32_is_word
    CP 58
    JR C,lexer32_no_word
    JR lexer32_is_word
lexer32_scan_word:
    CALL lexer32_clear
    RET C
lexer32_scan_word_loop:
    CALL source32_peek
    BIT 7,A
    JP NZ,unicode51_name_character
    CP 58
    JR Z,lexer32_name_separator
    CALL source32_take
    RET C
    CALL lexer32_append
    RET C
lexer51_word_peek:
    CALL source32_peek
    JR C,lexer32_word_done
    CP 58
    JR Z,lexer32_name_separator
    CALL lexer32_is_word
    JR C,lexer32_scan_word_loop
lexer32_word_done:
    LD A,(CC32_ERRNO)
    OR A
    JP NZ,parser32_sticky_error
    XOR A
    RET
lexer32_name_separator:
    CALL lexer32_mark
    CALL source32_take
    CALL source32_peek
    CP 58
    JR NZ,lexer32_name_no_separator
    CALL source32_take
    LD A,58
    CALL lexer32_append
    RET C
    LD A,58
    CALL lexer32_append
    RET C
    CALL source32_peek
    JP C,lexer32_word_done
    CP 58
    JR Z,lexer32_name_separator
    CALL lexer32_identifier_start
    JP NC,lexer32_word_done
    JR lexer32_scan_word_loop
lexer32_name_no_separator:
    CALL lexer32_restore
    XOR A
    RET
lexer32_leading_name:
    CALL lexer32_mark
    CALL source32_take
    CALL source32_peek
    CP 58
    PUSH AF
    CALL lexer32_restore
    POP AF
    JP Z,lexer32_word
    LD A,58
    JP lexer32_operator
lexer32_word:
    CALL source32_peek
    CP 118
    JR NZ,lexer39_word_plain
    CALL lexer32_ahead
    CP 48
    JR C,lexer39_word_plain
    CP 58
    JP C,lexer39_vstring
lexer39_word_plain:
    CALL source32_peek
    CP 120
    JR NZ,lexer32_word_scan
    CALL lexer32_ahead
    CP 48
    JR C,lexer32_word_scan
    CP 58
    JR NC,lexer32_word_scan
    LD A,(CC32_LEX_PREVIOUS)
    LD HL,lexer32_repeat_contexts
    LD B,lexer32_repeat_contexts_end-lexer32_repeat_contexts
lexer32_repeat_scan:
    CP (HL)
    JR Z,lexer32_repeat_compact
    INC HL
    DJNZ lexer32_repeat_scan
    JR lexer32_word_scan
lexer32_repeat_compact:
    CALL source32_take
    LD A,TOK_REPEAT
    JP lexer32_emit
lexer32_repeat_contexts:
    DB TOK_RPAREN,TOK_RBRACKET,TOK_RBRACE,TOK_INT,TOK_NUMBER,TOK_VSTRING,TOK_STRING,TOK_VAR,TOK_AVAR,TOK_HVAR,TOK_QEND
lexer32_repeat_contexts_end:
lexer32_word_scan:
    CALL lexer32_scan_word
    JP C,parser32_failed
    CALL source32_peek
    LD (CC47_WORD_FOLLOW),A
    LD A,(CC32_LEX_PREVIOUS)
    CP TOK_USE
    JP Z,lexer32_identifier
    CP TOK_NO
    JP Z,lexer32_identifier
    CP TOK_REQUIRE
    JP Z,lexer32_require_word
    CP TOK_ARROW
    JP Z,lexer32_identifier
    CP TOK_SUB
    JR Z,lexer32_phase_keyword
    LD A,(CC32_LEX_EXPECT_NAME)
    OR A
    JR NZ,lexer32_identifier
    CALL regexlex36_hash_delimiter
    JP C,parser32_failed
    OR A
    JP NZ,lexer32_keyword
    CALL lexer32_trivia
    CP 58
    JR NZ,lexer59_not_label
    CALL lexer59_label
    RET C
    RET NZ
lexer59_not_label:
    CALL source32_peek
    CP 61
    JR Z,lexer32_word_arrow
    CP 125
    JR NZ,lexer32_keyword
    LD A,(CC32_LEX_PREVIOUS)
    CP TOK_HOPEN
    JR Z,lexer32_word_string
    JR lexer32_keyword
lexer32_word_arrow:
    CALL lexer32_ahead
    CP 62
    JR Z,lexer32_word_string
    JR lexer32_keyword
lexer32_phase_keyword:
    LD IX,lexer32_phase_keywords
    JR lexer32_keyword_next
lexer32_keyword:
    CALL core42_keyword
    RET C
    RET NZ
    LD IX,lexer32_keywords
lexer32_keyword_next:
    LD A,(IX+0)
    OR A
    JR Z,lexer32_keyword_missing
    LD B,A
    LD A,(CC32_LEX_PREFIX_LENGTH)
    CP B
    JR NZ,lexer32_keyword_skip
    LD HL,CC32_LEX_PREFIX
    PUSH IX
    POP DE
    INC DE
    INC DE
lexer32_keyword_compare:
    LD A,(DE)
    CP (HL)
    JR NZ,lexer32_keyword_skip
    INC DE
    INC HL
    DJNZ lexer32_keyword_compare
    LD A,(IX+1)
    JP lexer32_keyword_emit
lexer32_keyword_skip:
    LD E,(IX+0)
    LD D,0
    INC DE
    INC DE
    ADD IX,DE
    JR lexer32_keyword_next
lexer32_word_string:
    LD A,TOK_STRING
    JR lexer32_text_token
lexer32_general_word:
    CALL source32_peek
    CP 40
    JP Z,lexer47_handle_parenthesis
    CP 45
    JR Z,lexer32_identifier
    LD HL,TOK_FHNAME
    CALL parser32_token_position
    JP C,parser32_failed
    OR A
    JP NZ,lexer47_handle_word
    CALL lexer32_text_value
    JP C,parser32_failed
    JP fold32_bare_token
lexer32_identifier:
    XOR A
    LD (CC32_LEX_EXPECT_NAME),A
    LD A,TOK_IDENT
lexer32_text_token:
    LD (CC32_LEX_KIND),A
    CALL lexer32_text_value
    JP C,parser32_failed
    LD A,(CC32_LEX_KIND)
    JP lexer32_emit
lexer32_keyword_missing:
    CALL lexer59_control_name
    RET C
    RET NZ
    CALL lexer32_source_constant
    RET C
    OR A
    RET NZ
    LD A,(CC32_LEX_EXPECT_NAME)
    OR A
    JP NZ,lexer32_identifier
    JP lexer32_general_word
lexer32_keyword_emit:
    CP TOK_UC
    JR NZ,lexer59_not_upper
    LD A,(IX+0)
    JP lexer59_upper_keyword
lexer59_not_upper:
    CP TOK_WOR
    JR NZ,lexer59_not_word_or
    LD A,(IX+0)
    JP lexer59_word_or
lexer59_not_word_or:
    CP TOK_CHOMP
    JR NZ,lexer59_not_chop
    LD A,(IX+0)
    JP lexer59_chop_keyword
lexer59_not_chop:
    CP TOK_TIME
    JP Z,lexer59_time
    CP TOK_REPEAT
    JR NZ,lexer32_keyword_regular
    CALL source32_peek
    CP 61
    LD A,TOK_REPEAT
    JP NZ,lexer32_emit
    CALL source32_take
    LD A,TOK_AREPEAT
    JP lexer32_emit
lexer32_keyword_regular:
    CP TOK_BEGIN
    JR C,lexer32_keyword_ordinary
    CP TOK_END+1
    JR NC,lexer32_keyword_ordinary
    LD C,A
    SUB TOK_BEGIN-1
    LD L,A
    LD H,0
    LD (CC32_TOKEN_VALUE),HL
    XOR A
    LD (CC32_LEX_EXPECT_NAME),A
    LD A,C
    JP lexer32_emit
lexer32_keyword_ordinary:
    CP TOK_TSTART
    JP Z,regexlex36_keyword
    CP TOK_SSTART
    JP Z,regexlex36_keyword
    CP TOK_MSTART
    JP Z,regexlex36_keyword
    CP TOK_QRSTART
    JP Z,regexlex36_keyword
    CP 253
    JP Z,module48_source_data
    CP 252
    JP Z,module48_source_data
    CP 255
    JP Z,lexer32_unsupported
    CP TOK_QSTART
    JP Z,quote32_keyword
    CP TOK_QQ
    JP Z,quote32_keyword
    CP TOK_QW
    JP Z,quote32_qw_open
    CP TOK_PACKAGE
    JR Z,lexer32_package
    CP 254
    JP Z,namespace32_package_token
    CP TOK_SUB
    JR Z,lexer32_sub
    CP TOK_DIAGNOSTIC
    JR Z,lexer32_diagnostic
    LD HL,lexer32_paren_keywords
    LD B,(lexer32_paren_keywords_end-lexer32_paren_keywords)/2
lexer32_paren_scan:
    CP (HL)
    JR Z,lexer32_paren_keyword
    INC HL
    INC HL
    DJNZ lexer32_paren_scan
    JP lexer32_emit
lexer32_paren_keyword:
    LD (CC32_LEX_KIND),A
    INC HL
    LD A,(HL)
    PUSH AF
    CALL lexer32_trivia
    CP 40
    POP BC
    LD A,B
    JP Z,lexer32_emit
    LD A,(CC32_LEX_KIND)
    JP lexer32_emit
lexer32_package:
    LD A,1
    LD (CC32_LEX_EXPECT_NAME),A
    LD A,TOK_PACKAGE
    JP lexer32_emit
lexer32_sub:
    LD A,1
    LD (CC32_LEX_EXPECT_NAME),A
    LD A,TOK_SUB
    JP lexer32_emit
lexer32_diagnostic:
    ; warn and die share list syntax. Keep the OP kind in the parser
    ; frame as for chop/chomp; a closing parenthesis ends the argument list.
    LD A,(IX+0)
    CP 3
    LD HL,25
    JR NZ,lexer32_diagnostic_kind
    INC L
lexer32_diagnostic_kind:
    LD (CC32_TOKEN_VALUE),HL
    CALL lexer32_trivia
    CP 40
    LD A,TOK_DIAGNOSTICP
    JP Z,lexer32_emit
    LD A,TOK_DIAGNOSTIC
    JP lexer32_emit
lexer32_integer:
    JP lexer39_number
lexer32_integer_suffix:
    CALL source32_peek
    JR C,lexer32_integer_ready
    CP 46
    JR NZ,lexer32_integer_word_suffix
    CALL lexer32_ahead
    CP 46
    JP NZ,lexer32_unsupported
    JR lexer32_integer_ready
lexer32_integer_word_suffix:
    CP 120
    JR NZ,lexer32_integer_suffix_word
    LD A,(CC32_LEX_LEADING_ZERO)
    OR A
    JP NZ,lexer32_unsupported
    JR lexer32_integer_ready
lexer32_integer_suffix_word:
    CALL lexer32_is_word
    JP C,lexer32_unsupported
lexer32_integer_ready:
    LD A,(CC32_ERRNO)
    OR A
    JP NZ,parser32_sticky_error
    ; INT tokens carry their signed16 bit pattern, not an allocated SV ID.
    LD HL,(CC32_LEX_NUMBER)
    LD (CC32_TOKEN_VALUE),HL
    LD HL,0
    LD (CC32_TOKEN_VALUE+2),HL
    LD A,TOK_INT
    JP lexer32_emit
lexer32_scalar:
    CALL prototype42_lex_scalar
    RET C
    RET NZ
    LD A,TOK_VAR
    LD B,TOK_DOLLAR
    JR lexer32_sigil
lexer32_array:
    LD A,TOK_AVAR
    LD B,TOK_ATD
    JR lexer32_sigil
lexer32_hash:
    LD A,TOK_HVAR
    LD B,TOK_HASHD
lexer32_sigil:
    LD (CC32_LEX_KIND),A
    PUSH BC
    CALL source32_take
    CALL source32_peek
    POP BC
    JP C,source32_lexical_error
    CP 36
    JP Z,lexer59_dollar
    CP 123
    JP Z,lexer41_braced_sigil
    CP 63
    JP Z,lexer32_exception_name
    CP 33
    JP Z,lexer32_exception_name
    CP 38
    JP Z,lexer32_exception_name
    CP 39
    JP Z,lexer32_exception_name
    CP 96
    JP Z,lexer32_exception_name
    CP 43
    JP Z,regex37_offset_name
    CP 45
    JP Z,regex37_offset_name
    CP 34
    JP Z,lexer32_exception_name
    CP 46
    JP Z,lexer32_exception_name
    CP 93
    JP Z,lexer32_exception_name
    CP 44
    JP Z,lexer32_exception_name
    CP 92
    JP Z,lexer32_exception_name
    CP 124
    JP Z,lexer32_exception_name
    CP 47
    JP Z,lexer32_exception_name
    CP 94
    JP Z,lexer39_control_name
    CP 64
    JP Z,lexer32_exception_name
    CP 35
    JR NZ,lexer32_named_variable
    LD A,(CC32_LEX_KIND)
    CP TOK_VAR
    JP NZ,lexer32_unsupported
    CALL source32_take
    LD A,TOK_LASTVAR
    LD (CC32_LEX_KIND),A
    CALL source32_peek
    JP C,source32_lexical_error
    CP 36
    JR Z,lexer42_last_deref
    CP 123
    JR NZ,lexer32_named_variable
lexer42_last_deref:
    LD A,TOK_LASTD
    JP lexer32_emit
lexer32_named_variable:
    CP 43
    JP Z,regex37_offset_name
    CP 45
    JP Z,regex37_offset_name
    CP 48
    JR C,lexer32_variable_identifier
    CP 58
    JP C,regexlex36_number_name
lexer32_variable_identifier:
    CP 58
    JR Z,lexer32_variable_scan
    CALL lexer32_identifier_start
    JP NC,lexer32_unsupported
lexer32_variable_scan:
    CALL lexer32_scan_word
    JP C,parser32_failed
lexer32_variable_classify:
    LD A,(CC32_LEX_KIND)
    CP TOK_AVAR
    JR Z,lexer32_slice_variable
    CP TOK_VAR
    JR NZ,lexer32_variable_value
    LD A,(CC32_LEX_PREVIOUS)
    CP TOK_GLOBSTAR
    JR Z,lexer32_variable_value
    CALL quote59_variable_follow
    CP 91
    LD A,TOK_ELEMVAR
    JR Z,lexer32_variable_kind
    CALL source32_peek
    CP 123
    LD A,TOK_HELEMVAR
    JR NZ,lexer32_variable_value
    JR lexer32_variable_kind
lexer32_slice_variable:
    CALL quote59_variable_follow
    CP 91
    LD A,TOK_ASLICE
    JR Z,lexer32_variable_kind
    CALL source32_peek
    CP 123
    LD A,TOK_HSLICE
    JR NZ,lexer32_variable_value
lexer32_variable_kind:
    LD (CC32_LEX_KIND),A
lexer32_variable_value:
    CALL lexer46_print_variable
    RET C
    LD A,(CC32_LEX_KIND)
    JP lexer32_name_token
lexer32_exception_name:
    LD A,(CC32_LEX_KIND)
    CP TOK_VAR
    JP NZ,lexer32_unsupported
    CALL lexer32_clear
    RET C
    CALL source32_peek
    PUSH AF
    CALL source32_take
    POP AF
    CALL lexer32_append
    RET C
    LD A,TOK_VAR
    JP lexer32_name_token
lexer32_deref:
    LD A,B
    JP lexer32_emit
lexer32_lbrace:
    LD A,(CC59_LEX_HASH_TERM)
    OR A
    JR Z,lexer59_brace_context
    XOR A
    LD (CC59_LEX_HASH_TERM),A
    JP lexer32_anon_hash
lexer59_brace_context:
    LD HL,TOK_FHOPEN
    CALL parser32_token_position
    JP C,parser32_failed
    OR A
    LD A,TOK_FHOPEN
    JP NZ,lexer32_brace_emit
    LD A,(CC32_LEX_PREVIOUS)
    CP TOK_MAP
    JR Z,lexer32_block_check
    CP TOK_GREP
    JR Z,lexer32_block_check
    CP TOK_SORT
    JR NZ,lexer32_brace_context
lexer32_block_check:
    CALL lexer32_mark
    CALL source32_take
    CALL lexer32_trivia
    PUSH AF
    CALL lexer32_restore
    POP AF
    CP 123
    JR Z,lexer59_block_hash
    CP 125
    JP Z,lexer32_syntax
    LD A,(CC32_LEX_PREVIOUS)
    JR lexer32_brace_context
lexer59_block_hash:
    ; Perl yyl_leftcurly: an XREF block starting with { expects a term.
    LD A,1
    LD (CC59_LEX_HASH_TERM),A
    LD A,TOK_LBRACE
    JP lexer32_brace_emit
lexer32_brace_context:
    PUSH AF
    LD HL,TOK_HOPEN
    CALL parser32_token_position
    POP BC
    JP C,parser32_failed
    OR A
    JP NZ,lexer32_hopen
    LD A,B
    CP TOK_SUB
    JR NZ,lexer32_brace_name_done
    XOR A
    LD (CC32_LEX_EXPECT_NAME),A
lexer32_brace_name_done:
    LD HL,lexer32_hash_contexts
    LD B,lexer32_hash_contexts_end-lexer32_hash_contexts
    LD A,(CC32_LEX_PREVIOUS)
lexer32_hash_context_scan:
    CP (HL)
    JR Z,lexer32_anon_hash
    INC HL
    DJNZ lexer32_hash_context_scan
    LD HL,lexer32_hopen_contexts
    LD B,lexer32_hopen_contexts_end-lexer32_hopen_contexts
lexer32_hopen_context_scan:
    CP (HL)
    JR Z,lexer32_hopen
    INC HL
    DJNZ lexer32_hopen_context_scan
    LD A,TOK_LBRACE
    JR lexer32_brace_emit
lexer32_anon_hash:
    LD A,TOK_ANONHASH
    JR lexer32_brace_emit
lexer32_hopen:
    LD A,TOK_HOPEN
lexer32_brace_emit:
    PUSH AF
    CALL source32_take
    POP AF
    JP lexer32_emit
lexer32_paren_keywords:
    DB TOK_UNDEF,TOK_UNDEFP
    DB TOK_ALARM,TOK_ALARMP
    DB TOK_EXIT,TOK_EXITP
    DB TOK_REVERSE,TOK_REVERSEP
    DB TOK_UC,TOK_UCP
    DB TOK_LC,TOK_LCP
    DB TOK_SLEEP,TOK_SLEEPP
    DB TOK_CHOMP,TOK_CHOMPP
    DB TOK_RINDEX,TOK_RINDEXP
    DB TOK_READLINE,TOK_READLINEP,TOK_SELECTIO,TOK_SELECTIOP
    DB TOK_OPEN,TOK_OPENP
    DB TOK_CLOSE,TOK_CLOSEP
    DB TOK_READ,TOK_READP
    DB TOK_SEEK,TOK_SEEKP
    DB TOK_TIE,TOK_TIEP
    DB TOK_TIED,TOK_TIEDP
    DB TOK_UNTIE,TOK_UNTIEP
    DB TOK_FILENO,TOK_FILENOP
    DB TOK_TELL,TOK_TELLP
    DB TOK_EOF,TOK_EOFP
    DB TOK_BINMODE,TOK_BINMODEP
    DB TOK_MAP,TOK_MAPP,TOK_GREP,TOK_GREPP
    DB TOK_RAND,TOK_RANDP,TOK_SRAND,TOK_SRANDP
    DB TOK_SPLIT,TOK_SPLITP
    DB TOK_POS,TOK_POSP
    DB TOK_ORD,TOK_ORDP,TOK_CHR,TOK_CHRP,TOK_VEC,TOK_VECP
    DB TOK_SPRINTF,TOK_SPRINTFP,TOK_PACK,TOK_PACKP,TOK_UNPACK,TOK_UNPACKP
    DB TOK_BLESS,TOK_BLESSP,TOK_CALLER,TOK_CALLERP
    DB TOK_LENGTH,TOK_LENGTHP,TOK_INDEX,TOK_INDEXP,TOK_SUBSTR,TOK_SUBSTRP
    DB TOK_JOIN,TOK_JOINP,TOK_REF,TOK_REFP,TOK_EXISTS,TOK_EXISTSP
    DB TOK_DELETE,TOK_DELETEP,TOK_SCALAR,TOK_SCALARP,TOK_PUSH,TOK_PUSHP
    DB TOK_UNSHIFT,TOK_UNSHIFTP,TOK_DEFINED,TOK_DEFINEDP,TOK_PRINT,TOK_PRINTP
lexer32_paren_keywords_end:
lexer32_hash_contexts:
    DB TOK_AAND,TOK_AOR,TOK_ADOR
    DB TOK_DIAGNOSTIC
    DB TOK_BLESS
    DB TOK_EQUAL,TOK_COMMA,TOK_LPAREN,TOK_LBRACKET,TOK_PLUS,TOK_RETURN
    DB TOK_QUESTION,TOK_COLON,TOK_OR,TOK_DOR,TOK_AND,TOK_PRINT,TOK_PRINTP
lexer32_hash_contexts_end:
lexer32_hopen_contexts:
    DB TOK_ARROW,TOK_DOLLAR,TOK_ATD,TOK_HASHD,TOK_HELEMVAR,TOK_STAR,TOK_HSLICE,TOK_CODEREF,TOK_AMP,TOK_GLOBSTAR
lexer32_hopen_contexts_end:

lexer32_keywords:
    DB 4,TOK_CHOMP,"chop"
    DB 4,TOK_TIME,"time"
    DB 4,TOK_TIME,"wait"
    DB 5,TOK_ALARM,"alarm"
    DB 4,TOK_EXIT,"exit"
    DB 7,TOK_REVERSE,"reverse"
    DB 2,TOK_LC,"lc"
    DB 2,TOK_UC,"uc"
    DB 7,TOK_UC,"ucfirst"
    DB 9,TOK_UC,"quotemeta"
    DB 5,TOK_SLEEP,"sleep"
    DB 5,TOK_CHOMP,"chomp"
    DB 8,TOK_READLINE,"readline"
    DB 6,TOK_SELECTIO,"select"
    DB 4,TOK_OPEN,"open"
    DB 5,TOK_CLOSE,"close"
    DB 4,TOK_READ,"read"
    DB 4,TOK_SEEK,"seek"
    DB 3,TOK_TIE,"tie"
    DB 4,TOK_TIED,"tied"
    DB 5,TOK_UNTIE,"untie"
    DB 6,TOK_FILENO,"fileno"
    DB 4,TOK_TELL,"tell"
    DB 3,TOK_EOF,"eof"
    DB 7,TOK_BINMODE,"binmode"
    DB 4,TOK_RAND,"rand"
    DB 5,TOK_SRAND,"srand"
    DB 5,TOK_SPLIT,"split"
    DB 3,TOK_POS,"pos"
    DB 2,TOK_TSTART,"tr"
    DB 1,TOK_TSTART,"y"
    DB 1,TOK_SSTART,"s"
    DB 1,TOK_MSTART,"m"
    DB 2,TOK_QRSTART,"qr"
    DB 4,TOK_GOTO,"goto"
    DB 3,TOK_ORD,"ord"
    DB 3,TOK_CHR,"chr"
    DB 3,TOK_VEC,"vec"
    DB 7,TOK_SPRINTF,"sprintf"
    DB 4,TOK_PACK,"pack"
    DB 6,TOK_UNPACK,"unpack"
    DB 1,TOK_REPEAT,"x"
    DB 2,TOK_DO,"do"
    DB 4,TOK_EVAL,"eval"
    DB 3,TOK_USE,"use"
    DB 2,TOK_NO,"no"
    DB 5,TOK_BEGIN,"BEGIN"
    DB 9,TOK_UNITCHECK,"UNITCHECK"
    DB 5,TOK_CHECK,"CHECK"
    DB 4,TOK_INIT,"INIT"
    DB 3,TOK_END,"END"
    DB 7,TOK_REQUIRE,"require"
    DB 7,253,"__END__"
    DB 8,252,"__DATA__"
    DB 5,TOK_BLESS,"bless"
    DB 6,TOK_CALLER,"caller"
    DB 7,TOK_PACKAGE,"package"
    DB 5,TOK_LOCAL,"local"
    DB 3,TOK_OUR,"our"
    DB 11,254,"__PACKAGE__"
    DB 1,255,"m"
    DB 1,255,"s"
    DB 2,255,"tr"
    DB 1,255,"y"
    DB 2,255,"qr"
    DB 3,TOK_MAP,"map"
    DB 4,TOK_GREP,"grep"
    DB 4,TOK_SORT,"sort"
    DB 6,TOK_LENGTH,"length"
    DB 6,TOK_RINDEX,"rindex"
    DB 5,TOK_INDEX,"index"
    DB 6,TOK_SUBSTR,"substr"
    DB 4,TOK_JOIN,"join"
    DB 3,TOK_REF,"ref"
    DB 4,TOK_KEYS,"keys"
    DB 6,TOK_VALUES,"values"
    DB 6,TOK_EXISTS,"exists"
    DB 6,TOK_DELETE,"delete"
    DB 3,TOK_FOR,"for"
    DB 7,TOK_FOR,"foreach"
    DB 6,TOK_UNLESS,"unless"
    DB 5,TOK_UNTIL,"until"
    DB 4,TOK_LAST,"last"
    DB 4,TOK_NEXT,"next"
    DB 4,TOK_REDO,"redo"
    DB 9,TOK_WANTARRAY,"wantarray"
    DB 6,TOK_SCALAR,"scalar"
    DB 4,TOK_PUSH,"push"
    DB 3,TOK_POP,"pop"
    DB 5,TOK_SHIFT,"shift"
    DB 7,TOK_UNSHIFT,"unshift"
    DB 2,TOK_QW,"qw"
    DB 3,TOK_SUB,"sub"
    DB 6,TOK_RETURN,"return"
    DB 2,TOK_MY,"my"
    DB 5,TOK_PRINT,"print"
    DB 2,TOK_IF,"if"
    DB 5,TOK_ELSIF,"elsif"
    DB 4,TOK_ELSE,"else"
    DB 5,TOK_WHILE,"while"
    DB 4,TOK_DIAGNOSTIC,"warn"
    DB 3,TOK_DIAGNOSTIC,"die"
    DB 1,TOK_QSTART,"q"
    DB 2,TOK_QQ,"qq"
    DB 3,TOK_WAND,"and"
    DB 2,TOK_WOR,"or"
    DB 3,TOK_WOR,"xor"
    DB 3,TOK_WNOT,"not"
    DB 7,TOK_DEFINED,"defined"
    DB 5,TOK_UNDEF,"undef"
    DB 2,TOK_SEQ,"eq"
    DB 2,TOK_SNE,"ne"
    DB 2,TOK_SLT,"lt"
    DB 2,TOK_SLE,"le"
    DB 2,TOK_SGT,"gt"
    DB 2,TOK_SGE,"ge"
    DB 3,TOK_SCMP,"cmp"
    DB 0

lexer32_operator:
    CP 60
    JP Z,heredoc59_operator
    JP lexer47_not_angle
lexer59_angle_restore:
    LD A,60
lexer59_angle_ready:
    CP 60
    JR NZ,lexer47_not_angle
    LD HL,TOK_ANGLEOPEN
    CALL parser32_token_position
    RET C
    OR A
    JR Z,lexer47_not_angle
    CALL source32_take
    CALL source32_peek
    CP 60
    JP Z,lexer48_safe_diamond
    LD A,TOK_ANGLEOPEN
    JP lexer32_emit
lexer47_not_angle:
    CALL source32_peek
    CP 94
    JP Z,bytelex32_xor
    CP 126
    JP Z,bytelex32_not
    CP 59
    JP Z,lexer32_op_59
    CP 44
    JP Z,lexer32_op_44
    CP 40
    JP Z,lexer32_op_40
    CP 41
    JP Z,lexer32_op_41
    CP 91
    JP Z,lexer32_op_91
    CP 93
    JP Z,lexer32_op_93
    CP 125
    JP Z,lexer32_op_125
    CP 63
    JP Z,lexer32_op_63
    CP 58
    JP Z,lexer32_op_58
    CP 43
    JP Z,lexer32_op_43
    CP 45
    JP Z,lexer32_op_45
    CP 42
    JP Z,lexer32_op_42
    CP 47
    JP Z,lexer32_op_47
    CP 46
    JP Z,lexer32_op_46
    CP 61
    JP Z,lexer32_op_61
    CP 33
    JP Z,lexer32_op_33
    CP 60
    JP Z,lexer32_op_60
    CP 62
    JP Z,lexer32_op_62
    CP 38
    JP Z,lexer32_op_38
    CP 124
    JP Z,lexer32_op_124
    JP source32_lexical_error
lexer32_op_59:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_SEMI
    JP lexer32_emit
lexer32_op_44:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_COMMA
    JP lexer32_emit
lexer32_op_40:
    LD A,(CC32_LEX_PREVIOUS)
    CP TOK_SUB
    JR NZ,lexer32_open_paren
    XOR A
    LD (CC32_LEX_EXPECT_NAME),A
lexer32_open_paren:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_LPAREN
    JP lexer32_emit
lexer32_op_41:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_RPAREN
    JP lexer32_emit
lexer32_op_91:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_LBRACKET
    JP lexer32_emit
lexer32_op_93:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_RBRACKET
    JP lexer32_emit
lexer32_op_125:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_RBRACE
    JP lexer32_emit
lexer32_op_63:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_QUESTION
    JP lexer32_emit
lexer32_op_58:
    CALL source32_take
    JP C,parser32_failed
    CALL source32_peek
    CP 58
    JP Z,lexer32_pair_58_58
    LD A,TOK_COLON
    JP lexer32_emit
lexer32_op_43:
    CALL source32_take
    JP C,parser32_failed
    CALL source32_peek
    CP 43
    JP Z,lexer32_pair_43_43
    CP 61
    JP Z,lexer32_pair_43_61
    LD A,TOK_PLUS
    JP lexer32_emit
lexer32_op_45:
    CALL lexer59_filetest
    RET C
    RET NZ
    CALL source32_take
    JP C,parser32_failed
    CALL source32_peek
    CP 45
    JP Z,lexer32_pair_45_45
    CP 62
    JP Z,lexer32_pair_45_62
    CP 61
    JP Z,lexer32_pair_45_61
    LD A,TOK_MINUS
    JP lexer32_emit
lexer32_op_42:
    LD HL,TOK_GLOBSTAR
    CALL parser32_token_position
    JP C,parser32_failed
    OR A
    JP NZ,symbollex32_glob
    CALL source32_take
    JP C,parser32_failed
    CALL source32_peek
    CP 61
    JP Z,lexer32_pair_42_61
    CP 42
    JP Z,lexer32_pair_42_42
    LD A,TOK_STAR
    JP lexer32_emit
lexer32_op_47:
    CALL regexlex36_slash
    RET C
    RET NZ
    CALL source32_take
    JP C,parser32_failed
    CALL source32_peek
    CP 61
    JP Z,lexer32_pair_47_61
    CP 47
    JP Z,lexer32_pair_47_47
    LD A,TOK_SLASH
    JP lexer32_emit
lexer32_op_46:
    CALL source32_take
    JP C,parser32_failed
    CALL source32_peek
    CP 61
    JP Z,lexer32_pair_46_61
    CP 46
    JP Z,lexer32_pair_46_46
    LD A,TOK_DOT
    JP lexer32_emit
lexer32_op_61:
    CALL source32_take
    JP C,parser32_failed
    CALL source32_peek
    CP 126
    JP Z,regexlex36_bind
    CP 61
    JP Z,lexer32_pair_61_61
    CP 62
    JP Z,lexer32_pair_61_62
    LD A,TOK_EQUAL
    JP lexer32_emit
lexer32_op_33:
    CALL source32_take
    JP C,parser32_failed
    CALL source32_peek
    CP 126
    JP Z,regexlex36_notbind
    CP 61
    JP Z,lexer32_pair_33_61
    LD A,TOK_NOT
    JP lexer32_emit
lexer32_op_60:
    CALL source32_take
    JP C,parser32_failed
    CALL source32_peek
    CP 61
    JP Z,lexer32_pair_60_61
    CP 60
    JP Z,lexer32_pair_60_60
    LD A,TOK_LT
    JP lexer32_emit
lexer32_op_62:
    CALL source32_take
    JP C,parser32_failed
    CALL source32_peek
    CP 61
    JP Z,lexer32_pair_62_61
    CP 62
    JP Z,lexer32_pair_62_62
    LD A,TOK_GT
    JP lexer32_emit
lexer32_op_38:
    CALL source32_take
    JP C,parser32_failed
    CALL source32_peek
    CP 38
    JP Z,lexer32_pair_38_38
    JP symbollex32_amp
lexer32_op_124:
    CALL source32_take
    JP C,parser32_failed
    CALL source32_peek
    CP 124
    JP Z,lexer32_pair_124_124
    JP bytelex32_or
lexer32_pair_43_61:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_AADD
    JP lexer32_emit
lexer32_pair_45_61:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_ASUB
    JP lexer32_emit
lexer32_pair_42_61:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_AMUL
    JP lexer32_emit
lexer32_pair_47_61:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_ADIV
    JP lexer32_emit
lexer32_pair_46_61:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_ACAT
    JP lexer32_emit
lexer32_pair_47_47:
    CALL source32_take
    JP C,parser32_failed
    CALL source32_peek
    CP 61
    JP Z,lexer32_assign_ador
    LD A,TOK_DOR
    JP lexer32_emit
lexer32_pair_61_61:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_EQ
    JP lexer32_emit
lexer32_pair_61_62:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_COMMA
    JP lexer32_emit
lexer32_pair_33_61:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_NE
    JP lexer32_emit
lexer32_pair_60_61:
    CALL source32_take
    JP C,parser32_failed
    CALL source32_peek
    CP 62
    JP Z,lexer32_ncmp
    LD A,TOK_LE
    JP lexer32_emit
lexer32_pair_62_61:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_GE
    JP lexer32_emit
lexer32_pair_38_38:
    CALL source32_take
    JP C,parser32_failed
    CALL source32_peek
    CP 61
    JP Z,lexer32_assign_aand
    LD A,TOK_AND
    JP lexer32_emit
lexer32_pair_124_124:
    CALL source32_take
    JP C,parser32_failed
    CALL source32_peek
    CP 61
    JP Z,lexer32_assign_aor
    LD A,TOK_OR
    JP lexer32_emit
lexer32_pair_42_42:
    JP lexer32_unsupported
lexer32_pair_46_46:
    CALL source32_take
    CALL source32_peek
    CP 46
    LD A,TOK_RANGE
    JP NZ,lexer32_emit
    CALL source32_take
    LD A,TOK_RANGE3
    JP lexer32_emit
lexer32_pair_60_60:
    JP bytelex32_shl
lexer32_pair_62_62:
    JP bytelex32_shr
lexer32_pair_58_58:
    JP lexer32_unsupported
lexer32_ncmp:
    CALL source32_take
    JP C,parser32_failed
    LD A,TOK_NCMP
    JP lexer32_emit

; require accepts both a bare module name and q/qq expressions.
lexer32_require_word:
    LD A,(CC32_LEX_PREFIX_LENGTH)
    CP 1
    JR Z,lexer32_require_q
    CP 2
    JP NZ,lexer32_identifier
    LD A,(CC32_LEX_PREFIX+1)
    CP 113
    JP NZ,lexer32_identifier
lexer32_require_q:
    LD A,(CC32_LEX_PREFIX)
    CP 113
    JP Z,lexer32_keyword
    JP lexer32_identifier

lexer32_phase_keywords:
    DB 5,TOK_BEGIN,"BEGIN"
    DB 9,TOK_UNITCHECK,"UNITCHECK"
    DB 5,TOK_CHECK,"CHECK"
    DB 4,TOK_INIT,"INIT"
    DB 3,TOK_END,"END"
    DB 0

regex37_offset_name:
    CALL lexer32_clear
    RET C
    CALL source32_take
    CALL lexer32_append
    RET C
    JP lexer32_variable_classify

; Whitespace after a bare interpolated name belongs to the quoted text.
; Inside explicit delimiters, ordinary expression trivia is still skipped.
quote59_variable_follow:
    LD HL,(QI42_COUNT)
    LD DE,(QI42_COUNT+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,lexer32_trivia
    LD HL,(QI42_DEPTH)
    LD DE,(QI42_DEPTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,lexer32_trivia
    JP source32_peek
