; Only completed definitions publish prototypes and constant bodies. While a
; replacement body is parsed, the previous completed definition stays visible.
CC32_SUB_CONSTANT EQU 0xC620
CC32_SUB_OLD_CONSTANT EQU 0xC624
CC32_SUB_LINE EQU 0xC628
CC32_SUB_END_LINE EQU 0xC62C
CC32_SUB_NAME EQU 0xC630
CC32_SUB_OLD_FLAGS EQU 0xC634
CC32_SUB_FLAGS EQU 0xC635

; A non-inlined call or code-reference lookup needs Perl's full named CV
; representation. Preserve that distinction for redefinition diagnostics.
fold32_materialize_name:
    LD HL,(CC32_FN_ID)
    LD DE,(CC32_FN_ID+2)
    CALL function32_view
    RET C
    LD DE,24
    ADD HL,DE
    SET 4,(HL)
    CALL fold32_visible_definition
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL function32_view
    RET C
    LD DE,24
    ADD HL,DE
    SET 4,(HL)
    XOR A
    RET

semantic32_prototype:
    LD HL,(CC32_FUNCTION)
    LD DE,(CC32_FUNCTION+2)
    CALL function32_view
    RET C
    LD DE,24
    ADD HL,DE
    SET 1,(HL)
    XOR A
    RET
semantic32_constant_sub:
    LD HL,4
    LD BC,2
    JP semantic32_sub_finish
semantic32_bare_call:
    CALL semantic32_first
    RET C
    LD HL,(CC32_SEM)
    LD DE,(CC32_SEM+2)
    XOR A
    CALL compiler32_function
    RET C
    CALL semantic32_clear
    ; Keep the bare call site's location, not the defining sub's line.
    LD HL,0
    CALL compile32_rhs
    RET C
    LD HL,CC32_FRAME+20
    LD DE,CC32_SEM+16
    LD BC,4
    LDIR
    JP semantic32_named_call_loaded

; Consult metadata for a bare word, after the text value has been retained
; by the unit. Explicit name(), name->() and sub names keep IDENT tokens.
fold32_bare_token:
    LD HL,(CC32_TOKEN_VALUE)
    LD DE,(CC32_TOKEN_VALUE+2)
    XOR A
    CALL compiler32_function
    RET C
    CALL fold32_visible_definition
    RET C
    LD A,(FN32_CACHE+24)
    AND 2
    JR NZ,fold32_bare_constant
    LD A,(FN32_CACHE+24)
    AND 8
    JP Z,hints40_bareword
    LD A,(FN32_CACHE+62)
    BIT 3,A
    JR Z,fold59_ordinary_token
    LD A,(FN32_CACHE+62)
    BIT 1,A
    LD A,TOK_BLOCKCALL
    JP NZ,lexer32_emit
    LD HL,(FN32_CACHE+60)
    DEC HL
    LD A,H
    OR L
    LD A,TOK_BLOCKCALL
    JP NZ,lexer32_emit
    LD A,TOK_UBLOCKCALL
    JP lexer32_emit
fold59_ordinary_token:
    LD A,(FN32_CACHE+24)
    AND 32
    LD A,TOK_SCALARCALL
    JP NZ,lexer32_emit
    LD A,TOK_BARECALL
    JP lexer32_emit
fold32_bare_constant:
    LD A,TOK_CONSTSUB
    JP lexer32_emit

; A=1 substituted call, A=0 ordinary call, carry=compile error.
fold32_named_call:
    CALL fold32_visible_definition
    RET C
    LD A,(FN32_CACHE+24)
    BIT 1,A
    JP Z,fold32_skip
    LD HL,(CC32_SEM)
    LD DE,(CC32_SEM+2)
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,semantic32_syntax
    LD A,(FN32_CACHE+24)
    AND 12
    CP 12
    JP NZ,fold32_skip
    LD A,(FN32_CACHE+25)
    PUSH AF
    CALL module32_external_literal
    JR C,fold42_literal_failed
    LD A,1
    CALL semantic32_setup
    POP BC
    BIT 0,B
    JR Z,fold42_literal_ready
    LD HL,CC32_NODE+3
    SET 5,(HL)
fold42_literal_ready:
    LD HL,FN32_CACHE+32
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    CALL semantic32_leaf
    RET C
    LD A,1
    OR A
    RET
fold42_literal_failed:
    POP BC
    RET

; The ordinary call keeps its metadata ID for runtime name lookup. Only the
; prototype/constant decision consults the publication chain.
fold32_visible_definition:
    CALL module32_visible_function
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    LD HL,(CC32_FN_ID)
    LD DE,(CC32_FN_ID+2)
    CALL function32_read
    RET C
