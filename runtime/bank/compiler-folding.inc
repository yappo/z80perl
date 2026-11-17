; Constant evaluation uses the same Z80 OP handlers and ownership as normal
; execution. A compiler owns one private execution context, never user state.
; The eligibility scan completes before any handler runs; division by zero and dynamic fragments remain runtime expressions.
CC32_FOLD_CONTEXT EQU 0xC600
CC32_FOLD_KIND EQU 0xC604
CC32_FOLD_NUMERIC EQU 0xC605
CC32_FOLD_ERROR EQU 0xC606
CC32_FOLD_CURSOR EQU 0xC608
CC32_FOLD_NEXT EQU 0xC60C
CC32_FOLD_LAST EQU 0xC610
CC32_FOLD_VALUE EQU 0xC614
CC32_FOLD_CONSTANT EQU 0xC618
CC32_FOLD_SELECTED EQU 0xC61C

CC32_FOLD_IV_COUNT EQU 0xC980
CC32_FOLD_IV_COMPLEX EQU 0xC981
CC32_FOLD_IV_LEFT EQU 0xC982
CC32_FOLD_IV_RIGHT EQU 0xC984
CC32_FOLD_TOKEN_OWNER EQU 0xC986

fold32_fragment:
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    LD A,(HL)
    LD (CC32_FOLD_KIND),A
    LD C,1
    CP 7
    JR C,fold32_skip
    CP 13
    JR C,fold32_kind
    CP 17
    JR C,fold32_skip
    CP 23
    JR C,fold32_kind
    CP 40
    JR Z,fold32_kind
    LD C,0
    CP 124
    JR Z,fold32_kind
    CP 125
    JR Z,fold32_kind
    CP 115
    JR C,fold32_older_kind
    CP 123
    JR C,fold32_kind
fold32_older_kind:
    CP 27
    JR Z,fold32_kind
    CP 88
    JR Z,fold32_kind
    CP 91
    JR Z,fold32_kind
    CP 38
    JR C,fold32_skip
    CP 48
    JR NC,fold32_skip
fold32_kind:
    XOR A
    LD (CC32_FOLD_IV_COUNT),A
    LD (CC32_FOLD_IV_COMPLEX),A
    LD (CC32_FOLD_TOKEN_OWNER),A
    LD A,C
    LD (CC32_FOLD_NUMERIC),A
    LD HL,CC32_SEM
    LD DE,CC32_FOLD_CURSOR
    LD BC,4
    LDIR
fold32_check:
    LD HL,(CC32_FOLD_CURSOR)
    LD DE,(CC32_SEM+8)
    OR A
    SBC HL,DE
    JR NZ,fold32_check_op
    LD HL,(CC32_FOLD_CURSOR+2)
    LD DE,(CC32_SEM+10)
    OR A
    SBC HL,DE
    JR Z,fold32_checked
fold32_check_op:
    LD HL,(CC32_FOLD_CURSOR)
    LD DE,(CC32_FOLD_CURSOR+2)
    CALL draft32_view
    RET C
    PUSH HL
    LD DE,4
    ADD HL,DE
    LD DE,CC32_FOLD_NEXT
    LD BC,4
    LDIR
    POP HL
    LD A,(HL)
    CP 53
    JR Z,fold32_check_mark
    CP 54
    JR Z,fold32_check_list
    CP 1
    JR NZ,fold32_skip
    LD DE,16
    ADD HL,DE
    CALL fold32_load_id
    LD A,H
    OR L
    OR D
    OR E
    JR Z,fold32_skip
    CALL sv32_view
    RET C
    LD A,(CC32_FOLD_NUMERIC)
    OR A
    JR Z,fold32_check_value
    LD A,(HL)
    CP 1
    JR Z,fold32_check_value
    CP V32_PV
    JR NZ,fold39_check_wide
    LD A,(CC32_FOLD_KIND)
    CP 12
    JR Z,fold39_complex_unary
    JR fold39_check_numeric
fold39_check_wide:
    CP V32_IV64
    JR C,fold32_skip
    CP V32_NV+1
    JR NC,fold32_skip
    JR fold39_check_numeric
fold39_complex_unary:
    LD A,1
    LD (CC32_FOLD_IV_COMPLEX),A
    JP fold32_check_next
