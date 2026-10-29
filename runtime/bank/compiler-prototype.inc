; Scalar prototype ($) is compile-time metadata, not a runtime argument guard.
; No extra owner: bit 5 of the unit-owned function's flags stores this form.
prototype42_lex_scalar:
    LD HL,(CC32_LEX_PREVIOUS)
    LD A,L
    CP TOK_LPAREN
    JR NZ,prototype42_lex_no
    ; Only a standalone dollar can denote a prototype. Ordinary variables
    ; avoid parser simulation and keep the existing lexer path.
    CALL lexer32_ahead
    CP 41
    JR Z,prototype42_lex_candidate
    CP 32
    JR Z,prototype42_lex_candidate
    CP 9
    JR Z,prototype42_lex_candidate
    CP 10
    JR Z,prototype42_lex_candidate
    CP 13
    JR NZ,prototype42_lex_no
prototype42_lex_candidate:
    LD HL,TOK_PROTOSCALAR
    CALL parser32_token_position
    RET C
    OR A
    RET Z
    CALL source32_take
    RET C
    LD A,TOK_PROTOSCALAR
    CALL lexer32_emit
    RET C
    LD A,1
    OR A
    RET
prototype42_lex_no:
    XOR A
    RET
semantic32_scalar_prototype:
    LD HL,(CC32_FUNCTION)
    LD DE,(CC32_FUNCTION+2)
    CALL function32_view
    RET C
    LD DE,24
    ADD HL,DE
    SET 5,(HL)
    XOR A
    RET
prototype42_arguments:
    LD A,(FN32_CACHE+62)
    BIT 2,A
    JP NZ,prototype51_arguments
    ; fold32_materialize_name has just read the visible definition. Reuse
    ; that synchronous cache instead of scanning the function chain twice.
    LD A,(FN32_CACHE+24)
    AND 32
    JP Z,semantic32_arguments
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,prototype42_too_few
    CALL op32_view
    RET C
    LD A,(HL)
    CP 54
    JR NZ,prototype42_scalar_argument
    ; An unparenthesized top-level LIST represents separate arguments.
    INC HL
    INC HL
    INC HL
    BIT 6,(HL)
    JR NZ,prototype42_scalar_argument
    LD DE,5
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR Z,prototype42_too_few
    CALL op32_view
    RET C
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,prototype42_too_many
prototype42_scalar_argument:
    XOR A
    CALL context32_sem
    RET C
    LD A,6
    CALL context32_sem
    RET C
    JP semantic32_prepend_mark
prototype42_too_few:
    LD A,57
    JR prototype42_invalid
prototype42_too_many:
    LD A,58
prototype42_invalid:
    CALL prototype42_record_error
    RET C
    JP semantic32_arguments

; A=old function flags, B=new flags. Both compile-time and runtime
; redefinitions use the same spelling; output follows the active sink.
prototype42_mismatch_tail:
    PUSH BC
    PUSH AF
    AND 34
    LD HL,prototype42_space
    JR NZ,prototype42_old_prefix
    LD HL,prototype42_colon
prototype42_old_prefix:
    CALL fold32_text
    POP AF
    CALL prototype42_print_kind
    LD HL,prototype42_versus
    CALL fold32_text
    POP BC
    LD A,B
prototype42_print_kind:
    LD HL,prototype42_scalar_text
    BIT 5,A
    JP NZ,fold32_text
    LD HL,prototype42_empty_text
    BIT 1,A
    JP NZ,fold32_text
    LD HL,prototype42_none_text
    JP fold32_text
prototype42_space:
    DB ' ',0
prototype42_colon:
    DB ': ',0
prototype42_versus:
    DB ' vs ',0
prototype42_scalar_text:
    DB '($)',0
prototype42_empty_text:
    DB '()',0
prototype42_none_text:
    DB 'none',0