fold32_visible_cached:
    LD HL,FN32_CACHE
    LD DE,FN32_UNIT
    LD BC,8
    LDIR
    CALL function32_visible
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    LD (FN32_CACHE+24),A
    ; No visible definition: discard the extended prototype-presence flags too.
    ; Otherwise a preceding definition can constrain an unknown/forward call.
    LD (FN32_CACHE+62),A
    LD (FN32_CACHE+63),A
    RET

; Recognize ENTER, (CONST DISCARD)+, LEAVE before tail context conversion.
; The last scalar is the constant CV result, with PADTMP-like copy behavior.
fold32_sub_body:
    LD HL,(CC32_SUB_ID)
    LD DE,(CC32_SUB_ID+2)
    CALL function32_read
    RET C
    LD A,(FN32_CACHE+24)
    AND 2
    RET Z
    LD HL,(CC32_SUB_BODY)
    LD DE,(CC32_SUB_BODY+2)
    CALL op32_view
    RET C
    LD DE,4
    ADD HL,DE
    CALL fold32_load_id
fold32_sub_scan:
    LD (CC32_FOLD_CURSOR),HL
    LD (CC32_FOLD_CURSOR+2),DE
    CALL fold32_const_operand
    RET C
    OR A
    RET Z
    LD (CC32_SUB_CONSTANT),HL
    LD (CC32_SUB_CONSTANT+2),DE
    LD HL,(CC32_FOLD_CURSOR)
    LD DE,(CC32_FOLD_CURSOR+2)
    CALL op32_view
    RET C
    LD DE,4
    ADD HL,DE
    CALL fold32_load_id
    CALL op32_view
    RET C
    LD A,(HL)
    CP 29
    JP NZ,fold32_skip
    LD DE,4
    ADD HL,DE
    CALL fold32_load_id
    LD (CC32_FOLD_CURSOR),HL
    LD (CC32_FOLD_CURSOR+2),DE
    CALL op32_view
    RET C
    LD A,(HL)
    CP 16
    JR Z,fold32_sub_constant
    LD HL,(CC32_FOLD_CURSOR)
    LD DE,(CC32_FOLD_CURSOR+2)
    JR fold32_sub_scan
fold32_sub_constant:
    LD HL,(CC32_SUB_CONSTANT)
    LD DE,(CC32_SUB_CONSTANT+2)
    CALL sv32_view
    RET C
    INC HL
    SET 6,(HL)
    LD HL,(CC32_SUB_ID)
    LD DE,(CC32_SUB_ID+2)
    CALL function32_view
    RET C
    LD DE,24
    ADD HL,DE
    SET 2,(HL)
    LD DE,8
    ADD HL,DE
    EX DE,HL
    LD HL,CC32_SUB_CONSTANT
    LD BC,4
    LDIR
    XOR A
    RET

; Compiler diagnostics use the same unit filename and unsigned decimal
; formatter as runtime diagnostics. Message bytes are emitted by Z80 OUT.
fold32_warn_redefinition:
    LD HL,(CC32_SUB_ID)
    LD DE,(CC32_SUB_ID+2)
    CALL function32_read
    RET C
    LD A,(FN32_CACHE+24)
    AND 4
    JR NZ,fold32_warn_definition_ready
    LD HL,(CC32_SUB_ID)
    LD DE,(CC32_SUB_ID+2)
    CALL function32_view
    RET C
    LD DE,24
    ADD HL,DE
    SET 4,(HL)
    LD HL,(CC32_SUB_ID)
    LD DE,(CC32_SUB_ID+2)
    CALL function32_read
    RET C
fold32_warn_definition_ready:
    ; Anonymous bodies never publish a name or produce redefinition warnings.
    LD A,(FN32_CACHE+24)
    AND 1
    JP NZ,fold32_skip
    CALL fold32_visible_cached
    RET C
    LD A,H
    OR L
    OR D
    OR E
    CALL Z,fold36_native_definition
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD A,(FN32_CACHE+24)
    BIT 3,A
    JP Z,fold32_skip
    LD (CC32_SUB_OLD_FLAGS),A
    LD HL,FN32_CACHE+32
    LD DE,CC32_SUB_OLD_CONSTANT
    LD BC,4
    LDIR
    LD BC,P56_OLD
    CALL prototype56_descriptor
    RET C
    LD HL,(CC32_SUB_ID)
    LD DE,(CC32_SUB_ID+2)
    CALL function32_read
    RET C
    LD BC,P56_NEW
    CALL prototype56_descriptor
    RET C
    LD A,(FN32_CACHE+24)
    LD (CC32_SUB_FLAGS),A
    ; Once a name requires a full CV it remains so across redefinition.
    LD A,(CC32_SUB_OLD_FLAGS)
    AND 16
    JR Z,fold32_warn_name_ready
    LD HL,(CC32_SUB_ID)
    LD DE,(CC32_SUB_ID+2)
    CALL function32_view
    RET C
    LD DE,24
    ADD HL,DE
    SET 4,(HL)
