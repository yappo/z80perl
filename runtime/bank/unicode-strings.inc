; Byte-range kernels stay byte-based. This layer reconciles mixed Latin-1
; and UTF-8 inputs before copying or comparing their bytes.
U51_PAIR_LEFT EQU 0xE900
U51_PAIR_RIGHT EQU 0xE904
U51_PAIR_A EQU 0xE908
U51_PAIR_B EQU 0xE90C
U51_PAIR_RESULT EQU 0xE910
U51_PAIR_ERROR EQU 0xE914
U51_PAIR_FLAGS EQU 0xE915
U51_PAIR_OWNED EQU 0xE916
U51_PAIR_ORIGINAL EQU 0xE917
U51_PAIR_PTR_LEFT EQU 0xE918
U51_PAIR_PTR_RIGHT EQU 0xE91A
U51_SPLICE_START EQU 0xE91C
U51_SPLICE_END EQU 0xE920
P51_FLAGS EQU 0xE379

; Borrowed left DE:HL / right P32_OTHER -> A/B. Only mixed inputs allocate.
unicode51_pair:
    LD (U51_PAIR_LEFT),HL
    LD (U51_PAIR_LEFT+2),DE
    LD (U51_PAIR_A),HL
    LD (U51_PAIR_A+2),DE
    LD HL,P32_OTHER
    LD DE,U51_PAIR_RIGHT
    LD BC,4
    LDIR
    LD HL,P32_OTHER
    LD DE,U51_PAIR_B
    LD BC,4
    LDIR
    XOR A
    LD (U51_PAIR_OWNED),A
    LD HL,(U51_PAIR_LEFT)
    LD DE,(U51_PAIR_LEFT+2)
    CALL unicode51_flag
    RET C
    LD (U51_PAIR_ORIGINAL),A
    LD (U51_PAIR_FLAGS),A
    LD HL,(U51_PAIR_RIGHT)
    LD DE,(U51_PAIR_RIGHT+2)
    CALL unicode51_flag
    RET C
    LD B,A
    LD A,(U51_PAIR_FLAGS)
    CP B
    JR Z,unicode51_pair_done
    LD A,V51_UTF8
    LD (U51_PAIR_FLAGS),A
    LD A,1
    LD (U51_PAIR_OWNED),A
    LD HL,0
    LD (U51_PAIR_A),HL
    LD (U51_PAIR_A+2),HL
    LD (U51_PAIR_B),HL
    LD (U51_PAIR_B+2),HL
    LD HL,(U51_PAIR_LEFT)
    LD DE,(U51_PAIR_LEFT+2)
    CALL unicode51_upgrade
    JR C,unicode51_pair_failed
    LD (U51_PAIR_A),HL
    LD (U51_PAIR_A+2),DE
    LD HL,(U51_PAIR_RIGHT)
    LD DE,(U51_PAIR_RIGHT+2)
    CALL unicode51_upgrade
    JR C,unicode51_pair_failed
    LD (U51_PAIR_B),HL
    LD (U51_PAIR_B+2),DE
unicode51_pair_done:
    XOR A
    RET
unicode51_flag:
    PUSH HL
    PUSH DE
    CALL sv32_view
    JR C,unicode51_flag_done
    LD DE,3
    ADD HL,DE
    LD A,(HL)
    AND V51_UTF8
unicode51_flag_done:
    POP DE
    POP HL
    RET
unicode51_pair_clear:
    LD A,(U51_PAIR_OWNED)
    OR A
    RET Z
    LD HL,U51_PAIR_A
    CALL sv32_clear_owner
    RET C
    LD HL,U51_PAIR_B
    JP sv32_clear_owner
unicode51_pair_failed:
    LD (U51_PAIR_ERROR),A
    CALL unicode51_pair_clear
    LD A,(U51_PAIR_ERROR)
    SCF
    RET
unicode51_pair_complete:
    JR C,unicode51_pair_failed
    LD (U51_PAIR_RESULT),HL
    LD (U51_PAIR_RESULT+2),DE
    CALL unicode51_pair_clear
    RET C
    LD HL,(U51_PAIR_RESULT)
    LD DE,(U51_PAIR_RESULT+2)
    XOR A
    RET
pv32_concat:
    CALL unicode51_pair
    RET C
    LD HL,U51_PAIR_B
    LD DE,P32_OTHER
    LD BC,4
    LDIR
    LD HL,(U51_PAIR_A)
    LD DE,(U51_PAIR_A+2)
    CALL pv32_concat_bytes
    JP unicode51_pair_complete