fold39_check_numeric:
    ; Wide and string constants use the ordinary numeric conversion, so
    ; constant evaluation has the same precision and readonly result.
    LD HL,(CC32_FOLD_CURSOR)
    LD DE,(CC32_FOLD_CURSOR+2)
    CALL draft32_view
    RET C
    LD DE,16
    ADD HL,DE
    CALL fold32_load_id
    CALL fold41_number
    RET C
    LD A,(S32_CACHE)
    CP V32_PV
    JR NZ,fold39_numeric_valid
    LD A,(N39_PARSE_VALID)
    CP 2
    JP NZ,fold32_skip
fold39_numeric_valid:
    LD HL,N39_R
    LD B,7
    XOR A
fold39_nonzero:
    OR (HL)
    INC HL
    DJNZ fold39_nonzero
    LD C,A
    LD A,(N39_R+8)
    CP 2
    LD A,(HL)
    JR NZ,fold39_integer_nonzero
    AND 127
fold39_integer_nonzero:
    OR C
    LD L,A
    LD H,0
    LD (CC32_FOLD_LAST),HL
    LD A,1
    LD (CC32_FOLD_IV_COMPLEX),A
    JR fold32_check_next
fold32_check_value:
    LD DE,8
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (CC32_FOLD_LAST),DE
    LD A,(CC32_FOLD_IV_COUNT)
    CP 3
    JR NC,fold32_check_next
    OR A
    JR NZ,fold32_iv_second
    LD (CC32_FOLD_IV_LEFT),DE
    JR fold32_iv_count
fold32_iv_second:
    LD (CC32_FOLD_IV_RIGHT),DE
fold32_iv_count:
    INC A
    LD (CC32_FOLD_IV_COUNT),A
fold32_check_next:
    LD HL,CC32_FOLD_NEXT
    LD DE,CC32_FOLD_CURSOR
    LD BC,4
    LDIR
    JR fold32_check
fold32_check_mark:
    LD A,1
    LD (CC32_FOLD_IV_COMPLEX),A
    JR fold32_check_next
fold32_check_list:
    LD A,1
    LD (CC32_FOLD_IV_COMPLEX),A
    LD A,(CC32_FOLD_NUMERIC)
    OR A
    JR Z,fold32_check_next
    LD DE,8
    ADD HL,DE
    CALL fold32_load_id
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,fold32_check_next
fold32_skip:
    XOR A
    RET
fold32_checked:
    LD A,(CC32_FOLD_KIND)
    CP 10
    JR NZ,fold32_evaluate
    LD HL,(CC32_FOLD_LAST)
    LD A,H
    OR L
    JR Z,fold32_skip
fold32_evaluate:
    LD A,(CC32_FOLD_IV_COMPLEX)
    OR A
    JR NZ,fold32_general
    LD A,(CC32_FOLD_KIND)
    CP 13
    JR NC,fold32_general
    LD B,2
    CP 11
    JR C,fold32_iv_arity
    DEC B
fold32_iv_arity:
    LD A,(CC32_FOLD_IV_COUNT)
    CP B
    JP Z,fold32_integer