fold32_warn_name_ready:
    LD HL,FN32_CACHE+4
    LD DE,CC32_SUB_NAME
    LD BC,4
    LDIR
    LD HL,FN32_CACHE+32
    LD DE,CC32_SUB_CONSTANT
    LD BC,4
    LDIR
    LD A,0xF1
    LD (S32_PORT),A
    CALL prototype56_compare
    RET C
    OR A
    JR Z,fold32_warn_constant
    LD A,70
    LD B,1
    CALL warning41_compile_enabled
    RET C
    LD HL,(CC32_SUB_BODY+4)
    LD DE,(CC32_SUB_BODY+6)
    PUSH AF
    CALL op32_view
    LD DE,20
    ADD HL,DE
    CALL fold32_load_id
    POP AF
    CALL warning41_compile_begin
    RET C
    OR A
    JR Z,fold32_warn_constant
    LD HL,fold32_msg_proto
    CALL fold32_text
    CALL fold36_print_prototype_name
    RET C
    CALL prototype56_tail
    RET C
    LD HL,(CC32_SUB_BODY+4)
    LD DE,(CC32_SUB_BODY+6)
    CALL op32_view
    RET C
    LD DE,20
    ADD HL,DE
    CALL fold32_load_id
    CALL fold32_warning_location
    RET C
    CALL warning41_compile_finish
    RET C
fold32_warn_constant:
    LD A,(CC32_SUB_OLD_FLAGS)
    AND 4
    JR Z,fold41_regular_redefinition
    LD A,(CC32_SUB_FLAGS)
    AND 4
    JR Z,fold32_redefined
    LD A,38
    LD B,0
    CALL warning41_compile_enabled
    RET C
    OR A
    JR NZ,fold32_redefined
    CALL fold32_compare_constants
    RET C
    OR A
    RET Z
fold32_redefined:
    LD A,38
    LD B,1
    CALL warning41_compile_enabled
    RET C
    JR fold41_redefinition_begin
