; Scalar/optional/default/slurpy prototypes needed by unchanged bytes.pm.
; Function +54/+60 hold u16 min/max, +62 flags (default1, slurpy2, present4).
; The original token is retained in the unit constant pool and indexed from
; unit+76 for diagnostics. Min/max remain the fast call checking path.
P51_MIN EQU 0xEA00
P51_MAX EQU 0xEA02
P51_PROTO_FLAGS EQU 0xEA04
P51_OPTIONAL EQU 0xEA05
P51_PROTO_VALUE EQU 0xEA08
P51_ARG_COUNT EQU 0xEA0C
P51_ARG_NEXT EQU 0xEA10
P51_ARG_CURRENT EQU 0xEA14
P51_PROTO_DONE EQU 0xEA18

prototype51_lex:
    PUSH AF
    LD HL,TOK_PROTOTEXT
    CALL parser32_token_position
    POP BC
    RET C
    OR A
    LD A,B
    RET Z
    CP 40
    JR Z,prototype51_lex_open
    CP 58
    JR NZ,prototype51_not_attribute
    CALL source32_take
    CALL lexer32_trivia
    LD HL,prototype51_attribute
    LD B,9
prototype51_attribute_name:
    PUSH BC
    PUSH HL
    CALL source32_take
    POP HL
    POP BC
    CP (HL)
    JP NZ,lexer32_unsupported
    INC HL
    DJNZ prototype51_attribute_name
    CALL lexer32_trivia
    CP 40
    JP NZ,lexer32_unsupported
prototype51_lex_open:
    CALL source32_take
    CALL lexer32_clear
prototype51_lex_next:
    CALL source32_take
    JP C,source32_lexical_error
    CP 41
    JR Z,prototype51_lex_done
    CALL lexer32_append
    RET C
    JR prototype51_lex_next
prototype51_lex_done:
    XOR A
    LD (CC32_LEX_EXPECT_NAME),A
    CALL lexer32_text_value
    RET C
    LD A,TOK_PROTOTEXT
    CALL lexer32_emit
    RET C
    LD A,1
    OR A
    RET
prototype51_not_attribute:
    XOR A
    RET
prototype51_attribute:
    DB "prototype"

semantic32_51_prototype:
    CALL semantic32_first
    RET C
    LD HL,(CC32_SEM)
    LD DE,(CC32_SEM+2)
    LD (P51_PROTO_VALUE),HL
    LD (P51_PROTO_VALUE+2),DE
    CALL unicode51_capture
    RET C
    LD HL,0
    LD (P51_MIN),HL
    LD (P51_MAX),HL
    XOR A
    LD (P51_OPTIONAL),A
    LD (P56_TEXT_LENGTH),HL
    LD A,4
    LD (P51_PROTO_FLAGS),A
prototype51_scan:
    CALL unicode51_next
    RET C
    OR A
    JR Z,prototype51_store
    LD A,(U50_VALUE)
    CALL prototype56_space
    JR Z,prototype51_scan
    LD HL,(P56_TEXT_LENGTH)
    INC HL
    LD (P56_TEXT_LENGTH),HL
    LD A,(P51_PROTO_FLAGS)
    AND 3
    JP NZ,prototype51_unsupported
    LD A,(U50_VALUE)
    CP 59
    JR Z,prototype51_optional
    CP 95
    JR Z,prototype51_default
    CP 64
    JR Z,prototype51_slurpy
    CP 37
    JR Z,prototype51_slurpy
    CP 38
    JR Z,prototype59_code
    CP 36
    JP NZ,prototype51_unsupported
prototype59_fixed:
    LD HL,(P51_MAX)
    INC HL
    LD A,H
    OR L
    JP Z,mm_range
    LD (P51_MAX),HL
    LD A,(P51_OPTIONAL)
    OR A
    JR NZ,prototype51_scan
    LD HL,(P51_MIN)
    INC HL
    LD (P51_MIN),HL
    JR prototype51_scan
prototype59_code:
    LD HL,(P51_MAX)
    LD A,H
    OR L
    JP NZ,prototype51_unsupported
    LD A,(P51_PROTO_FLAGS)
    OR 8
    LD (P51_PROTO_FLAGS),A
    JR prototype59_fixed
