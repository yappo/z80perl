; Compiler diagnostics are emitted as a detached CONST/WARN (or DIE)
; fragment, run by the existing compile-time request loop. This permits
; ordinary Perl hooks without a recursive machine loop on the Z80 stack.
CC41_DIAG_MODE EQU 0xC5F0
CC41_DIAG_TAIL EQU 0xC5F4
CC41_DIAG_LOCATION EQU 0xC5F8
CC41_DIAG_VALUE EQU 0xC5FC
; A=category bit, B=default-on when the mask is STD (ckWARN_d).
warning41_compile_enabled:
    LD (WC41_BIT),A
    LD A,B
    LD (WC41_POLICY),A
    LD HL,(CC41_WARNING)
    LD DE,(CC41_WARNING+2)
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,warning41_enabled_mask
    LD A,B
    OR A
    RET NZ
    JP warning41_default
; A=enabled mode, DE:HL=source location. Zero skips without allocation.
warning41_compile_begin:
    LD (CC41_DIAG_LOCATION),HL
    LD (CC41_DIAG_LOCATION+2),DE
    LD (CC41_DIAG_MODE),A
    OR A
    RET Z
    CALL exception32_begin_message
    RET C
    XOR A
    LD (S32_PORT),A
    LD A,1
    OR A
    RET
warning41_compile_finish:
    CALL exception32_end_message
    RET C
    LD HL,EX32_VALUE
    LD DE,U32_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_adopt_constant
    RET C
    LD (CC41_DIAG_VALUE),HL
    LD (CC41_DIAG_VALUE+2),DE
    LD HL,0
    LD (EX32_VALUE),HL
    LD (EX32_VALUE+2),HL
    CALL semantic32_clear
    LD HL,CC41_DIAG_LOCATION
    LD DE,CC32_SEM+16
    LD BC,4
    LDIR
    LD A,1
    CALL semantic32_setup
    LD HL,CC41_DIAG_VALUE
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    CALL semantic32_leaf
    RET C
    LD A,(CC41_DIAG_MODE)
    ADD A,24
    CALL semantic32_setup
    LD HL,1
    LD (CC32_NODE+16),HL
    CALL semantic32_append
    RET C
    LD HL,(CC32_REQUEST)
    LD DE,(CC32_REQUEST+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,warning41_compile_first
    LD HL,CC32_SEM
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC41_DIAG_TAIL)
    LD DE,(CC41_DIAG_TAIL+2)
    LD A,4
    CALL semantic32_edge
    RET C
    JR warning41_compile_tail
warning41_compile_first:
    LD HL,CC32_SEM
    LD DE,CC32_REQUEST
    LD BC,4
    LDIR
warning41_compile_tail:
    LD HL,CC32_SEM+4
    LD DE,CC41_DIAG_TAIL
    LD BC,4
    LDIR
    LD A,3
    LD (CC32_PHASE_EVENT),A
    XOR A
    RET

warning41_is_compile_fragment:
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL exec32_mapping
    PUSH HL
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    CALL compile32_view
    LD A,(CC32_PHASE_EVENT)
    POP HL
    PUSH AF
    CALL exec32_map
    POP AF
    CP 3
    LD A,0
    RET NZ
    INC A
    OR A
    RET

; The eval environment marks unavailable outer pads; warn only when a name
; is actually resolved, once per binding in this generated compilation unit.
; C9A0..C9BB is compiler-only temporary semantic storage.
CC41_SAVED_SEM EQU 0xC9A0
warning41_unavailable:
    LD A,(B32_CACHE+12)
    AND 32
    RET Z
    LD A,2
    LD B,0
    CALL warning41_compile_enabled
    RET C
    OR A
    RET Z
    LD HL,(CC32_SEM+16)
    LD DE,(CC32_SEM+18)
    CALL warning41_compile_begin
    RET C
    LD HL,CC32_SEM
    LD DE,CC41_SAVED_SEM
    LD BC,28
    LDIR
    LD HL,(CC32_SYMBOL_BINDING)
    LD DE,(CC32_SYMBOL_BINDING+2)
    CALL binding32_read
    RET C
    LD HL,warning41_unavailable_text
    CALL warning41_compile_text
    LD HL,(B32_CACHE)
    LD DE,(B32_CACHE+2)
    CALL scalar32_print_buffer
    RET C
    LD HL,warning41_unavailable_tail
    CALL warning41_compile_text
    LD HL,(CC41_DIAG_LOCATION)
    LD DE,(CC41_DIAG_LOCATION+2)
    CALL fold32_warning_location
    RET C
    CALL warning41_compile_finish
    RET C
    LD HL,CC41_SAVED_SEM
    LD DE,CC32_SEM
    LD BC,28
    LDIR
    LD HL,(CC32_SYMBOL_BINDING)
    LD DE,(CC32_SYMBOL_BINDING+2)
    CALL binding32_view
    RET C
    LD DE,12
    ADD HL,DE
    RES 5,(HL)
    LD HL,(CC32_SYMBOL_BINDING)
    LD DE,(CC32_SYMBOL_BINDING+2)
    JP binding32_read
warning41_unavailable_text:
    DB 'Variable "',0
warning41_unavailable_tail:
    DB '" is not available',0
warning41_compile_text:
    LD A,(HL)
    OR A
    RET Z
    CALL exception32_emit_byte
    INC HL
    JR warning41_compile_text
