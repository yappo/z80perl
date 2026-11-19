; Compiler-page offsets only. Delimiters and bodies remain in the immutable
; source BUF. The lexer returns to the header, then skips consumed body lines
; when it reaches the header newline. No host rewriting and no length limit.
HD59_ACTIVE EQU 0xc180
HD59_PENDING EQU 0xc181
HD59_QUOTE EQU 0xc182
HD59_MATCH EQU 0xc183
HD59_MARK EQU 0xc184
HD59_LENGTH EQU 0xc188
HD59_RETURN EQU 0xc18c
HD59_SKIP EQU 0xc198
HD59_AFTER EQU 0xc19c
HD59_BODY EQU 0xc1a8
HD59_END EQU 0xc1b4
HD59_LINE EQU 0xc1b8
HD59_INDEX EQU 0xc1c4
HD59_SAVED EQU 0xc1c8
heredoc59_open:
    CALL lexer32_mark
    CALL source32_take
    CALL source32_take
    CALL source32_peek
    PUSH AF
    CALL lexer32_restore
    POP AF
    CP 62
    JP Z,lexer59_angle_restore
    LD A,2
    LD (HD59_ACTIVE),A
    CALL source32_take
    CALL source32_take
    CALL source32_peek
    CP 32
    JR Z,heredoc59_header_skip
    CP 9
    JR Z,heredoc59_header_skip
    CP 39
    JR Z,heredoc59_quoted
    CP 34
    JR Z,heredoc59_quoted
    ; Unquoted word or backslash-word starts immediately after <<.
    CP 92
    LD A,34
    JR NZ,heredoc59_word_mode
    CALL source32_take
    LD A,39
heredoc59_word_mode:
    LD (HD59_QUOTE),A
    LD HL,CC32_POSITION
    LD DE,HD59_MARK
    LD BC,4
    LDIR
    CALL heredoc59_take_word
    JP NC,source32_lexical_error
heredoc59_word_loop:
    CALL heredoc59_take_word
    JR C,heredoc59_word_loop
    CALL heredoc59_marker_length
    JR heredoc59_header_resume
heredoc59_take_word:
    CALL source32_peek
    JR C,heredoc59_not_word
    BIT 7,A
    JR NZ,heredoc59_unicode_word
    CALL lexer32_is_word
    RET NC
    CALL source32_take
    SCF
    RET
heredoc59_unicode_word:
    CALL unicode59_source_mode
    RET Z
    LD HL,CC32_POSITION
    LD DE,HD59_RETURN
    LD BC,12
    LDIR
    CALL unicode51_source_character
    JR C,heredoc59_word_restore
    LD HL,U51_LITERAL_VALUE
    LD DE,U50_PROP_VALUE
    LD BC,4
    LDIR
    LD HL,U51_WORD_PAGE
    LD (U50_PROP_PAGE),HL
    LD HL,U51_WORD_COUNT
    LD (U50_PROP_COUNT),HL
    CALL u50_property
    OR A
    SCF
    RET NZ
heredoc59_word_restore:
    LD HL,HD59_RETURN
    LD DE,CC32_POSITION
    LD BC,12
    LDIR
heredoc59_not_word:
    OR A
    RET
heredoc59_header_space:
    CALL source32_peek
    CP 32
    JR Z,heredoc59_header_skip
    CP 9
    JR Z,heredoc59_header_skip
    CP 39
    JR Z,heredoc59_quoted
    CP 34
    JP NZ,source32_lexical_error
    JR heredoc59_quoted
heredoc59_header_skip:
    CALL source32_take
    JR heredoc59_header_space
heredoc59_quoted:
    LD (HD59_QUOTE),A
    CALL source32_take
    LD HL,CC32_POSITION
    LD DE,HD59_MARK
    LD BC,4
    LDIR
heredoc59_marker:
    CALL source32_peek
    JP C,source32_lexical_error
    LD B,A
    LD A,(HD59_QUOTE)
    CP B
    JR Z,heredoc59_marker_done
    LD A,B
    CP 10
    JP Z,source32_lexical_error
    CALL source32_take
    JR heredoc59_marker
heredoc59_marker_length:
    LD HL,(CC32_POSITION)
    LD BC,(HD59_MARK)
    OR A
    SBC HL,BC
    LD (HD59_LENGTH),HL
    LD HL,(CC32_POSITION+2)
    LD BC,(HD59_MARK+2)
    SBC HL,BC
    LD (HD59_LENGTH+2),HL
    RET
heredoc59_marker_done:
    CALL heredoc59_marker_length
    CALL source32_take
heredoc59_header_resume:
    LD HL,CC32_POSITION
    LD DE,HD59_RETURN
    LD BC,12
    LDIR
    LD A,(HD59_PENDING)
    OR A
    JR Z,heredoc59_header
    LD HL,HD59_AFTER
    LD DE,CC32_POSITION
    LD BC,12
    LDIR
    JR heredoc59_body
heredoc59_header:
    CALL source32_take
    JP C,source32_lexical_error
    CP 10
    JR NZ,heredoc59_header
    LD HL,CC32_POSITION
    LD DE,HD59_SKIP
    LD BC,4
    LDIR
