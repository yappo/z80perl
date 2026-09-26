; Compiler state, numeric/variable lexer, interned names and lexical bindings.
m3_init:
    LD HL,M3_STATE_BASE
    LD DE,M3_STATE_BASE+1
    LD BC,M3_STATE_END-M3_STATE_BASE-1
    LD (HL),0
    LDIR
    LD HL,NAME_BASE
    LD DE,NAME_BASE+1
    LD BC,GLOBAL_END-NAME_BASE-1
    LD (HL),0
    LDIR
    JP sv_pool_init
m3_plus_token:
    CALL m2_take
    CALL m2_peek
    JP C,m3_single_plus
    CP 61
    JP Z,m13_aadd_token
    CP 43
    JP NZ,m3_single_plus
    CALL m2_take
    LD A,TOK_INC
    JP m2_emit_token
m3_single_plus:
    LD A,TOK_PLUS
    JP m2_emit_token
m3_minus_token:
    CALL m2_take
    CALL m2_peek
    JP C,m3_single_minus
    CP 61
    JP Z,m13_asub_token
    CP 62
    JP Z,m12_arrow_token
    CP 45
    JP NZ,m3_single_minus
    CALL m2_take
    LD A,TOK_DEC
    JP m2_emit_token
m12_arrow_token:
    CALL m2_take
    LD A,TOK_ARROW
    JP m2_emit_token
m3_single_minus:
    LD A,TOK_MINUS
    JP m2_emit_token
m3_star_token:
    CALL m2_take
    CALL m2_peek
    CP 61
    JP Z,m13_amul_token
    LD A,TOK_STAR
    JP m2_emit_token
m3_slash_token:
    CALL m2_take
    CALL m2_peek
    CP 61
    JP Z,m13_adiv_token
    CP 47
    JP Z,m13_dor_token
    LD A,TOK_SLASH
    JP m2_emit_token
m3_equal_token:
    CALL m2_take
    LD A,TOK_EQUAL
    JP m2_emit_token
m3_integer_token:
    LD (NUMBER_FIRST),A
    LD HL,0
    LD (NUMBER_VALUE),HL
    LD (NAME_LENGTH),HL
m3_integer_loop:
    CALL m2_take
    SUB 48
    LD C,A
    LD B,0
    LD HL,(NUMBER_VALUE)
    ADD HL,HL
    LD D,H
    LD E,L
    ADD HL,HL
    ADD HL,HL
    ADD HL,DE
    ADD HL,BC
    LD (NUMBER_VALUE),HL
    LD HL,(NAME_LENGTH)
    INC HL
    LD (NAME_LENGTH),HL
    CALL m2_peek
    JP C,m3_integer_end
    CP 48
    JP C,m3_integer_end
    CP 58
    JP C,m3_integer_loop
m3_integer_end:
    ; Leading zero, suffixes and nondecimal forms are never silently read as decimal.
    LD HL,(NAME_LENGTH)
    DEC HL
    LD A,H
    OR L
    JP Z,m3_integer_suffix
    LD A,(NUMBER_FIRST)
    CP 48
    JP Z,m2_error_unsupported
m3_integer_suffix:
    CALL m2_peek
    JP C,m3_integer_ready
    CP 46
    JP Z,m2_error_unsupported
    CALL m2_is_word
    JP C,m2_error_unsupported
m3_integer_ready:
    CALL m3_new_constant
    PUSH HL
    LD DE,(NUMBER_VALUE)
    CALL m3_write_iv
    POP HL
    LD A,TOK_INT
    JP m2_emit_token
m3_new_constant:
    LD HL,(IMAGE_SV_COUNT)
    INC HL
    LD DE,SV_CAPACITY+1
    OR A
    SBC HL,DE
    JP NC,m2_error_sv_capacity
    ADD HL,DE
    LD (IMAGE_SV_COUNT),HL
    LD (TOKEN_VALUE),HL
    JP resolve_sv
m3_variable_token:
    CALL m2_take
    CALL m2_peek
    JP C,m2_error_lexical
    CP 48
    JP C,m3_variable_first
    CP 58
    JP C,m2_error_unsupported
m3_variable_first:
    CALL m2_is_word
    JP NC,m2_error_unsupported
    LD HL,(LEX_PTR)
    LD (WORD_START),HL
m3_variable_loop:
    CALL m2_take
    CALL m2_peek
    JP C,m3_variable_end
    CALL m2_is_word
    JP C,m3_variable_loop
