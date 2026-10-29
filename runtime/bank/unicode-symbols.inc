; Parsed identifiers already contain canonical UTF-8 bytes. A runtime name
; supplied as Latin-1 must designate the same symbol. ASCII stays borrowed.
; The runtime variant (mode bit 7) returns an owned PV, so a temporary input
; can be released after name normalization without invalidating its result.
NS51_CONVERTED EQU 0xEAD0
NS51_MODE EQU 0xEAD4
NS51_INPUT EQU 0xEAD8

unicode51_symbol_name:
    BIT 7,A
    JP Z,namespace51_name_inner
    LD (NS51_MODE),A
    LD (NS51_INPUT),HL
    LD (NS51_INPUT+2),DE
    LD BC,0
    LD (NS51_CONVERTED),BC
    LD (NS51_CONVERTED+2),BC
    CALL unicode51_flag
    RET C
    OR A
    JR NZ,unicode51_symbol_ready
    CALL unicode51_capture
    RET C
unicode51_symbol_scan:
    CALL unicode51_at_end
    JR NC,unicode51_symbol_ready
    CALL unicode51_take
    RET C
    BIT 7,A
    JR Z,unicode51_symbol_scan
    LD HL,(NS51_INPUT)
    LD DE,(NS51_INPUT+2)
    CALL unicode51_upgrade
    RET C
    LD (NS51_CONVERTED),HL
    LD (NS51_CONVERTED+2),DE
    JR unicode51_symbol_call
unicode51_symbol_ready:
    LD HL,(NS51_INPUT)
    LD DE,(NS51_INPUT+2)
unicode51_symbol_call:
    LD A,(NS51_MODE)
    CALL namespace51_name_inner
    PUSH AF
    PUSH DE
    PUSH HL
    LD HL,NS51_CONVERTED
    CALL sv32_clear_owner
    POP HL
    POP DE
    POP AF
    RET

; The package registry key contains a binary parent ID followed by the
; component's canonical UTF-8 bytes. Keep the original first spelling PV
; separately: ref() must preserve that name's original character attribute.
NS51_COMPONENT EQU 0xEB20
NS51_COMPONENT_RANGE EQU 0xEB24
unicode51_stash_component:
    LD HL,PK32_RANGE
    LD DE,NS51_COMPONENT_RANGE
    LD BC,4
    LDIR
    LD HL,(PK32_RANGE+4)
    LD DE,(PK32_START)
    ADD HL,DE
    LD (NS51_COMPONENT_RANGE+4),HL
    LD HL,(PK32_RANGE+6)
    LD DE,(PK32_START+2)
    ADC HL,DE
    LD (NS51_COMPONENT_RANGE+6),HL
    LD HL,PK32_LENGTH
    LD DE,NS51_COMPONENT_RANGE+8
    LD BC,4
    LDIR
    LD A,(PK51_UTF8)
    OR A
    RET NZ
    LD A,(PK51_HIGH)
    OR A
    RET Z
    LD HL,PK32_START
    LD DE,P32_OFFSET
    LD BC,4
    LDIR
    LD HL,PK32_LENGTH
    LD DE,P32_COUNT
    LD BC,4
    LDIR
    LD HL,(PK32_RAW)
    LD DE,(PK32_RAW+2)
    CALL pv32_slice
    RET C
    LD (NS51_COMPONENT),HL
    LD (NS51_COMPONENT+2),DE
    CALL unicode51_upgrade
    RET C
    PUSH DE
    PUSH HL
    LD HL,NS51_COMPONENT
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (NS51_COMPONENT),HL
    LD (NS51_COMPONENT+2),DE
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,NS51_COMPONENT_RANGE
    LD BC,12
    LDIR
    XOR A
    RET
