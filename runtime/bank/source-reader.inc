; Read the compiler-owned immutable input buffer. Position, length, line and
; byte column are u32. Cache a physical contiguous range, never assume its
; CPU window remains selected across another helper/OP/context operation.
; peek/take: A=byte/NC; A=0/C at EOF with CC32_ERRNO=0; otherwise error/C.
CC32_CACHE_VALID EQU 0xC0D0
CC32_CACHE_PAGE EQU 0xC0D2
CC32_CACHE_POSITION EQU 0xC0D4
CC32_CACHE_COUNT EQU 0xC0D8
CC32_CACHE_OFFSET EQU 0xC0DA
CC32_BYTE EQU 0xC0DC
CC32_DELTA EQU 0xC0DE
MM_E_LEXICAL EQU 31

source32_peek:
    LD A,(CC32_SOURCE_END)
    OR A
    JR Z,source32_peek_active
    XOR A
    SCF
    RET
source32_peek_active:
    LD A,(CC32_ERRNO)
    OR A
    JP NZ,parser32_sticky_error
    LD HL,(CC32_POSITION+2)
    LD DE,(CC32_LENGTH+2)
    OR A
    SBC HL,DE
    JR C,source32_in_range
    JR NZ,source32_outside
    LD HL,(CC32_POSITION)
    LD DE,(CC32_LENGTH)
    OR A
    SBC HL,DE
    JR C,source32_in_range
    JR NZ,source32_outside
    XOR A
    SCF
    RET
source32_outside:
    LD A,MM_E_RANGE
    JP parser32_failed
source32_in_range:
    LD A,(CC32_CACHE_VALID)
    OR A
    JR Z,source32_resolve
    LD HL,(CC32_POSITION)
    LD DE,(CC32_CACHE_POSITION)
    OR A
    SBC HL,DE
    LD (CC32_DELTA),HL
    LD HL,(CC32_POSITION+2)
    LD DE,(CC32_CACHE_POSITION+2)
    SBC HL,DE
    JR NZ,source32_resolve
    LD HL,(CC32_DELTA)
    LD DE,(CC32_CACHE_COUNT)
    OR A
    SBC HL,DE
    JR C,source32_read
source32_resolve:
    LD HL,CC32_POSITION
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(CC32_SOURCE)
    LD DE,(CC32_SOURCE+2)
    CALL buf_page
    JP C,parser32_failed
    LD (CC32_CACHE_PAGE),HL
    LD (CC32_CACHE_OFFSET),DE
    LD HL,4096
    OR A
    SBC HL,DE
    LD (CC32_CACHE_COUNT),HL
    LD HL,(CC32_LENGTH)
    LD DE,(CC32_POSITION)
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,(CC32_LENGTH+2)
    LD DE,(CC32_POSITION+2)
    SBC HL,DE
    LD A,H
    OR L
    JR NZ,source32_cache_extent
    LD HL,(CC32_CACHE_COUNT)
    OR A
    SBC HL,BC
    JR C,source32_cache_extent
    LD (CC32_CACHE_COUNT),BC
source32_cache_extent:
    LD HL,CC32_POSITION
    LD DE,CC32_CACHE_POSITION
    LD BC,4
    LDIR
    LD HL,0
    LD (CC32_DELTA),HL
    LD A,1
    LD (CC32_CACHE_VALID),A
source32_read:
    IN A,(0x8D)
    LD H,A
    IN A,(0x8C)
    LD L,A
    PUSH HL
    LD HL,(CC32_CACHE_PAGE)
    LD A,L
    OUT (0x8C),A
    LD A,H
    OUT (0x8D),A
    LD HL,(CC32_CACHE_OFFSET)
    LD DE,(CC32_DELTA)
    ADD HL,DE
    LD DE,0x6000
    ADD HL,DE
    LD C,(HL)
    POP HL
    LD A,L
    OUT (0x8C),A
    LD A,H
    OUT (0x8D),A
    LD A,C
    LD (CC32_BYTE),A
    OR A
    RET
source32_take:
    CALL source32_peek
    RET C
source32_consume:
    LD HL,CC32_POSITION
    CALL source32_increment
    JP C,parser32_failed
    LD A,(CC32_BYTE)
    CP 10
    JR Z,source32_newline
    LD HL,CC32_COLUMN
    CALL source32_increment
    JR source32_consumed
source32_newline:
    LD HL,CC32_LINE
    CALL source32_increment
    JR C,source32_consumed
    LD HL,0
    LD (CC32_COLUMN+2),HL
    INC HL
    LD (CC32_COLUMN),HL
    LD A,(HD59_PENDING)
    OR A
    JP NZ,heredoc59_newline
source32_consumed:
    JP C,parser32_failed
    LD A,(CC32_BYTE)
    OR A
    RET
source32_increment:
    ; The overwhelmingly common non-carry case needs neither a four-byte
    ; overflow scan nor a loop. The checked slow path leaves FFFFFFFF intact.
    LD A,(HL)
    CP 255
    JR Z,source32_increment_slow
    INC (HL)
    XOR A
    RET
source32_increment_slow:
    PUSH HL
    LD B,4
    LD A,255
source32_increment_check:
    AND (HL)
    INC HL
    DJNZ source32_increment_check
    POP HL
    CP 255
    JR Z,source32_increment_overflow
    LD B,4
source32_increment_byte:
    INC (HL)
    JR NZ,source32_increment_done
    INC HL
    DJNZ source32_increment_byte
source32_increment_overflow:
    LD A,MM_E_OVERFLOW
    SCF
    RET
source32_increment_done:
    XOR A
    RET