prototype51_optional:
    LD A,(P51_OPTIONAL)
    OR A
    JP NZ,prototype51_unsupported
    LD A,1
    LD (P51_OPTIONAL),A
    JR prototype51_scan
prototype51_default:
    LD HL,(P51_MAX)
    LD A,H
    OR L
    JP NZ,prototype51_unsupported
    LD A,5
    LD (P51_PROTO_FLAGS),A
    LD HL,(P51_MAX)
    INC HL
    LD (P51_MAX),HL
    JR prototype51_scan
prototype51_slurpy:
    LD A,(P51_PROTO_FLAGS)
    OR 2
    LD (P51_PROTO_FLAGS),A
    JR prototype51_scan
prototype51_store:
    LD HL,(CC32_FUNCTION)
    LD DE,(CC32_FUNCTION+2)
    CALL function32_view
    RET C
    LD DE,24
    ADD HL,DE
    LD A,(HL)
    AND 221
    LD B,A
    LD A,(P51_PROTO_FLAGS)
    BIT 1,A
    JR NZ,prototype51_flags_ready
    LD DE,(P51_MAX)
    LD A,D
    OR E
    JR NZ,prototype51_not_empty
    LD DE,(P56_TEXT_LENGTH)
    LD A,D
    OR E
    JR NZ,prototype51_flags_ready
    SET 1,B
    JR prototype51_flags_ready
prototype51_not_empty:
    DEC DE
    LD A,D
    OR E
    JR NZ,prototype51_flags_ready
    ; toke.c recognizes a unary prototype only when a single scalar
    ; marker remains after an optional leading ';'. '$;' is a list op.
    LD DE,(P56_TEXT_LENGTH)
    DEC DE
    LD A,D
    OR E
    JR Z,prototype51_unary
    DEC DE
    LD A,D
    OR E
    JR NZ,prototype51_flags_ready
    LD DE,(P51_MIN)
    LD A,D
    OR E
    JR NZ,prototype51_flags_ready
prototype51_unary:
    SET 5,B
prototype51_flags_ready:
    LD (HL),B
    LD DE,30
    ADD HL,DE
    EX DE,HL
    LD HL,P51_MIN
    LD BC,2
    LDIR
    INC DE
    INC DE
    INC DE
    INC DE
    LD HL,P51_MAX
    LD BC,3
    LDIR
    JP prototype56_store

prototype51_arguments:
    LD HL,FN32_CACHE+54
    LD DE,P51_MIN
    LD BC,2
    LDIR
    LD HL,FN32_CACHE+60
    LD DE,P51_MAX
    LD BC,3
    LDIR
prototype51_arguments_loaded:
    LD HL,0
    LD (P51_ARG_COUNT),HL
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,prototype51_no_args
    ; Keep the outer list, but force each fixed argument into scalar context.
    LD A,3
    CALL context32_sem
    RET C
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    LD (P51_ARG_CURRENT),HL
    LD (P51_ARG_CURRENT+2),DE
    CALL op32_view
    RET C
    LD A,(HL)
    CP 54
    JR NZ,prototype51_one_arg
    INC HL
    INC HL
    INC HL
    BIT 6,(HL)
    JR NZ,prototype51_one_arg
    LD DE,5
    ADD HL,DE
    CALL named32_read_id
    LD (P51_ARG_CURRENT),HL
    LD (P51_ARG_CURRENT+2),DE
    XOR A
    LD (P51_PROTO_DONE),A
    JR prototype51_arg_loop
prototype51_one_arg:
    LD A,1
    LD (P51_PROTO_DONE),A
