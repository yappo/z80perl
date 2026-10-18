; Paired operators have two quoted portions. Only the final delimiter is
; followed by modifiers; RSEP separates the two syntax trees.
RL37_STAGE EQU 0xC58D
RL37_SINGLE EQU 0xC58E
RL37_LITERAL EQU 0xC58F
regex37_stage_init:
    XOR A
    LD (RL37_STAGE),A
    LD (RL37_SINGLE),A
    LD (RL37_LITERAL),A
    LD A,(RL36_KIND)
    CP TOK_SSTART
    JR Z,regex37_two_parts
    CP TOK_TSTART
    RET NZ
regex37_two_parts:
    LD A,1
    LD (RL37_STAGE),A
    RET
regex37_stage_open:
    XOR A
    LD (RL37_SINGLE),A
    LD A,(RL36_CLOSE)
    CP 39
    JR NZ,regex37_stage_token
    LD A,1
    LD (RL37_SINGLE),A
    LD A,(RL36_KIND)
    CP TOK_TSTART
    JR NZ,regex37_stage_token
    LD A,(RL37_STAGE)
    CP 2
    LD A,8
    JR NZ,regex37_literal_flag
    LD A,16
regex37_literal_flag:
    LD B,A
    LD A,(RL37_LITERAL)
    OR B
    LD (RL37_LITERAL),A
regex37_stage_token:
    LD A,(RL37_STAGE)
    CP 2
    LD A,TOK_RSEP
    JP Z,lexer32_emit
    LD A,(RL36_KIND)
    JP lexer32_emit
regex37_separator:
    LD A,2
    LD (RL37_STAGE),A
    LD A,(RL36_OPEN)
    OR A
    JR Z,regex37_reuse_delimiter
    CALL lexer32_space
    JP C,source32_lexical_error
    JP regex37_delimiter_start
regex37_reuse_delimiter:
    LD A,(RL37_LITERAL)
    AND 8
    ADD A,A
    LD B,A
    LD A,(RL37_LITERAL)
    OR B
    LD (RL37_LITERAL),A
    LD HL,1
    LD (RL36_DEPTH),HL
    DEC HL
    LD (RL36_DEPTH+2),HL
    XOR A
    LD (RL36_PENDING),A
    LD A,TOK_RSEP
    JP lexer32_emit
regex37_escape:
    LD A,(RL37_STAGE)
    CP 2
    JP NZ,regex36_escape_raw
    LD A,(RL36_KIND)
    CP TOK_SSTART
    JP NZ,regex36_escape_raw
    LD A,(RL37_SINGLE)
    OR A
    JP NZ,regex37_single_escape
    CALL source32_take
    JP C,source32_lexical_error
    LD (CC32_LEX_CHAR),A
    LD B,A
    LD A,(RL36_CLOSE)
    CP B
    LD A,B
    JP Z,regexlex36_byte
    LD A,(RL36_OPEN)
    CP B
    LD A,B
    JP Z,regexlex36_byte
    XOR A
    LD (CC32_LEX_BRACED),A
    JP quote32_double_escape
regex37_trans_flags:
    LD A,B
    LD B,1
    CP 99
    JP Z,regexlex36_modifier
    LD B,2
    CP 100
    JP Z,regexlex36_modifier
    LD B,4
    CP 115
    JP Z,regexlex36_modifier
    LD B,64
    CP 114
    JP Z,regexlex36_modifier
    CALL lexer32_is_word
    JP C,lexer32_unsupported
    JP regexlex36_finish

regex37_single_escape:
    CALL source32_take
    JP C,source32_lexical_error
    LD B,A
    CP 92
    JP Z,regexlex36_byte
    LD A,(RL36_CLOSE)
    CP B
    LD A,B
    JP Z,regexlex36_byte
    PUSH BC
    LD A,92
    CALL lexer32_append
    POP BC
    JP C,parser32_failed
    LD A,B
    JP regexlex36_byte