source32_rewind:
    LD HL,0
    LD (CC32_POSITION),HL
    LD (CC32_POSITION+2),HL
    LD (CC32_LINE+2),HL
    LD (CC32_COLUMN+2),HL
    INC HL
    LD (CC32_LINE),HL
    LD (CC32_COLUMN),HL
    XOR A
    LD (CC32_CACHE_VALID),A
    RET
; Source bytes are interpreted in their lexical context. Controls, including
; NUL, are valid inside quoted values and generated eval sources (Perl Q/E).
; Do not reject them in a whole-source pass before the lexer sees quotes.
CC59_SOURCE_UTF8 EQU 0xC15D
source32_prepare:
    XOR A
    LD (CC59_SOURCE_UTF8),A
    LD HL,(CC32_SOURCE)
    LD DE,(CC32_SOURCE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,source59_prepared
    CALL buf_length
    RET C
    LD A,(BF_CACHE+20)
    AND V51_UTF8
    LD (CC59_SOURCE_UTF8),A
source59_prepared:
    JP source32_rewind
source32_lexical_error:
    LD A,MM_E_LEXICAL
    JP parser32_failed

; Keep trivia scans with the byte reader so long whitespace/comment runs
; do not cross the bank gate for every byte.
; Peek trivia without accidentally testing a stale character after EOF.
lexer32_space:
    CALL source32_peek
    RET C
    CP 32
    JR Z,lexer32_skip_space
    CP 9
    JR Z,lexer32_skip_space
    CP 10
    JR Z,lexer32_skip_space
    CP 13
    RET NZ
lexer32_skip_space:
    CALL source32_consume
    RET C
    JR lexer32_space
lexer32_trivia:
    CALL lexer32_space
    RET C
    CP 61
    JP Z,module32_pod
    CP 35
    RET NZ
    CALL line59_directive
    RET C
    OR A
    JR NZ,lexer32_trivia
lexer32_comment:
    CALL source32_peek
    RET C
    CP 32
    JR C,stream32_comment_special
    CP 127
    JR NC,stream32_comment_special
    CALL source32_scan_comment
    RET C
    JR lexer32_comment
stream32_comment_special:
    CALL source32_take
    RET C
    CP 10
    JR NZ,lexer32_comment
    JP lexer32_trivia

; B8: scan printable ASCII runs inside one cached
; source page. All other bytes use the original consume/error paths.
; Source owner lives in the compiler context. Preserve window 6 on return.
STREAM32_START EQU 0xC150
STREAM32_COUNT EQU 0xC152
STREAM32_KIND EQU 0xC154
source32_scan_comment:
    LD A,1
    LD (STREAM32_KIND),A
    JP stream32_prepare
source32_scan_printable:
    XOR A
    LD (STREAM32_KIND),A
stream32_prepare:
    LD A,(CC32_BYTE)
    CP 32
    JP C,source32_consume
    CP 127
    JP NC,source32_consume
    ; Keep original increment/error order close to u32 column exhaustion.
    LD HL,(CC32_COLUMN+2)
    LD A,H
    AND L
    CP 255
    JR NZ,stream32_column_safe
    LD HL,(CC32_COLUMN)
    LD DE,0xF000
    OR A
    SBC HL,DE
    JP NC,source32_consume
stream32_column_safe:
    CALL source32_peek
    RET C
    IN A,(0x8D)
    LD H,A
    IN A,(0x8C)
    LD L,A
    PUSH HL
    LD HL,(CC32_CACHE_PAGE)
    LD A,L
    OUT (0x8C),A
    LD A,H
    OUT (0x8D),A
    LD HL,(CC32_CACHE_COUNT)
    LD DE,(CC32_DELTA)
    OR A
    SBC HL,DE
    EX DE,HL
    LD HL,(CC32_CACHE_OFFSET)
    LD BC,(CC32_DELTA)
    ADD HL,BC
    LD BC,0x6000
    ADD HL,BC
    LD (STREAM32_START),HL
stream32_block:
    LD A,D
    OR A
    JR Z,stream32_partial
    LD B,0
    LD C,1
    JR stream32_byte
stream32_partial:
    LD B,E
    LD A,B
    OR A
    JR Z,stream32_scanned
    LD C,0
stream32_byte:
    LD A,(STREAM32_KIND)
    OR A
    JR NZ,stream32_comment_byte
stream32_printable_byte:
    LD A,(HL)
    SUB 32
    CP 95
    JR NC,stream32_scanned
    INC HL
    DJNZ stream32_printable_byte
    JR stream32_block_end
stream32_comment_byte:
    LD A,(HL)
    CP 10
    JR Z,stream32_scanned
    INC HL
    DJNZ stream32_comment_byte
stream32_block_end:
    LD A,C
    OR A
    JR Z,stream32_scanned
    DEC D
    JR stream32_block
stream32_scanned:
    LD DE,(STREAM32_START)
    OR A
    SBC HL,DE
    LD (STREAM32_COUNT),HL
    POP HL
    LD A,L
    OUT (0x8C),A
    LD A,H
    OUT (0x8D),A
    LD BC,(STREAM32_COUNT)
    LD HL,(CC32_POSITION)
    ADD HL,BC
    LD (CC32_POSITION),HL
    LD DE,0
    LD HL,(CC32_POSITION+2)
    ADC HL,DE
    LD (CC32_POSITION+2),HL
    LD HL,(CC32_COLUMN)
    ADD HL,BC
    LD (CC32_COLUMN),HL
    LD HL,(CC32_COLUMN+2)
    ADC HL,DE
    LD (CC32_COLUMN+2),HL
    XOR A
    RET
