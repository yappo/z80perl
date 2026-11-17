; pad.c:S_pad_check_dup: lexical names are checked in the current pad.
; Our aliases additionally detect a visible alias of the same package name
; in an enclosing scope. No scan is needed when WARN_SHADOW is disabled.
CC56_SHADOW_KIND EQU 0xCA18
CC56_SHADOW_PENDING EQU 0xCA19
warning56_shadow:
    LD A,124
    LD B,0
    CALL warning41_compile_enabled
    RET C
    OR A
    RET Z
    LD (CC41_DIAG_MODE),A
    CALL symbol32_vector
    RET C
warning56_shadow_next:
    CALL symbol32_previous
    RET C
    OR A
    RET Z
    LD A,(B32_CACHE+12)
    BIT 0,A
    JR NZ,warning56_shadow_next
    LD A,(B32_CACHE+24)
    CP 1
    JR Z,warning56_shadow_visible
    CP 2
    JR NZ,warning56_shadow_next
warning56_shadow_visible:
    LD (CC56_SHADOW_PENDING),A
    LD HL,(B32_CACHE+8)
    LD DE,(CC32_FUNCTION)
    OR A
    SBC HL,DE
    JR NZ,warning56_shadow_next
    LD HL,(B32_CACHE+10)
    LD DE,(CC32_FUNCTION+2)
    OR A
    SBC HL,DE
    JR NZ,warning56_shadow_next
    LD A,(B32_CACHE+12)
    LD B,A
    LD A,(CC32_SYMBOL_SIGIL)
    XOR B
    AND 6
    JR NZ,warning56_shadow_next
    LD HL,(B32_CACHE)
    LD DE,(B32_CACHE+2)
    CALL buf_length
    RET C
    LD BC,(CC32_NAME_LENGTH)
    OR A
    SBC HL,BC
    JR NZ,warning56_shadow_next
    EX DE,HL
    LD BC,(CC32_NAME_LENGTH+2)
    OR A
    SBC HL,BC
    JR NZ,warning56_shadow_next
    LD HL,B32_CACHE
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,CC32_NAME_BUFFER
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,CC32_NAME_LENGTH
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL symbol32_zero_positions
    CALL buf_compare
    RET C
    OR A
    JP NZ,warning56_shadow_next
    XOR A
    LD (CC56_SHADOW_KIND),A
    LD A,(CC32_SYMBOL_SIGIL)
    LD B,A
    LD A,(B32_CACHE+12)
    AND B
    AND 16
    JR Z,warning56_shadow_scope
    LD HL,(B32_CACHE+28)
    LD DE,(NS32_OUR_TARGET)
    OR A
    SBC HL,DE
    JP NZ,warning56_shadow_next
    LD HL,(B32_CACHE+30)
    LD DE,(NS32_OUR_TARGET+2)
    OR A
    SBC HL,DE
    JP NZ,warning56_shadow_next
    LD A,1
    LD (CC56_SHADOW_KIND),A
warning56_shadow_scope:
    LD HL,(B32_CACHE+4)
    LD DE,(CC32_SCOPE)
    OR A
    SBC HL,DE
    JR NZ,warning56_shadow_outer
    LD HL,(B32_CACHE+6)
    LD DE,(CC32_SCOPE+2)
    OR A
    SBC HL,DE
    JR Z,warning56_shadow_emit
warning56_shadow_outer:
    LD A,(CC56_SHADOW_KIND)
    OR A
    JP Z,warning56_shadow_next
    INC A
    LD (CC56_SHADOW_KIND),A
warning56_shadow_emit:
    LD HL,CC32_SEM
    LD DE,CC41_SAVED_SEM
    LD BC,28
    LDIR
    LD HL,(CC32_SEM+16)
    LD DE,(CC32_SEM+18)
    LD A,(CC41_DIAG_MODE)
    CALL warning41_compile_begin
    RET C
    LD HL,warning56_shadow_my
    LD A,(CC32_SYMBOL_SIGIL)
    AND 16
    JR Z,warning56_shadow_prefix
    LD HL,warning56_shadow_our
warning56_shadow_prefix:
    CALL warning41_compile_text
    LD HL,(CC32_NAME_BUFFER)
    LD DE,(CC32_NAME_BUFFER+2)
    CALL scalar32_print_buffer
    RET C
    LD A,(CC56_SHADOW_KIND)
    OR A
    LD HL,warning56_shadow_redeclared
    JR NZ,warning56_shadow_tail
    LD HL,warning56_shadow_masks
    CALL warning41_compile_text
    LD A,(CC56_SHADOW_PENDING)
    CP 2
    LD HL,warning56_shadow_statement
    JR Z,warning56_shadow_tail
    LD HL,warning56_shadow_same_scope
warning56_shadow_tail:
    CALL warning41_compile_text
    LD HL,(CC41_DIAG_LOCATION)
    LD DE,(CC41_DIAG_LOCATION+2)
    CALL fold32_warning_location
    RET C
    ; The explanatory line is part of the same Perl warning message.
    LD A,(CC56_SHADOW_KIND)
    CP 2
    JR NZ,warning56_shadow_finish
    LD HL,warning56_shadow_hint
    CALL warning41_compile_text
warning56_shadow_finish:
    CALL warning41_compile_finish
    RET C
    LD HL,CC41_SAVED_SEM
    LD DE,CC32_SEM
    LD BC,28
    LDIR
    XOR A
    RET
warning56_shadow_my:
    DB 34,"my",34," variable ",0
warning56_shadow_our:
    DB 34,"our",34," variable ",0
warning56_shadow_masks:
    DB " masks earlier declaration in same ",0
warning56_shadow_same_scope:
    DB "scope",0
warning56_shadow_statement:
    DB "statement",0
warning56_shadow_redeclared:
    DB " redeclared",0
warning56_shadow_hint:
    DB 9,"(Did you mean ",34,"local",34," instead of ",34,"our",34,"?)",10,0