m3_variable_end:
    LD HL,(LEX_PTR)
    LD DE,(WORD_START)
    OR A
    SBC HL,DE
    LD (NAME_LENGTH),HL
    CALL m14_variable_kind
    CALL m3_intern_name
    LD (TOKEN_VALUE),HL
    LD A,(ARRAY_TOKEN)
    JP m2_emit_token

; Names are source slices (ptr,length), source bytes live for the program.
; Record +4 caches global binding ID, zero until first compiled use.
m3_intern_name:
    LD HL,NAME_BASE
    LD (NAME_CURSOR),HL
    LD HL,1
    LD (NAME_ID),HL
m3_name_scan:
    LD HL,(NAME_ID)
    LD DE,(NAME_COUNT)
    OR A
    SBC HL,DE
    JP C,m3_name_compare
    JP Z,m3_name_compare
    JP m3_name_new
m3_name_compare:
    LD HL,(NAME_CURSOR)
    LD DE,7
    ADD HL,DE
    LD A,(NAME_SIGIL)
    CP (HL)
    JP NZ,m3_name_next
    LD HL,(NAME_CURSOR)
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD HL,(NAME_LENGTH)
    OR A
    SBC HL,DE
    JP NZ,m3_name_next
    LD HL,(NAME_CURSOR)
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD HL,(WORD_START)
    LD BC,(NAME_LENGTH)
m3_name_bytes:
    LD A,(DE)
    CP (HL)
    JP NZ,m3_name_next
    INC HL
    INC DE
    DEC BC
    LD A,B
    OR C
    JP NZ,m3_name_bytes
    LD HL,(NAME_ID)
    RET
m3_name_next:
    LD HL,(NAME_CURSOR)
    LD DE,8
    ADD HL,DE
    LD (NAME_CURSOR),HL
    LD HL,(NAME_ID)
    INC HL
    LD (NAME_ID),HL
    JP m3_name_scan
m3_name_new:
    LD HL,(NAME_COUNT)
    LD DE,NAME_CAPACITY
    OR A
    SBC HL,DE
    JP NC,m3_error_names
    ADD HL,DE
    INC HL
    LD (NAME_COUNT),HL
    PUSH HL
    CALL m3_name_address
    LD DE,(WORD_START)
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    LD DE,(NAME_LENGTH)
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    INC HL
    INC HL
    INC HL
    LD A,(NAME_SIGIL)
    LD (HL),A
    POP HL
    RET
m3_name_address:
    DEC HL
    LD DE,NAME_BASE
    JP m3_sv_address

; Resolve NAME_ID: newest visible pad first, otherwise a main global slot.
m3_resolve_name:
    CALL m15_argument_name
    RET C
    LD HL,(PAD_COUNT)
    LD B,H
    LD C,L
    LD DE,PAD_BASE-8
    CALL m3_sv_address
m3_pad_scan:
    LD A,B
    OR C
    JP Z,m3_resolve_global
    PUSH HL
    LD DE,6
    ADD HL,DE
    LD A,(HL)
    POP HL
    CP 1
    JP NZ,m3_pad_next
    LD E,(HL)
    INC HL
    LD D,(HL)
    DEC HL
    PUSH HL
    LD HL,(NAME_ID)
    OR A
    SBC HL,DE
    POP HL
    JP NZ,m3_pad_next
    PUSH HL
    LD DE,7
    ADD HL,DE
    LD A,(COMPILE_UNIT)
    CP (HL)
    JP NZ,m12_resolve_capture
    POP HL
    LD H,B
    LD L,C
    LD DE,256
    ADD HL,DE
    LD (BIND_ID),HL
    RET
m3_pad_next:
    LD DE,8
    OR A
    SBC HL,DE
    DEC BC
    JP m3_pad_scan
m3_resolve_global:
    LD HL,(NAME_ID)
    CALL m3_name_address
    LD DE,4
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD A,D
    OR E
    JP Z,m3_new_global
    EX DE,HL
    LD (BIND_ID),HL
    RET
m3_new_global:
    LD HL,(GLOBAL_COUNT)
    LD DE,GLOBAL_CAPACITY
    OR A
    SBC HL,DE
    JP NC,m3_error_global
    ADD HL,DE
    PUSH HL
    INC HL
    LD (GLOBAL_COUNT),HL
    LD DE,384
    ADD HL,DE
    LD (BIND_ID),HL
    POP HL
    LD DE,GLOBAL_BASE
    CALL m3_sv_address
    LD DE,(NAME_ID)
    LD (HL),E
    INC HL
    LD (HL),D
    ; Runtime SV ID remains zero until the first executed write.
    LD HL,(NAME_ID)
    CALL m3_name_address
    LD DE,4
    ADD HL,DE
    LD DE,(BIND_ID)
    LD (HL),E
    INC HL
    LD (HL),D
    EX DE,HL
    RET
; Declare only after RHS is reduced. my $_ is not an ordinary lexical.
m3_declare_name:
    LD HL,(NAME_ID)
    CALL m3_name_address
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD A,(HL)
    CP 1
    JP NZ,m3_declare_allocate
    INC HL
    LD A,(HL)
    OR A
    JP NZ,m3_declare_allocate
    LD A,(DE)
    CP 95
    JP Z,m2_error_unsupported
m3_declare_allocate:
    LD HL,(PAD_COUNT)
    LD DE,PAD_CAPACITY
    OR A
    SBC HL,DE
    JP NC,m3_error_pad
    ADD HL,DE
    PUSH HL
    INC HL
    LD (PAD_COUNT),HL
    LD DE,256
    ADD HL,DE
    LD (BIND_ID),HL
    POP HL
    LD DE,PAD_BASE
    CALL m3_sv_address
    LD DE,(NAME_ID)
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    LD DE,(COMPILE_SCOPE)
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    ; +4 is the runtime SV ID (zero), +6 is compile visibility.
    INC HL
    INC HL
    LD (HL),1
    INC HL
    LD A,(COMPILE_UNIT)
    LD (HL),A
    LD HL,(BIND_ID)
    RET
; Compile scope helpers are exercised directly in M3; M4 supplies block actions.
; Each entry has a unique scope ID, while the stack restores the outer ID.
m3_compile_enter:
    LD HL,(COMPILE_DEPTH)
    LD DE,(COMPILE_SCOPE_END-COMPILE_SCOPE_BASE)/2
    OR A
    SBC HL,DE
    JP NC,m3_error_scope
    ADD HL,DE
    PUSH HL
    INC HL
    LD (COMPILE_DEPTH),HL
    POP HL
    ADD HL,HL
    LD DE,COMPILE_SCOPE_BASE
    ADD HL,DE
    LD DE,(COMPILE_SCOPE)
    LD (HL),E
    INC HL
    LD (HL),D
    LD HL,(NEXT_SCOPE_ID)
    INC HL
    LD A,H
    OR L
    JP Z,m3_error_scope
    LD (NEXT_SCOPE_ID),HL
    LD (COMPILE_SCOPE),HL
    RET
m3_compile_leave:
    LD HL,(COMPILE_DEPTH)
    LD A,H
    OR L
    JP Z,m3_error_scope
    LD HL,PAD_BASE
    LD BC,(PAD_COUNT)
m3_hide_scan:
    LD A,B
    OR C
    JP Z,m3_hide_done
    PUSH HL
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD HL,(COMPILE_SCOPE)
    OR A
    SBC HL,DE
    POP HL
    PUSH HL
    JP NZ,m3_hide_next
    LD DE,6
    ADD HL,DE
    LD (HL),0
m3_hide_next:
    POP HL
    LD DE,8
    ADD HL,DE
    DEC BC
    JP m3_hide_scan
m3_hide_done:
    LD HL,(COMPILE_DEPTH)
    DEC HL
    LD (COMPILE_DEPTH),HL
    ADD HL,HL
    LD DE,COMPILE_SCOPE_BASE
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (COMPILE_SCOPE),DE
    RET
m3_error_names:
    LD A,E_NAMES
    LD HL,m3_msg_names
    JP m2_fail
m3_error_pad:
    LD A,E_PAD
    LD HL,m3_msg_pad
    JP m2_fail
m3_error_global:
    LD A,E_GLOBAL
    LD HL,m3_msg_global
    JP m2_fail
m3_error_variables:
    LD A,E_VARIABLES
    LD HL,m3_msg_variables
    JP m2_fail
m3_msg_names: DB "Z80 name capacity error",0
m3_msg_pad: DB "Z80 pad capacity error",0
m3_msg_global: DB "Z80 global capacity error",0
m3_msg_variables: DB "Z80 different variables in arithmetic",0