prototype51_arg_loop:
    LD HL,(P51_ARG_CURRENT)
    LD DE,(P51_ARG_CURRENT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,prototype51_check_count
    CALL op32_view
    RET C
    LD DE,12
    ADD HL,DE
    LD DE,P51_ARG_NEXT
    LD BC,4
    LDIR
    LD HL,(P51_ARG_COUNT)
    INC HL
    LD (P51_ARG_COUNT),HL
    LD DE,(P51_MAX)
    OR A
    SBC HL,DE
    JR C,prototype51_arg_scalar
    JR Z,prototype51_arg_scalar
    LD A,(P51_PROTO_FLAGS)
    BIT 1,A
    JR NZ,prototype51_arg_advance
prototype51_arg_scalar:
    CALL prototype59_code_argument
    RET C
    LD HL,(P51_ARG_CURRENT)
    LD DE,(P51_ARG_CURRENT+2)
    XOR A
    CALL context32_set
    RET C
prototype51_arg_advance:
    LD A,(P51_PROTO_DONE)
    OR A
    JR NZ,prototype51_check_count
    LD HL,P51_ARG_NEXT
    LD DE,P51_ARG_CURRENT
    LD BC,4
    LDIR
    JR prototype51_arg_loop
prototype51_no_args:
    LD A,(P51_PROTO_FLAGS)
    BIT 0,A
    JR NZ,prototype51_default_arg
    CALL semantic32_empty
    RET C
    LD A,3
    CALL context32_sem
    RET C
    JR prototype51_check_count
prototype51_default_arg:
    CALL semantic32_default
    RET C
    LD HL,1
    LD (P51_ARG_COUNT),HL
prototype51_check_count:
    LD HL,(P51_ARG_COUNT)
    LD DE,(P51_MIN)
    OR A
    SBC HL,DE
    JP C,prototype42_too_few
    LD A,(P51_PROTO_FLAGS)
    BIT 1,A
    JR NZ,prototype51_arguments_ready
    LD HL,(P51_MAX)
    LD DE,(P51_ARG_COUNT)
    OR A
    SBC HL,DE
    JP C,prototype42_too_many
prototype51_arguments_ready:
    LD A,6
    CALL context32_sem
    RET C
    JP semantic32_prepend_mark

prototype51_unsupported:
    LD A,MM_E_UNSUPPORTED
    SCF
    RET

; On ASCII Perl the two named conversion calls are checked at compile time
; and optimized to their single scalar argument (universal.c). Calls through
; a CODE reference keep the native UV conversion entry.
prototype51_native_conversion:
    LD HL,(CC32_FN_NAME)
    LD DE,(CC32_FN_NAME+2)
    CALL buf_length
    RET C
    LD A,D
    OR E
    OR H
    JP NZ,prototype51_native_no
    LD A,L
    CP 23
    JP NZ,prototype51_native_no
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    LD HL,(CC32_FN_NAME)
    LD DE,(CC32_FN_NAME+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    LD DE,S32_BYTES
    LD BC,23
    LDIR
    LD HL,prototype51_to_unicode
    CALL prototype51_native_compare
    JR Z,prototype51_native_yes
    LD HL,prototype51_to_native
    CALL prototype51_native_compare
    JP NZ,prototype51_native_no
prototype51_native_yes:
    ; The name alone does not establish that the installed native CV is
    ; still visible: a Perl definition or a replaced stash slot wins.
    CALL fold32_visible_definition
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,prototype51_native_no
    LD HL,CC32_FN_NAME
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    LD A,5
    CALL global32_access
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,prototype51_native_no
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_RV
    JP NZ,prototype51_native_no
    CALL sv32_payload_id
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_CV
    JP NZ,prototype51_native_no
    INC HL
    BIT 6,(HL)
    JP Z,prototype51_native_no
    LD DE,19
    ADD HL,DE
    LD A,(HL)
    CP 17
    JR Z,prototype51_native_checked
    CP 18
    JP NZ,prototype51_native_no
prototype51_native_checked:
    LD HL,1
    LD (P51_MIN),HL
    LD (P51_MAX),HL
    LD A,4
    LD (P51_PROTO_FLAGS),A
    CALL prototype51_arguments_loaded
    RET C
    LD HL,(CC32_SEM)
    LD DE,(CC32_SEM+2)
    CALL op32_view
    RET C
    LD DE,4
    ADD HL,DE
    LD DE,CC32_SEM
    LD BC,4
    LDIR
    XOR A
    CALL context32_sem
    RET C
    LD A,1
    OR A
    RET
prototype51_native_no:
    XOR A
    RET
prototype51_native_compare:
    LD DE,S32_BYTES
    LD B,23
prototype51_native_compare_loop:
    LD A,(DE)
    CP (HL)
    RET NZ
    INC DE
    INC HL
    DJNZ prototype51_native_compare_loop
    RET
prototype51_to_unicode:
    DB "utf8::native_to_unicode"
prototype51_to_native:
    DB "utf8::unicode_to_native"
