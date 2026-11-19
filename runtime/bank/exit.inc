; STATUS_CURRENT follows the pinned Unix Perl: -1 is preserved, otherwise
; assignment/exit keep the low 16 bits. Only the final device status is u8.
; Shared across execution/destructor frames, never a borrowed SV identity.
V32_STATUS EQU 28
ST59_STATUS EQU 0xEEF8
MM_E_EXIT EQU 62
status59_init:
    PUSH HL
    LD HL,0
    LD (ST59_STATUS),HL
    LD (ST59_STATUS+2),HL
    POP HL
    RET
status59_new:
    CALL sv32_new
    RET C
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_STATUS
    POP HL
    XOR A
    RET
status59_resolve:
    LD A,(L32_MODE)
    OR A
    JR Z,status59_read
    LD HL,(L32_CURRENT)
    LD DE,(L32_CURRENT+2)
    XOR A
    RET
status59_read:
    LD HL,L32_CURRENT
    LD DE,PS37_ALIAS
    LD BC,4
    LDIR
    CALL status59_number
    CALL n39_make
    RET C
    JP pos37_read_cache
status59_number:
    LD HL,ST59_STATUS
    LD DE,N39_R
    LD BC,4
    LDIR
    LD A,(ST59_STATUS+3)
    ADD A,A
    SBC A,A
    LD B,4
status59_sign:
    LD (DE),A
    INC DE
    DJNZ status59_sign
    XOR A
    LD (N39_R+8),A
    RET
status59_write:
    LD HL,(V32_SOURCE_ID)
    LD DE,(V32_SOURCE_ID+2)
    CALL n39_integer
    RET C
status59_store:
    LD HL,(N39_R)
    LD (ST59_STATUS),HL
    LD A,H
    AND L
    LD HL,(N39_R+2)
    AND H
    AND L
    CP 255
    LD HL,0
    JR NZ,status59_high
    DEC HL
status59_high:
    LD (ST59_STATUS+2),HL
    XOR A
    RET
status59_local:
    CALL status59_number
    CALL n39_make
    RET C
    LD (LC41_SAVED),HL
    LD (LC41_SAVED+2),DE
    LD (LC40_HINTS),HL
    LD (LC40_HINTS+2),DE
    LD A,135
    LD (LC32_KIND),A
    XOR A
    RET
status59_restore:
    LD HL,(VC_ITEM+24)
    LD DE,(VC_ITEM+26)
    LD (LC41_SAVED),HL
    LD (LC41_SAVED+2),DE
    CALL n39_load
    RET C
    CALL status59_store
    JP io58_flush_restore_row
semantic32_59_exit:
    LD A,166
    LD HL,1
    JP semantic42_random_arg
semantic32_59_exit_call:
    LD A,166
    LD HL,2
    JP semantic59_unary_call
semantic32_59_exit_empty:
    LD A,166
    JP semantic42_random_empty
exit59_run:
    LD A,(X32_OP+16)
    OR A
    JR Z,exit59_zero
    CALL warning41_numeric_pair
    RET C
    OR A
    RET NZ
    CALL run32_pop_left
    RET C
    CALL n39_integer
    RET C
    CALL status59_store
    JR exit59_request
exit59_zero:
    CALL status59_init
exit59_request:
    LD A,MM_E_EXIT
    SCF
    RET

; Parse alarm as a builtin even in a disabled platform branch. Signal
; scheduling/delivery is not implemented; OP 167 explicitly refuses execution.
semantic32_59_alarm:
    LD A,167
    LD HL,1
    JP semantic42_random_arg
semantic32_59_alarm_call:
    LD A,167
    LD HL,2
    JP semantic59_unary_call
semantic32_59_alarm_empty:
    LD A,167
    JP semantic42_random_empty

; Builtin unary arity differs from user ($) prototypes: an extra pair of
; parentheses does not hide a comma list. Explicit scalar() does.
semantic59_unary_call:
    LD (CC32_COLLECTION_KIND),A
    CALL semantic32_rhs
    RET C
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    LD A,(HL)
    CP 54
    JR NZ,semantic59_unary_ready
    LD DE,8
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR Z,semantic59_unary_ready
    CALL op32_view
    RET C
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,semantic32_syntax
semantic59_unary_ready:
    XOR A
    CALL context32_sem
    RET C
    LD A,(CC32_COLLECTION_KIND)
    CALL semantic32_setup
    LD HL,1
    LD (CC32_NODE+16),HL
    JP semantic32_append
