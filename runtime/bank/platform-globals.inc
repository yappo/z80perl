; Platform facts describe this virtual machine, never the browser's host OS.
; These entries run on the root reserved C page before a compiler is created.
platform59_initialize:
    LD A,15
    CALL platform59_name
    RET C
    LD A,24
    CALL platform59_name
    RET C
    LD BC,1
    CALL sv32_make_iv
    RET C
    LD (ML32_TEMP2),HL
    LD (ML32_TEMP2+2),DE
    LD A,36
    JP platform59_publish
platform59_name:
    PUSH AF
    LD HL,platform59_text
    LD DE,S32_BYTES
    LD BC,7
    LDIR
    LD HL,7
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    POP BC
    RET C
    LD (ML32_TEMP2),HL
    LD (ML32_TEMP2+2),DE
    LD A,B
platform59_publish:
    LD (S32_BYTES+1),A
    LD A,36
    LD (S32_BYTES),A
    LD HL,S32_BYTES
    LD BC,2
    JP module59_global_publish_key
platform59_program:
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    CALL unit32_view
    RET C
    LD DE,28
    ADD HL,DE
    CALL named32_read_id
    CALL sv32_make_pv
    RET C
    LD (ML32_TEMP2),HL
    LD (ML32_TEMP2+2),DE
    LD A,48
    JP platform59_publish
platform59_text:
    DB "z80perl"

; perl.c S_Internals_V returns option strings, build date, and local patches.
; No host build date or patch list belongs to the Z80 runtime. Taint tracking
; is not implemented. Its absence must be visible to Config's own generator.
platform59_options:
    CALL av32_new
    JP C,universal34_failed
    LD (UN34_RESULT),HL
    LD (UN34_RESULT+2),DE
    LD HL,platform59_binary_options
    LD DE,S32_BYTES
    LD BC,platform59_binary_end-platform59_binary_options
    LDIR
    LD HL,platform59_binary_end-platform59_binary_options
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    CALL NC,platform59_option_add
    JP C,universal34_failed
    LD HL,platform59_other_options
    LD DE,S32_BYTES
    LD BC,platform59_other_end-platform59_other_options
    LDIR
    LD HL,platform59_other_end-platform59_other_options
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    CALL NC,platform59_option_add
    JP C,universal34_failed
    CALL sv32_new
    CALL NC,platform59_option_add
    JP C,universal34_failed
    LD HL,(UN34_RESULT)
    LD DE,(UN34_RESULT+2)
    JP universal34_result
platform59_option_add:
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,(UN34_RESULT)
    LD DE,(UN34_RESULT+2)
    CALL av32_length
    RET C
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    LD HL,(UN34_RESULT)
    LD DE,(UN34_RESULT+2)
    CALL av32_set
    RET C
    LD HL,MR34_PART
    JP sv32_clear_owner
platform59_binary_options:
    DB " USE_64_BIT_INT"
platform59_binary_end:
platform59_other_options:
    DB " NO_TAINT_SUPPORT"
platform59_other_end:
; $$ is the process identity unless a following identifier starts $$name.
; Array/hash sigils followed by $ retain their ordinary dereference grammar.
lexer59_dollar:
    LD A,(CC32_LEX_KIND)
    CP TOK_VAR
    JR NZ,lexer59_dollar_deref
    PUSH BC
    CALL lexer59_dollar_operand
    POP BC
    JR C,lexer59_dollar_deref
    JP lexer32_exception_name
lexer59_dollar_deref:
    JP lexer32_deref

; toke.c scan_ident: identifier, digit, '$', '{', or leading '::'.
; Carry means that the current '$' begins the dereference operand.
lexer59_dollar_operand:
    CALL lexer32_ahead
    LD B,A
    CP 128
    JR NC,lexer59_dollar_unicode
    CALL lexer32_identifier_start
    RET C
    LD A,B
    CP 123
    JR Z,lexer59_dollar_yes
    CP 36
    JR Z,lexer59_dollar_yes
    CP 48
    JR C,lexer59_dollar_colon
    CP 58
    RET C
lexer59_dollar_colon:
    CP 58
    JR NZ,lexer59_dollar_no
    CALL lexer32_mark
    CALL source32_take
    CALL source32_take
    CALL source32_peek
    PUSH AF
    CALL lexer32_restore
    POP AF
    CP 58
    JR NZ,lexer59_dollar_no
lexer59_dollar_yes:
    SCF
    RET
lexer59_dollar_no:
    OR A
    RET
lexer59_dollar_unicode:
    ; Unicode classification reads from the source position, not only A.
    CALL lexer32_mark
    CALL source32_take
    CALL source32_peek
    CALL lexer32_identifier_start
    PUSH AF
    CALL lexer32_restore
    POP AF
    RET

lexer59_braced_sigil:
    PUSH BC
    CALL quote59_braced_expression
    POP BC
    RET C
    CP 2
    JP Z,quote59_braced_element
    OR A
    JP NZ,lexer32_deref
    ; A name inside braces denotes the variable itself, including lexicals.
    ; An actual expression continues through the ordinary dereference grammar.
    CALL source32_take
    CALL lexer32_space
    CALL lexer32_scan_word
    RET C
    CALL lexer32_space
    CALL source32_take
    CP 125
    JP NZ,lexer32_unsupported
    JP lexer32_variable_classify

; A second dot followed by digits makes a bare v-string (5.44.0).
; Reuse the existing v-string value construction after rewinding the token.
lexer59_dotted_version:
    CALL lexer32_ahead
    CP 48
    JP C,lexer39_done
    CP 58
    JP NC,lexer39_done
    CALL lexer32_mark
    LD HL,CC32_LEX_START
    LD DE,CC32_POSITION
    LD BC,12
    LDIR
    CALL source32_peek
    CP 48
    JR C,lexer59_not_version
    CP 58
    JR NC,lexer59_not_version
    CALL lexer32_clear
    RET C
    JP lexer39_vpart
lexer59_not_version:
    CALL lexer32_restore
    JP lexer39_done