heredoc59_body:
    LD HL,CC32_POSITION
    LD DE,HD59_BODY
    LD BC,12
    LDIR
heredoc59_line:
    LD HL,CC32_POSITION
    LD DE,HD59_LINE
    LD BC,12
    LDIR
    LD HL,0
    LD (HD59_INDEX),HL
    LD (HD59_INDEX+2),HL
    LD A,1
    LD (HD59_MATCH),A
heredoc59_scan:
    CALL source32_peek
    JR C,heredoc59_eof
    CP 10
    JR Z,heredoc59_line_end
    LD B,A
    LD A,(HD59_MATCH)
    OR A
    JR Z,heredoc59_take
    PUSH BC
    CALL heredoc59_length_equal
    POP BC
    JR Z,heredoc59_mismatch
    PUSH BC
    LD HL,CC32_POSITION
    LD DE,HD59_SAVED
    LD BC,4
    LDIR
    LD HL,(HD59_MARK)
    LD BC,(HD59_INDEX)
    ADD HL,BC
    LD (CC32_POSITION),HL
    LD HL,(HD59_MARK+2)
    LD BC,(HD59_INDEX+2)
    ADC HL,BC
    LD (CC32_POSITION+2),HL
    CALL source32_peek
    PUSH AF
    LD HL,HD59_SAVED
    LD DE,CC32_POSITION
    LD BC,4
    LDIR
    POP AF
    POP BC
    CP B
    JR Z,heredoc59_take
heredoc59_mismatch:
    XOR A
    LD (HD59_MATCH),A
heredoc59_take:
    CALL source32_take
    JP C,source32_lexical_error
    LD HL,HD59_INDEX
    CALL source32_increment
    JP C,parser32_failed
    JR heredoc59_scan
heredoc59_eof:
    LD A,(CC32_ERRNO)
    OR A
    JP NZ,parser32_sticky_error
    CALL heredoc59_matches
    JP NZ,source32_lexical_error
    JR heredoc59_found
heredoc59_line_end:
    CALL source32_take
    JP C,parser32_failed
    CALL heredoc59_matches
    JR NZ,heredoc59_line
heredoc59_found:
    LD HL,HD59_LINE
    LD DE,HD59_END
    LD BC,4
    LDIR
    LD HL,CC32_POSITION
    LD DE,HD59_AFTER
    LD BC,12
    LDIR
    LD HL,HD59_BODY
    LD DE,CC32_POSITION
    LD BC,12
    LDIR
    LD A,1
    LD (HD59_PENDING),A
    LD (HD59_ACTIVE),A
    XOR A
    LD (CC32_LEX_CLOSE),A
    LD (CC32_LEX_BRACED),A
    LD (CC32_LEX_PENDING),A
    LD A,(HD59_QUOTE)
    CP 39
    LD A,2
    JR Z,heredoc59_mode
    LD A,1
heredoc59_mode:
    LD (CC32_LEX_QUOTE),A
    JP quote32_started
heredoc59_matches:
    LD A,(HD59_MATCH)
    CP 1
    RET NZ
heredoc59_length_equal:
    LD HL,(HD59_INDEX)
    LD BC,(HD59_LENGTH)
    OR A
    SBC HL,BC
    RET NZ
    LD HL,(HD59_INDEX+2)
    LD BC,(HD59_LENGTH+2)
    SBC HL,BC
    RET
; At the end of body, restore the header before returning STRING/QEND.
heredoc59_quote_boundary:
    LD HL,(CC32_POSITION)
    LD BC,(HD59_END)
    OR A
    SBC HL,BC
    JR NZ,heredoc59_not_end
    LD HL,(CC32_POSITION+2)
    LD BC,(HD59_END+2)
    SBC HL,BC
    JR NZ,heredoc59_not_end
    LD HL,HD59_RETURN
    LD DE,CC32_POSITION
    LD BC,12
    LDIR
    XOR A
    LD (HD59_ACTIVE),A
    RET
heredoc59_not_end:
    LD A,1
    OR A
    RET
; Called after a physical newline, with its updated source position.
heredoc59_newline:
    LD A,(HD59_ACTIVE)
    OR A
    JP NZ,heredoc59_newline_done
    LD HL,(CC32_POSITION)
    LD BC,(HD59_SKIP)
    OR A
    SBC HL,BC
    JP NZ,heredoc59_newline_done
    LD HL,(CC32_POSITION+2)
    LD BC,(HD59_SKIP+2)
    SBC HL,BC
    JP NZ,heredoc59_newline_done
    LD HL,HD59_AFTER
    LD DE,CC32_POSITION
    LD BC,12
    LDIR
    XOR A
    LD (HD59_PENDING),A
heredoc59_newline_done:
    XOR A
    JP source32_consumed

heredoc59_operator:
    CALL lexer32_ahead
    CP 60
    JP NZ,lexer59_angle_restore
    LD HL,TOK_STRING
    CALL parser32_token_position
    RET C
    OR A
    JP NZ,heredoc59_open
    JP lexer59_angle_restore