pv32_splice:
    CALL unicode51_pair
    RET C
    LD A,(U51_PAIR_OWNED)
    OR A
    JR Z,unicode51_splice_copy
    LD A,(U51_PAIR_ORIGINAL)
    OR A
    JR NZ,unicode51_splice_copy
    ; Byte positions in the old Latin-1 value are character positions in
    ; the promoted UTF-8 value. Translate both endpoints before copying.
    LD HL,P32_OFFSET
    LD DE,P32_COUNT
    LD BC,U51_SPLICE_END
    CALL substr32_add
    JP C,unicode51_pair_failed
    LD HL,P32_OFFSET
    LD DE,U51_TARGET
    LD BC,4
    LDIR
    LD HL,(U51_PAIR_A)
    LD DE,(U51_PAIR_A+2)
    CALL unicode51_offset
    JP C,unicode51_pair_failed
    LD (U51_SPLICE_START),HL
    LD (U51_SPLICE_START+2),DE
    LD HL,U51_SPLICE_END
    LD DE,U51_TARGET
    LD BC,4
    LDIR
    LD HL,(U51_PAIR_A)
    LD DE,(U51_PAIR_A+2)
    CALL unicode51_offset
    JP C,unicode51_pair_failed
    LD (U51_SPLICE_END),HL
    LD (U51_SPLICE_END+2),DE
    LD HL,U51_SPLICE_END
    LD DE,U51_SPLICE_START
    LD BC,P32_COUNT
    CALL substr32_sub
    JP C,unicode51_pair_failed
    LD HL,U51_SPLICE_START
    LD DE,P32_OFFSET
    LD BC,4
    LDIR
unicode51_splice_copy:
    LD HL,U51_PAIR_B
    LD DE,P32_OTHER
    LD BC,4
    LDIR
    LD HL,(U51_PAIR_A)
    LD DE,(U51_PAIR_A+2)
    CALL pv32_splice_bytes
    JP unicode51_pair_complete

; Two owner cells HL and DE: reconcile their representations in place.
; Used by comparisons; source scalars and variables are not modified.
unicode51_align:
    LD (U51_PAIR_PTR_LEFT),HL
    LD (U51_PAIR_PTR_RIGHT),DE
    PUSH HL
    EX DE,HL
    CALL named32_read_id
    LD (P32_OTHER),HL
    LD (P32_OTHER+2),DE
    POP HL
    CALL named32_read_id
    CALL unicode51_pair
    RET C
    LD A,(U51_PAIR_OWNED)
    OR A
    RET Z
    LD HL,(U51_PAIR_PTR_LEFT)
    CALL sv32_clear_owner
    RET C
    LD HL,(U51_PAIR_PTR_RIGHT)
    CALL sv32_clear_owner
    RET C
    LD HL,U51_PAIR_A
    LD DE,(U51_PAIR_PTR_LEFT)
    LD BC,4
    LDIR
    LD HL,U51_PAIR_B
    LD DE,(U51_PAIR_PTR_RIGHT)
    LD BC,4
    LDIR
    XOR A
    LD (U51_PAIR_OWNED),A
    RET

X51_JOIN_UTF8 EQU 0xC144
run32_join_piece:
    LD A,(X51_JOIN_BYTES)
    OR A
    JP NZ,run32_join_piece_bytes
    CALL unicode51_flag
    RET C
    LD B,A
    LD A,(X51_JOIN_UTF8)
    OR B
    LD (X51_JOIN_UTF8),A
    LD A,(X32_JOIN_MODE)
    OR A
    JP Z,run32_join_piece_bytes
    LD A,(X51_JOIN_UTF8)
    OR A
    JP Z,run32_join_piece_bytes
    LD A,B
    OR A
    JP NZ,run32_join_piece_bytes
    CALL unicode51_upgrade
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    CALL run32_join_piece_bytes
    PUSH AF
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    POP AF
    RET
unicode51_join_remeasure:
    LD A,(X51_JOIN_UTF8)
    OR A
    JP Z,run51_join_allocate
    LD HL,0
    LD (X32_JOIN_LENGTH),HL
    LD (X32_JOIN_LENGTH+2),HL
    LD A,2
    LD (X32_JOIN_MODE),A
    JP run32_join_reset

unicode51_language_concat:
    CALL unicode51_bytes
    RET C
    OR A
    JP Z,pv32_concat
    CALL pv32_concat_bytes
    RET C
    JP unicode51_clear_utf8
unicode51_language_align:
    CALL unicode51_bytes
    RET C
    OR A
    JP Z,unicode51_align
    PUSH DE
    CALL named32_read_id
    CALL unicode51_clear_utf8
    POP HL
    RET C
    CALL named32_read_id
    JP unicode51_clear_utf8
unicode51_repeat_flag:
    CALL unicode51_flag
    RET C
    PUSH AF
    CALL unicode51_bytes
    POP BC
    RET C
    OR A
    JR Z,unicode51_repeat_chars
    XOR A
    RET
unicode51_repeat_chars:
    LD A,B
    OR A
    RET
X51_JOIN_BYTES EQU 0xC146
unicode51_join_mode:
    CALL unicode51_bytes
    RET C
    LD (X51_JOIN_BYTES),A
    XOR A
    RET

; These byte-format kernels have not yet acquired character-unit semantics.
; Reject a flagged value explicitly instead of treating UTF-8 bytes as chars.
unicode51_require_bytes:
    CALL unicode51_flag
    RET C
    OR A
    RET Z
    LD A,MM_E_UNSUPPORTED
    SCF
    RET
