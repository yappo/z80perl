; M26 source documentation. Keep source bytes and offsets intact; only the
; Z80 lexer decides which bytes are documentation or follow __END__.
CC32_SOURCE_END EQU 0xC8E4
CC32_IN_TOKEN EQU 0xC8E5

module32_source_end:
    LD A,1
    LD (CC32_SOURCE_END),A
    XOR A
    JP lexer32_emit

; Called by trivia at '='. Only column 1 in statement position starts POD.
; Carry is EOF/error, exactly as for the ordinary trivia reader.
module32_pod:
    LD A,(CC32_IN_TOKEN)
    OR A
    JR NZ,module32_not_pod
    LD HL,(CC32_COLUMN+2)
    LD A,H
    OR L
    JR NZ,module32_not_pod
    LD HL,(CC32_COLUMN)
    DEC HL
    LD A,H
    OR L
    JR NZ,module32_not_pod
    CALL parser32_statement_position
    JP C,parser32_failed
    OR A
    JR Z,module32_not_pod
module32_pod_candidate:
    CALL lexer32_mark
    CALL source32_take
    CALL source32_peek
    JR C,module32_pod_restore
    CP 65
    JR C,module32_pod_restore
    CP 91
    JR C,module32_pod_line
    CP 97
    JR C,module32_pod_restore
    CP 123
    JR C,module32_pod_line
module32_pod_restore:
    CALL lexer32_restore
module32_not_pod:
    LD A,61
    OR A
    RET
; Skip the opening line, then recognize =cut followed by a non-word byte.
; =cut at the start of an ordinary code section opens POD like any =word.
module32_pod_line:
    CALL source32_take
    RET C
    CP 10
    JR NZ,module32_pod_line
module32_pod_next_line:
    CALL source32_peek
    RET C
    CP 61
    JR NZ,module32_pod_line
    CALL source32_take
    CALL source32_peek
    RET C
    CP 99
    JR NZ,module32_pod_line
    CALL source32_take
    CALL source32_peek
    RET C
    CP 117
    JR NZ,module32_pod_line
    CALL source32_take
    CALL source32_peek
    RET C
    CP 116
    JR NZ,module32_pod_line
    CALL source32_take
    CALL source32_peek
    RET C
    CALL lexer32_is_word
    JR C,module32_pod_line
module32_pod_cut_line:
    CALL source32_take
    RET C
    CP 10
    JR NZ,module32_pod_cut_line
    JP lexer32_trivia