fold32_general:
    LD HL,(CC32_FOLD_CONTEXT)
    LD DE,(CC32_FOLD_CONTEXT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,fold32_context_ready
    ; Compiler folding must not inherit the caller's shared global map.
    LD HL,(X32_GLOBAL_INPUT)
    PUSH HL
    LD HL,(X32_GLOBAL_INPUT+2)
    PUSH HL
    LD HL,0
    LD (X32_GLOBAL_INPUT),HL
    LD (X32_GLOBAL_INPUT+2),HL
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL exec32_new
    POP BC
    LD (X32_GLOBAL_INPUT+2),BC
    POP BC
    LD (X32_GLOBAL_INPUT),BC
    RET C
    LD (CC32_FOLD_CONTEXT),HL
    LD (CC32_FOLD_CONTEXT+2),DE
fold32_context_ready:
    CALL exec32_mapping
    PUSH HL
    LD HL,(CC32_SEM)
    PUSH HL
    LD HL,(CC32_SEM+2)
    PUSH HL
    LD HL,(CC32_FOLD_CONTEXT)
    LD DE,(CC32_FOLD_CONTEXT+2)
    CALL exec32_view
    POP DE
    POP HL
    JR C,fold32_restore
    LD (X32_NEXT),HL
    LD (X32_NEXT+2),DE
    LD A,1
    LD (X32_EVALUATING),A
    LD (X56_FOLDING),A
    LD (X32_NAMED_BOOT),A
    XOR A
fold32_restore:
    PUSH AF
    POP BC
    POP HL
    CALL exec32_map
    PUSH BC
    POP AF
    RET C
    LD HL,(CC32_FOLD_CONTEXT)
    LD DE,(CC32_FOLD_CONTEXT+2)
    CALL exec32_run
    JR C,fold32_byte_failure
fold32_value_ready:
    CALL exec32_mapping
    PUSH HL
    LD HL,(CC32_FOLD_CONTEXT)
    LD DE,(CC32_FOLD_CONTEXT+2)
    CALL exec32_view
    JR C,fold32_pop_failed
    CALL run32_pop
    JR C,fold32_pop_failed
    PUSH DE
    PUSH HL
    CALL run32_statement
    POP HL
    POP DE
    JR NC,fold32_pop_valid
    PUSH AF
    CALL sv32_release
    POP AF
    JR fold32_pop_failed
fold32_pop_valid:
    POP BC
    PUSH DE
    PUSH HL
    LD H,B
    LD L,C
    CALL exec32_map
    POP HL
    POP DE
    LD (CC32_FOLD_VALUE),HL
    LD (CC32_FOLD_VALUE+2),DE
    LD (U32_VALUE),HL
    LD (U32_VALUE+2),DE
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_constant
    LD (CC32_FOLD_CONSTANT),HL
    LD (CC32_FOLD_CONSTANT+2),DE
    LD (CC32_FOLD_ERROR),A
    PUSH AF
    LD HL,(CC32_FOLD_VALUE)
    LD DE,(CC32_FOLD_VALUE+2)
    CALL sv32_release
    POP AF
    RET C
    LD A,1
    LD (CC32_FOLD_TOKEN_OWNER),A
fold32_mark_constant:
    LD HL,(CC32_FOLD_CONSTANT)
    LD DE,(CC32_FOLD_CONSTANT+2)
    CALL sv32_view
    RET C
    INC HL
    SET 6,(HL)
    LD A,(CC32_FOLD_KIND)
    CP 38
    JR Z,fold32_boolean
    CP 39
    JR Z,fold32_boolean
    CP 17
    JR C,fold32_flags_done
    CP 23
    JR C,fold32_boolean
    CP 41
    JR C,fold32_flags_done
    CP 47
    JR NC,fold32_flags_done
fold32_boolean:
    RES 6,(HL)
    ; Remember Perl's canonical boolean identity for constant-sub warnings.
    ; Managed SVs keep ordinary independent ownership; they are not immortal.
    SET 4,(HL)
fold32_flags_done:
    ; A cloned result has a temporary owner; an adopted result does not.
    LD A,(CC32_FOLD_TOKEN_OWNER)
    OR A
    JR Z,fold32_replace_op
    ; The constant pool keeps its owner; the compiler no longer needs one.
    LD HL,(CC32_FOLD_CONSTANT)
    LD DE,(CC32_FOLD_CONSTANT+2)
    CALL sv32_release
    RET C
fold32_replace_op:
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    PUSH HL
    LD (HL),1
    INC HL
    LD (HL),0
    INC HL
    LD (HL),0
    INC HL
    LD (HL),0
    ; These children are now unreachable. The post-parse sweep owns them
    ; until all Bison semantic frames have stopped borrowing their IDs.
    LD DE,5
    ADD HL,DE
    LD B,12
    XOR A
fold32_clear_edges:
    LD (HL),A
    INC HL
    DJNZ fold32_clear_edges
    POP HL
    LD DE,16
    ADD HL,DE
    EX DE,HL
    LD HL,CC32_FOLD_CONSTANT
    LD BC,4
    LDIR
    LD HL,CC32_SEM+8
    LD DE,CC32_SEM
    LD BC,4
    LDIR
    LD HL,CC32_SEM+8
    LD DE,CC32_NEW_OP
    LD BC,4
    LDIR
    JP semantic32_result
; All operands have already been checked as literal IVs. A flat unary or
; binary expression needs neither a separate runops context nor value stack.
fold32_integer:
    CALL n39_fold_inputs
    RET C
    CALL n39_make
    RET C
    LD (CC32_FOLD_VALUE),HL
    LD (CC32_FOLD_VALUE+2),DE
    LD (U32_VALUE),HL
    LD (U32_VALUE+2),DE
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_adopt_constant
    JR C,fold32_integer_failed
    LD (CC32_FOLD_CONSTANT),HL
    LD (CC32_FOLD_CONSTANT+2),DE
    JP fold32_mark_constant
fold32_integer_failed:
    PUSH AF
    LD HL,(CC32_FOLD_VALUE)
    LD DE,(CC32_FOLD_VALUE+2)
    CALL sv32_release
    POP AF
    RET
fold32_pop_failed:
    PUSH AF
    POP BC
    POP HL
    CALL exec32_map
    PUSH BC
    POP AF
    RET
; A failed optional byte/format fold must remain a runtime OP, so eval can
; catch the error at its original execution point. Resource failures still
; abort compilation; they are not interpreted as language-level failures.
fold32_byte_failure:
    LD B,A
    LD A,(CC32_FOLD_KIND)
    CP 115
    JR C,fold32_byte_propagate
    CP 126
    JR NC,fold32_byte_propagate
    LD A,B
    CP MM_E_UNSUPPORTED
    JP Z,fold32_destroy
    CP 9
    JP Z,fold32_destroy
fold32_byte_propagate:
    LD A,B
    SCF
    RET

fold32_load_id:
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD H,B
    LD L,C
    RET
fold32_destroy:
    LD HL,(CC32_FOLD_CONTEXT)
    LD DE,(CC32_FOLD_CONTEXT+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL exec32_delete
    RET C
    LD HL,0
    LD (CC32_FOLD_CONTEXT),HL
    LD (CC32_FOLD_CONTEXT+2),HL
    XOR A
    RET

; Return A=1 when selection is replaced, A=0 when dynamic, carry on failure.
; Literal selection preserves the selected value's existing readonly class.
fold32_selection:
    LD HL,(CC32_THEN+8)
    LD DE,(CC32_THEN+10)
    CALL fold32_const_operand
    RET C
    OR A
    RET Z
    LD A,(CC32_ACTION)
    CP 48
    JR NZ,fold32_selector
    LD HL,(CC32_ELSE+8)
    LD DE,(CC32_ELSE+10)
    CALL fold32_const_operand
    RET C
    OR A
    RET Z
fold32_selector:
    LD HL,(CC32_CONDITION+8)
    LD DE,(CC32_CONDITION+10)
    CALL fold32_const_operand
    RET C
    OR A
    RET Z
    LD A,(CC32_ACTION)
    CP 37
    JR Z,fold32_select_left
    CALL scalar32_truth
    RET C
    LD C,A
    LD A,(CC32_ACTION)
    CP 48
    JR Z,fold32_select_ternary
    CP 35
    LD A,C
    JR Z,fold32_select_and
    XOR 1
fold32_select_and:
    OR A
    JR Z,fold32_select_left
    LD HL,CC32_THEN
    JR fold32_select_copy
fold32_select_ternary:
    LD A,C
    OR A
    LD HL,CC32_THEN
    JR NZ,fold32_select_copy
    LD HL,CC32_ELSE
    JR fold32_select_copy
fold32_select_left:
    LD HL,CC32_CONDITION
fold32_select_copy:
    LD DE,CC32_SEM
    LD BC,28
    LDIR
    LD A,1
    OR A
    RET
; DE:HL OP -> A=1 and borrowed literal ID, A=0 for a nonconstant.
fold32_const_operand:
    CALL draft32_view
    RET C
    LD A,(HL)
    CP 1
    JP NZ,fold32_skip
    LD DE,16
    ADD HL,DE
    CALL fold32_load_id
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD A,1
    OR A
    RET

; Eligibility inspection must not mark a malformed PV as already converted.
; Otherwise declining to fold it would suppress its later numeric warning.
fold41_number:
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_PV
    JP NZ,n39_load_cache
    LD HL,S32_CACHE+8
    LD DE,N39_ORIGINAL_A
    LD BC,12
    LDIR
    XOR A
    LD (N39_PARSE_MODE),A
    JP n39_parse