fold41_regular_redefinition:
    ; A forward declaration has no body to redefine.
    LD HL,(CC32_SUB_PREVIOUS)
    LD DE,(CC32_SUB_PREVIOUS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,fold59_redefinition_warning
    CALL function32_read
    RET C
    LD HL,(FN32_CACHE+12)
    LD DE,(FN32_CACHE+14)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
fold59_redefinition_warning:
    LD A,38
    LD B,0
    CALL warning41_compile_enabled
    RET C
fold41_redefinition_begin:
    LD HL,(CC32_SUB_LINE)
    LD DE,(CC32_SUB_LINE+2)
    CALL warning41_compile_begin
    RET C
    OR A
    RET Z
    LD A,(CC32_SUB_OLD_FLAGS)
    AND 4
    LD HL,fold41_msg_subroutine
    JR Z,fold41_redefinition_text
    LD HL,fold32_msg_constant
fold41_redefinition_text:
    CALL fold32_text
    CALL fold32_print_name
    RET C
    LD HL,fold32_msg_redefined
    CALL fold32_text
    LD HL,(CC32_SUB_LINE)
    LD DE,(CC32_SUB_LINE+2)
    CALL fold32_warning_location
    RET C
    JP warning41_compile_finish
fold32_print_name:
    LD HL,(CC32_SUB_NAME)
    LD DE,(CC32_SUB_NAME+2)
    JP scalar32_print_buffer
fold32_warning_location:
    CALL location32_view
    RET C
    LD DE,4
    ADD HL,DE
    LD DE,X32_DIAG_LINE
    LD BC,4
    LDIR
    LD HL,fold32_msg_at
    CALL fold32_text
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_view
    RET C
    LD DE,28
    ADD HL,DE
    CALL fold32_load_id
    LD A,H
    OR L
    OR D
    OR E
    JR Z,fold32_default_filename
    CALL scalar32_print_buffer
    RET C
    JR fold32_warning_line
fold32_default_filename:
    LD HL,fold32_msg_file
    CALL fold32_text
fold32_warning_line:
    LD HL,fold32_msg_line
    CALL fold32_text
    CALL diagnostic32_decimal
    LD HL,fold32_msg_end
    CALL fold32_text
    XOR A
    RET
fold32_text:
    LD A,(HL)
    OR A
    RET Z
    CALL exception32_emit_byte
    INC HL
    JR fold32_text
fold32_msg_proto:
    DB "Prototype mismatch: sub ",0
fold32_msg_none:
    DB " () vs none",0
fold32_msg_empty:
    DB ": none vs ()",0
fold41_msg_subroutine:
    DB "Subroutine ",0
fold32_msg_constant:
    DB "Constant subroutine ",0
fold32_msg_redefined:
    DB " redefined",0
fold32_msg_at:
    DB " at ",0
fold32_msg_file:
    DB "case.pl",0
fold32_msg_line:
    DB " line ",0
fold32_msg_end:
    DB 46,10,0

CC32_COMPARE_LEFT EQU 0xC638
CC32_COMPARE_RIGHT EQU 0xC63C
CC32_COMPARE_LRANGE EQU 0xC640
CC32_COMPARE_RRANGE EQU 0xC64C
CC32_COMPARE_STATUS EQU 0xC658
; Reusing the identical SV warns (the old constant may have been folded
; into this body). Distinct SVs with equal rendered bytes suppress it.
; Both temporary strings have explicit owners on every success/error path.
fold32_compare_constants:
    LD HL,(CC32_SUB_OLD_CONSTANT)
    LD DE,(CC32_SUB_CONSTANT)
    OR A
    SBC HL,DE
    JR NZ,fold32_compare_boolean
    LD HL,(CC32_SUB_OLD_CONSTANT+2)
    LD DE,(CC32_SUB_CONSTANT+2)
    OR A
    SBC HL,DE
    LD A,H
    OR L
    JR NZ,fold32_compare_boolean
fold32_compare_identity:
    LD A,(CC32_SUB_OLD_FLAGS)
    AND 16
    LD A,0
    RET NZ
    INC A
    RET
fold32_compare_boolean:
    LD HL,(CC32_SUB_OLD_CONSTANT)
    LD DE,(CC32_SUB_OLD_CONSTANT+2)
    CALL sv32_view
    RET C
    INC HL
    BIT 4,(HL)
    JR Z,fold32_compare_bytes
    LD DE,7
    ADD HL,DE
    LD A,(HL)
    PUSH AF
    LD HL,(CC32_SUB_CONSTANT)
    LD DE,(CC32_SUB_CONSTANT+2)
    CALL sv32_view
    POP BC
    RET C
    INC HL
    BIT 4,(HL)
    JR Z,fold32_compare_bytes
    LD DE,7
    ADD HL,DE
    LD A,(HL)
    CP B
    JR Z,fold32_compare_identity
fold32_compare_bytes:
    LD HL,(CC32_SUB_OLD_CONSTANT)
    LD DE,(CC32_SUB_OLD_CONSTANT+2)
    CALL scalar32_string
    RET C
    LD (CC32_COMPARE_LEFT),HL
    LD (CC32_COMPARE_LEFT+2),DE
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,CC32_COMPARE_LRANGE
    LD BC,12
    LDIR
    LD HL,(CC32_SUB_CONSTANT)
    LD DE,(CC32_SUB_CONSTANT+2)
    CALL scalar32_string
    JR C,fold32_compare_left_drop
    LD (CC32_COMPARE_RIGHT),HL
    LD (CC32_COMPARE_RIGHT+2),DE
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,CC32_COMPARE_RRANGE
    LD BC,12
    LDIR
    LD HL,(CC32_COMPARE_LRANGE+8)
    LD DE,(CC32_COMPARE_RRANGE+8)
    OR A
    SBC HL,DE
    JR NZ,fold32_compare_different
    LD HL,(CC32_COMPARE_LRANGE+10)
    LD DE,(CC32_COMPARE_RRANGE+10)
    OR A
    SBC HL,DE
    JR NZ,fold32_compare_different
    LD HL,CC32_COMPARE_LRANGE
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD DE,BF_SRC_POS
    LD BC,4
    LDIR
    LD HL,CC32_COMPARE_RRANGE
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD DE,BF_DST_POS
    LD BC,4
    LDIR
    LD HL,CC32_COMPARE_LRANGE+8
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL buf_compare
    JR fold32_compare_right_drop
fold32_compare_different:
    LD A,1
    OR A
fold32_compare_right_drop:
    PUSH AF
    LD HL,(CC32_COMPARE_RIGHT)
    LD DE,(CC32_COMPARE_RIGHT+2)
    CALL sv32_release
    POP AF
fold32_compare_left_drop:
    PUSH AF
    LD HL,(CC32_COMPARE_LEFT)
    LD DE,(CC32_COMPARE_LEFT+2)
    CALL sv32_release
    POP AF
    RET
