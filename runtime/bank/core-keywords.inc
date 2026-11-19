; Resolve a CORE-qualified supported builtin without changing the original
; token text. A normal name or CORE::GLOBAL name retains ordinary lookup.
core42_keyword:
    LD A,(CC32_LEX_PREFIX_LENGTH)
    CP 7
    JR C,core42_missing
    LD HL,CC32_LEX_PREFIX
    LD DE,core42_prefix
    LD B,6
core42_prefix_loop:
    LD A,(DE)
    CP (HL)
    JR NZ,core42_missing
    INC DE
    INC HL
    DJNZ core42_prefix_loop
    LD IX,lexer32_keywords
core42_next:
    LD A,(IX+0)
    OR A
    JR Z,core42_missing
    LD B,A
    LD A,(CC32_LEX_PREFIX_LENGTH)
    SUB 6
    CP B
    JR NZ,core42_skip
    LD HL,CC32_LEX_PREFIX+6
    PUSH IX
    POP DE
    INC DE
    INC DE
core42_compare:
    LD A,(DE)
    CP (HL)
    JR NZ,core42_skip
    INC DE
    INC HL
    DJNZ core42_compare
    LD A,(IX+1)
    LD HL,core42_builtins
    LD B,core42_builtins_end-core42_builtins
core42_allowed:
    CP (HL)
    JR Z,core42_found
    INC HL
    DJNZ core42_allowed
core42_skip:
    LD E,(IX+0)
    LD D,0
    INC DE
    INC DE
    ADD IX,DE
    JR core42_next
core42_missing:
    XOR A
    RET
core42_found:
    CALL lexer32_keyword_emit
    RET C
    LD A,1
    OR A
    RET
core42_prefix:
    DB "CORE::"
core42_builtins:
    DB TOK_CHOMP
    DB TOK_TIME,TOK_SLEEP,TOK_UC,TOK_REVERSE,TOK_EXIT,TOK_ALARM,TOK_LC
    DB TOK_READLINE,TOK_SELECTIO
    DB TOK_OPEN,TOK_CLOSE,TOK_READ,TOK_SEEK,TOK_TELL,TOK_EOF,TOK_BINMODE
    DB TOK_PRINT,TOK_WARN,TOK_DIE,TOK_DEFINED,TOK_UNDEF,TOK_REF,TOK_SCALAR
    DB TOK_LENGTH,TOK_RINDEX,TOK_INDEX,TOK_SUBSTR,TOK_JOIN,TOK_SPLIT,TOK_POS
    DB TOK_ORD,TOK_CHR,TOK_VEC,TOK_SPRINTF,TOK_PACK,TOK_UNPACK
    DB TOK_PUSH,TOK_POP,TOK_SHIFT,TOK_UNSHIFT,TOK_KEYS,TOK_VALUES,TOK_EXISTS,TOK_DELETE
    DB TOK_BLESS,TOK_CALLER,TOK_WANTARRAY,TOK_EVAL,TOK_REQUIRE
    DB TOK_RETURN,TOK_LAST,TOK_NEXT,TOK_REDO,TOK_GOTO,TOK_DO
    DB TOK_MAP,TOK_GREP,TOK_SORT,TOK_RAND,TOK_SRAND
core42_builtins_end:
