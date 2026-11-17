; Bindings own sigil-prefixed persistent names. The compiler status byte at
; binding+24 is 0 global, 1 visible lexical, 2 pending lexical, 3 closed.
; It is not a live SV or a runtime reference count. Pending declarations
; become visible only when the statement has completed.
CC32_NAME_BUFFER EQU 0xC230
CC32_NAME_SOURCE EQU 0xC234
CC32_NAME_POSITION EQU 0xC238
CC32_NAME_LENGTH EQU 0xC23C
CC32_SYMBOL_VECTOR EQU 0xC240
CC32_SYMBOL_INDEX EQU 0xC244
CC32_SYMBOL_BINDING EQU 0xC248
CC32_SYMBOL_SIGIL EQU 0xC24C
CC32_SYMBOL_MODE EQU 0xC24D
CC32_SYMBOL_ERROR EQU 0xC24E
CC32_DEFAULT_SIGIL EQU 0xC24F
CC32_DEFAULT_CHAR EQU 0xC45C
CC32_SYMBOL_GLOBAL EQU 0xC448
CC32_SCOPE EQU 0xC250
CC32_SCOPE_SERIAL EQU 0xC254
CC32_FUNCTION EQU 0xC258
; Earliest still-pending binding slot plus one; zero means no introduction
; work. The compiler page owns this u32 and is zeroed/saved as a whole.
CC32_PENDING_INTRO EQU 0xC0C8

; DE:HL readonly name PV, A=0 scalar/2 array/4 hash. Return binding ID.
symbol32_resolve:
    LD (CC32_SYMBOL_SIGIL),A
    XOR A
    JR symbol32_begin
symbol32_declare:
    CALL compiler32_hint_block
    LD (CC32_SYMBOL_SIGIL),A
    LD A,1
symbol32_begin:
    LD (CC32_SYMBOL_MODE),A
    LD BC,0
    LD (CC32_NAME_BUFFER),BC
    LD (CC32_NAME_BUFFER+2),BC
    LD (CC32_SYMBOL_GLOBAL),BC
    LD (CC32_SYMBOL_GLOBAL+2),BC
    LD (NS32_SYMBOL_RAW),HL
    LD (NS32_SYMBOL_RAW+2),DE
    LD (NS32_PENDING_OUR),BC
    LD (NS32_PENDING_OUR+2),BC
    CALL namespace32_scan
    JP C,symbol32_failed
    CALL regex36_lexical_name
    JP C,symbol32_failed
    LD A,(NS32_EXPLICIT)
    OR A
    JR Z,symbol32_unqualified
    LD A,(CC32_SYMBOL_MODE)
    OR A
    JP NZ,lexer32_unsupported
    JP symbol32_qualified
symbol32_unqualified:
    LD HL,(NS32_SYMBOL_RAW)
    LD DE,(NS32_SYMBOL_RAW+2)
    CALL symbol32_name
    JP C,symbol32_failed
    LD A,(CC32_SYMBOL_MODE)
    OR A
    JP NZ,symbol32_new_lexical
    CALL symbol32_vector
    JP C,symbol32_failed
symbol32_find:
    CALL symbol32_previous
    JP C,symbol32_failed
    OR A
    JP Z,symbol32_global_fallback
    LD A,(B32_CACHE+12)
    AND 1
    JR Z,symbol32_local_candidate
    LD A,(CC32_SYMBOL_MODE)
    CP 2
    JP NZ,symbol32_find
    JR symbol32_candidate
symbol32_local_candidate:
    LD A,(CC32_SYMBOL_MODE)
    CP 2
    JP Z,symbol32_find
    LD A,(B32_CACHE+24)
    CP 1
    JR Z,symbol32_candidate
    CP 2
    JP NZ,symbol32_find
    LD A,(B32_CACHE+12)
    AND 16
    JP Z,symbol32_find
symbol32_candidate:
    LD A,(B32_CACHE+12)
    AND 6
    LD B,A
    LD A,(CC32_SYMBOL_SIGIL)
    CP B
    JP NZ,symbol32_find
    LD HL,(B32_CACHE)
    LD DE,(B32_CACHE+2)
    CALL buf_length
    JP C,symbol32_failed
    LD BC,(CC32_NAME_LENGTH)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    JR NZ,symbol32_find
    EX DE,HL
    LD BC,(CC32_NAME_LENGTH+2)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    JR NZ,symbol32_find
    LD HL,B32_CACHE
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,(CC32_NAME_BUFFER)
    LD DE,(CC32_NAME_BUFFER+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,symbol32_compare_source
    LD HL,CC32_NAME_BUFFER
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,CC32_NAME_LENGTH
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL symbol32_zero_positions
    JR symbol32_compare
symbol32_compare_source:
    ; Compare the existing binding's name after its sigil with the retained
    ; token PV. A successful lookup does not allocate/copy another name.
    LD HL,CC32_NAME_SOURCE
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,CC32_NAME_POSITION
    LD DE,BF_DST_POS
    LD BC,4
    LDIR
    LD HL,1
    LD (BF_SRC_POS),HL
    DEC HL
    LD (BF_SRC_POS+2),HL
    LD HL,(CC32_NAME_LENGTH)
    LD DE,(CC32_NAME_LENGTH+2)
    LD A,H
    OR L
    DEC HL
    JR NZ,symbol32_compare_count
    DEC DE
symbol32_compare_count:
    LD (BF_COUNT),HL
    LD (BF_COUNT+2),DE
symbol32_compare:
    CALL buf_compare
    JP C,symbol32_failed
    OR A
    JR NZ,symbol32_find
    LD A,(B32_CACHE+12)
    AND 1
    JR Z,symbol32_lexical_found
    LD A,(CC32_SYMBOL_MODE)
    CP 2
    JR Z,symbol32_found
    ; A global created while a my declaration is pending can be newer
    ; than that lexical. Remember it, but prefer any visible lexical.
    LD HL,CC32_SYMBOL_BINDING
    LD DE,CC32_SYMBOL_GLOBAL
    LD BC,4
    LDIR
    JP symbol32_find
symbol32_lexical_found:
    CALL warning41_unavailable
    JP C,symbol32_failed
    LD A,(B32_CACHE+12)
    AND 16
    JP NZ,symbol32_alias_found
    LD HL,(B32_CACHE+8)
    LD DE,(CC32_FUNCTION)
    OR A
    SBC HL,DE
    JR NZ,symbol32_needs_capture
    LD HL,(B32_CACHE+10)
    LD DE,(CC32_FUNCTION+2)
    OR A
    SBC HL,DE
    JR NZ,symbol32_needs_capture
symbol32_found:
    CALL symbol32_release_name
    RET C
    LD HL,(CC32_SYMBOL_BINDING)
    LD DE,(CC32_SYMBOL_BINDING+2)
    XOR A
    RET
symbol32_needs_capture:
    CALL compiler32_capture
    JP C,symbol32_failed
    JP symbol32_found
symbol32_alias_found:
    LD A,(B32_CACHE+24)
    CP 2
    JR NZ,symbol32_alias_visible
    ; The newest pending alias is a fallback only. A visible my/our from
    ; before this statement still wins, including an enclosing scope.
    LD HL,(NS32_PENDING_OUR)
    LD DE,(NS32_PENDING_OUR+2)
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,symbol32_find
    LD HL,B32_CACHE+28
    LD DE,NS32_PENDING_OUR
    LD BC,4
    LDIR
    JP symbol32_find
symbol32_alias_visible:
    LD HL,B32_CACHE+28
    LD DE,CC32_SYMBOL_BINDING
    LD BC,4
    LDIR
symbol32_alias_read:
    LD HL,(CC32_SYMBOL_BINDING)
    LD DE,(CC32_SYMBOL_BINDING+2)
    CALL binding32_read
    JP C,symbol32_failed
    JP symbol32_found
symbol32_global_fallback:
    LD A,(CC32_SYMBOL_MODE)
    CP 2
    JP Z,symbol32_new_global
    LD HL,(NS32_PENDING_OUR)
    LD DE,(NS32_PENDING_OUR+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,symbol40_unqualified_global
    LD (CC32_SYMBOL_BINDING),HL
    LD (CC32_SYMBOL_BINDING+2),DE
    JR symbol32_alias_read
symbol40_unqualified_global:
    CALL hints40_check_vars
    JP C,symbol32_failed
    LD A,(CC56_STRICT_RECOVERY)
    OR A
    JR Z,symbol32_qualified
    CALL symbol32_qualified
    RET C
    PUSH DE
    PUSH HL
    CALL binding32_view
    JR C,symbol56_recovery_return
    LD DE,25
    ADD HL,DE
    LD (HL),1
    XOR A
symbol56_recovery_return:
    POP HL
    POP DE
    RET
symbol32_qualified:
    LD A,1
symbol32_qualified_mode:
    LD HL,(NS32_SYMBOL_RAW)
    LD DE,(NS32_SYMBOL_RAW+2)
    CALL stash32_compiler_symbol
    JP C,symbol32_failed
    CALL namespace32_name
    JP C,symbol32_failed
    CALL symbol32_name
    JP C,symbol32_failed
    LD A,2
    LD (CC32_SYMBOL_MODE),A
    CALL symbol32_vector
    JP C,symbol32_failed
    JP symbol32_find
; Explicit global lookup used by our and sort. It bypasses lexical aliases.
symbol32_global:
    LD (CC32_SYMBOL_SIGIL),A
    LD A,1
    JR symbol32_global_mode
symbol32_global_our:
    LD (CC32_SYMBOL_SIGIL),A
    LD A,3
symbol32_global_mode:
    LD (NS32_SYMBOL_RAW),HL
    LD (NS32_SYMBOL_RAW+2),DE
    LD HL,0
    LD (CC32_NAME_BUFFER),HL
    LD (CC32_NAME_BUFFER+2),HL
    JP symbol32_qualified_mode
symbol32_our:
    LD (NS32_OUR_SIGIL),A
    LD (NS32_OUR_RAW),HL
    LD (NS32_OUR_RAW+2),DE
    CALL namespace32_scan
    RET C
    LD A,(NS32_EXPLICIT)
    OR A
    JP NZ,lexer32_unsupported
    LD HL,(NS32_OUR_RAW)
    LD DE,(NS32_OUR_RAW+2)
    LD A,(NS32_OUR_SIGIL)
    CALL symbol32_global_our
    RET C
    LD (NS32_OUR_TARGET),HL
    LD (NS32_OUR_TARGET+2),DE
    CALL warning56_once_our
    RET C
    LD HL,(NS32_OUR_RAW)
    LD DE,(NS32_OUR_RAW+2)
    LD A,(NS32_OUR_SIGIL)
    ; This flag permits our $_ while keeping my $_ unsupported.
    OR 16
    CALL symbol32_declare
    RET C
    LD (NS32_OUR_ALIAS),HL
    LD (NS32_OUR_ALIAS+2),DE
    CALL binding32_view
    RET C
    LD DE,28
    ADD HL,DE
    EX DE,HL
    LD HL,NS32_OUR_TARGET
    LD BC,4
    LDIR
    LD HL,NS32_OUR_TARGET
    LD DE,CC32_SYMBOL_BINDING
    LD BC,4
    LDIR
    JP symbol32_alias_read
symbol32_new_global:
    CALL symbol32_materialize_name
    JP C,symbol32_failed
    CALL symbol32_underscore
    JP C,symbol32_failed
    LD B,A
    LD A,(CC32_SYMBOL_SIGIL)
    AND 6
    CP 2
    LD A,0
    JR NZ,symbol32_global_flags
    LD A,B
    OR A
    LD A,0
    JR Z,symbol32_global_flags
    LD A,8
symbol32_global_flags:
    LD B,A
    LD A,(CC32_SYMBOL_SIGIL)
    OR B
    OR 1
    CALL exception32_binding_flags
    JP C,symbol32_failed
    LD (B32_FLAGS),A
    LD HL,0
    LD (B32_SCOPE),HL
    LD (B32_SCOPE+2),HL
    LD (B32_FUNCTION),HL
    LD (B32_FUNCTION+2),HL
    JR symbol32_new
symbol32_new_lexical:
    CALL symbol32_materialize_name
    JP C,symbol32_failed
    CALL exception32_lexical_name
    JP C,symbol32_failed
    LD A,(CC32_SYMBOL_SIGIL)
    AND 16
    JR NZ,symbol32_lexical_allowed
    CALL symbol32_underscore
    JP C,symbol32_failed
    OR A
    JR Z,symbol32_lexical_allowed
    LD A,MM_E_UNSUPPORTED
    JP symbol32_failed
symbol32_lexical_allowed:
    LD HL,(CC32_SCOPE)
    LD DE,(CC32_SCOPE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,symbol32_scope_ready
    LD HL,1
    LD (CC32_SCOPE),HL
    LD (CC32_SCOPE_SERIAL),HL
symbol32_scope_ready:
    CALL warning56_shadow
    JP C,symbol32_failed
    LD HL,CC32_SCOPE
    LD DE,B32_SCOPE
    LD BC,4
    LDIR
    LD HL,CC32_FUNCTION
    LD DE,B32_FUNCTION
    LD BC,4
    LDIR
    LD A,(CC32_SYMBOL_SIGIL)
    LD (B32_FLAGS),A
symbol32_new:
    LD HL,CC32_NAME_BUFFER
    LD DE,B32_NAME
    LD BC,4
    LDIR
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL binding32_new
    JR C,symbol32_failed
    LD (CC32_SYMBOL_BINDING),HL
    LD (CC32_SYMBOL_BINDING+2),DE
    CALL package32_register_binding
    JR C,symbol32_failed
    LD A,(CC32_SYMBOL_MODE)
    CP 1
    JR NZ,symbol32_found
    CALL binding32_view
    LD DE,24
    ADD HL,DE
    LD (HL),2
    LD DE,(CC32_PENDING_INTRO)
    LD BC,(CC32_PENDING_INTRO+2)
    LD A,D
    OR E
    OR B
    OR C
    JR NZ,symbol32_found
    ; binding32_new has checked that slot+1 fits its u32 vector length.
    LD DE,-4
    ADD HL,DE
    LD DE,CC32_PENDING_INTRO
    LD BC,4
    LDIR
    LD HL,CC32_PENDING_INTRO
    CALL source32_increment
    JP C,symbol32_failed
    JR symbol32_found
symbol32_failed:
    LD (CC32_SYMBOL_ERROR),A
    CALL symbol32_release_name
    LD A,(CC32_SYMBOL_ERROR)
    SCF
    RET
symbol32_release_name:
    LD HL,(CC32_NAME_BUFFER)
    LD DE,(CC32_NAME_BUFFER+2)
    LD BC,0
    LD (CC32_NAME_BUFFER),BC
    LD (CC32_NAME_BUFFER+2),BC
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP buf_release
symbol32_zero_positions:
    LD HL,0
    LD (BF_SRC_POS),HL
    LD (BF_SRC_POS+2),HL
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    RET
symbol32_name:
    CALL sv32_view
    RET C
    LD A,(HL)
    CP 2
    JP NZ,av32_type_error
    LD DE,8
    ADD HL,DE
    LD DE,CC32_NAME_SOURCE
    LD BC,12
    LDIR
    LD HL,CC32_NAME_LENGTH
    JP source32_increment
symbol32_materialize_name:
    LD HL,(CC32_NAME_BUFFER)
    LD DE,(CC32_NAME_BUFFER+2)
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    LD HL,(CC32_NAME_LENGTH)
    LD DE,(CC32_NAME_LENGTH+2)
    CALL buf_new
    RET C
    LD (CC32_NAME_BUFFER),HL
    LD (CC32_NAME_BUFFER+2),DE
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    CALL symbol32_zero_positions
    LD HL,1
    LD (BF_COUNT),HL
    DEC HL
    LD (BF_COUNT+2),HL
    LD A,(CC32_SYMBOL_SIGIL)
    AND 6
    CP 2
    LD A,64
    JR Z,symbol32_sigil_ready
    LD A,(CC32_SYMBOL_SIGIL)
    AND 6
    CP 4
    LD A,37
    JR Z,symbol32_sigil_ready
    LD A,36
symbol32_sigil_ready:
    LD (BF_FILL),A
    CALL buf_fill
    RET C
    LD HL,CC32_NAME_SOURCE
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,CC32_NAME_POSITION
    LD DE,BF_SRC_POS
    LD BC,4
    LDIR
    LD HL,1
    LD (BF_DST_POS),HL
    LD HL,(CC32_NAME_LENGTH)
    LD DE,(CC32_NAME_LENGTH+2)
    LD A,H
    OR L
    JR NZ,symbol32_name_count
    DEC DE
symbol32_name_count:
    DEC HL
    LD (BF_COUNT),HL
    LD (BF_COUNT+2),DE
    JP buf_copy
; Reverse iteration through unit-owned bindings. Return A=1 for a record,
; A=0 at end; carry only for storage errors. Cache and ID remain available.
symbol32_vector:
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_view
    RET C
    LD DE,16
    ADD HL,DE
    LD DE,CC32_SYMBOL_VECTOR
    LD BC,4
    LDIR
    LD HL,(CC32_SYMBOL_VECTOR)
    LD DE,(CC32_SYMBOL_VECTOR+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,symbol32_vector_empty
    CALL vec_length
    RET C
symbol32_vector_empty:
    LD (CC32_SYMBOL_INDEX),HL
    LD (CC32_SYMBOL_INDEX+2),DE
    XOR A
    RET
symbol32_previous:
    LD HL,(CC32_SYMBOL_INDEX)
    LD DE,(CC32_SYMBOL_INDEX+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD A,H
    OR L
    JR NZ,symbol32_previous_low
    DEC DE
symbol32_previous_low:
    DEC HL
    LD (CC32_SYMBOL_INDEX),HL
    LD (CC32_SYMBOL_INDEX+2),DE
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(CC32_SYMBOL_VECTOR)
    LD DE,(CC32_SYMBOL_VECTOR+2)
    CALL vec_read
    RET C
    LD HL,(VC_ITEM)
    LD DE,(VC_ITEM+2)
    LD (CC32_SYMBOL_BINDING),HL
    LD (CC32_SYMBOL_BINDING+2),DE
    CALL binding32_read
    RET C
    LD A,1
    OR A
    RET
symbol32_introduce:
    LD HL,(CC32_PENDING_INTRO)
    LD DE,(CC32_PENDING_INTRO+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    ; This synchronous operation does not resolve names. Reuse lookup's
    ; global-fallback scratch for the old lower bound while rebuilding the
    ; pending bound for declarations belonging to other functions.
    LD (CC32_SYMBOL_GLOBAL),HL
    LD (CC32_SYMBOL_GLOBAL+2),DE
    LD HL,0
    LD (CC32_PENDING_INTRO),HL
    LD (CC32_PENDING_INTRO+2),HL
    CALL symbol32_vector
    RET C
symbol32_introduce_next:
    LD HL,(CC32_SYMBOL_INDEX)
    LD DE,(CC32_SYMBOL_GLOBAL)
    OR A
    SBC HL,DE
    LD HL,(CC32_SYMBOL_INDEX+2)
    LD DE,(CC32_SYMBOL_GLOBAL+2)
    SBC HL,DE
    JR C,symbol32_introduce_done
    CALL symbol32_previous
    RET C
    OR A
    RET Z
    LD A,(B32_CACHE+24)
    CP 2
    JR NZ,symbol32_introduce_next
    LD HL,(B32_CACHE+8)
    LD DE,(CC32_FUNCTION)
    OR A
    SBC HL,DE
    JR NZ,symbol32_introduce_keep
    LD HL,(B32_CACHE+10)
    LD DE,(CC32_FUNCTION+2)
    OR A
    SBC HL,DE
    JR NZ,symbol32_introduce_keep
    LD HL,(CC32_SYMBOL_BINDING)
    LD DE,(CC32_SYMBOL_BINDING+2)
    CALL binding32_view
    RET C
    LD DE,24
    ADD HL,DE
    LD (HL),1
    JR symbol32_introduce_next
symbol32_introduce_keep:
    ; Reverse traversal makes the last retained slot the earliest one.
    LD HL,CC32_SYMBOL_INDEX
    LD DE,CC32_PENDING_INTRO
    LD BC,4
    LDIR
    LD HL,CC32_PENDING_INTRO
    CALL source32_increment
    RET C
    JR symbol32_introduce_next
symbol32_introduce_done:
    XOR A
    RET

; $_ is a persistent normal global binding. Its spelling is generated by
; Z80, independent of source storage and lexer scratch lifetime.
symbol32_default:
    XOR A
    LD (CC32_DEFAULT_SIGIL),A
    JR symbol32_default_local
symbol32_default_arguments:
    LD A,2
    LD (CC32_DEFAULT_SIGIL),A
symbol32_default_local:
    XOR A
    LD (CC32_SYMBOL_MODE),A
    LD A,95
    LD (CC32_DEFAULT_CHAR),A
    JR symbol32_default_start
symbol32_literal_global:
    LD (CC32_DEFAULT_CHAR),A
    XOR A
    LD (CC32_DEFAULT_SIGIL),A
    LD A,2
    LD (CC32_SYMBOL_MODE),A
symbol32_default_start:
    LD HL,CC32_TOKEN_VALUE
    LD DE,NS32_SAVED_TOKEN
    LD BC,4
    LDIR
    CALL lexer32_clear
    LD A,(CC32_DEFAULT_CHAR)
    CALL lexer32_append
    RET C
    CALL lexer32_text_value
    RET C
    LD (NS32_SYMBOL_RAW),HL
    LD (NS32_SYMBOL_RAW+2),DE
    LD HL,NS32_SAVED_TOKEN
    LD DE,CC32_TOKEN_VALUE
    LD BC,4
    LDIR
    LD HL,(NS32_SYMBOL_RAW)
    LD DE,(NS32_SYMBOL_RAW+2)
    LD A,(CC32_SYMBOL_MODE)
    CP 2
    LD A,(CC32_DEFAULT_SIGIL)
    JP Z,symbol32_global
    JP symbol32_resolve

symbol32_underscore:
    LD HL,(CC32_NAME_LENGTH+2)
    LD A,H
    OR L
    JR NZ,symbol32_not_underscore
    LD HL,(CC32_NAME_LENGTH)
    LD DE,2
    OR A
    SBC HL,DE
    JR NZ,symbol32_not_underscore
    LD HL,0
    LD (BF_POS+2),HL
    INC HL
    LD (BF_POS),HL
    LD HL,(CC32_NAME_BUFFER)
    LD DE,(CC32_NAME_BUFFER+2)
    CALL buf_page
    RET C
    LD B,H
    LD C,L
    IN A,(0x8D)
    LD H,A
    IN A,(0x8C)
    LD L,A
    PUSH HL
    LD A,C
    OUT (0x8C),A
    LD A,B
    OUT (0x8D),A
    LD HL,0x6000
    ADD HL,DE
    LD C,(HL)
    POP HL
    LD A,L
    OUT (0x8C),A
    LD A,H
    OUT (0x8D),A
    LD A,C
    CP 95
    JR NZ,symbol32_not_underscore
    LD A,1
    OR A
    RET
symbol32_not_underscore:
    XOR A
    RET
