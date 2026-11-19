CC36_REGEX_MODE EQU 0xC58A
CC36_REGEX_FLAGS EQU 0xC58B
CC36_REGEX_OP EQU 0xC590
semantic32_regex_match_literal:
    LD A,1
    JR semantic32_regex_literal
semantic32_regex_qr:
    XOR A
semantic32_regex_literal:
    LD (CC36_REGEX_MODE),A
    CALL semantic32_quoted
    RET C
    LD HL,2
    CALL compile32_rhs
    RET C
    LD A,(CC32_FRAME+4)
    LD (CC36_REGEX_FLAGS),A
    CALL semantic36_static_pattern
    RET C
    LD A,132
    CALL semantic32_setup
    LD A,(CC36_REGEX_MODE)
    XOR 1
    LD (CC32_NODE+2),A
    LD A,(CC36_REGEX_FLAGS)
    AND 15
    LD (CC32_NODE+16),A
    CALL semantic32_append
    RET C
    LD A,(CC36_REGEX_MODE)
    OR A
    RET Z
    CALL symbol32_default
    RET C
    LD A,133
    CALL semantic32_setup
    LD A,(CC36_REGEX_FLAGS)
    AND 48
    SRL A
    OR 5
    LD (CC32_NODE+2),A
    LD HL,CC32_SYMBOL_BINDING
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    JP semantic32_append
semantic32_regex_bind:
    XOR A
    JR semantic32_regex_binary
semantic32_regex_notbind:
    LD A,2
semantic32_regex_binary:
    LD (CC36_REGEX_MODE),A
    LD HL,2
    CALL semantic32_rhs
    RET C
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    LD A,(HL)
    CP 139
    JP Z,semantic37_bind_translate
    CP 137
    JP Z,semantic37_bind_substitute
    CP 133
    JR NZ,semantic32_regex_binary_build
    INC HL
    INC HL
    BIT 0,(HL)
    JR Z,semantic32_regex_binary_build
    ; Bind the regex operator to the supplied left operand. It no longer
    ; evaluates an implicit $_; this node only forwards its compiled value.
    LD B,(HL)
    LD (HL),0
    DEC HL
    DEC HL
    LD (HL),134
    LD A,B
    AND 24
    LD B,A
    LD A,(CC36_REGEX_MODE)
    OR B
    OR 4
    LD (CC36_REGEX_MODE),A
semantic32_regex_binary_build:
    CALL semantic32_first
    RET C
    LD A,6
    CALL context32_sem
    RET C
    LD A,133
    CALL semantic32_binary
    RET C
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    INC HL
    INC HL
    LD A,(CC36_REGEX_MODE)
    LD (HL),A
    XOR A
    RET

semantic36_static_pattern:
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    LD (CC36_REGEX_OP),HL
    LD (CC36_REGEX_OP+2),DE
    CALL op32_view
    RET C
    LD A,(HL)
    CP 1
    JR Z,semantic36_static_const
    XOR A
    RET
semantic36_static_const:
    LD DE,16
    ADD HL,DE
    CALL named32_read_id
    LD A,(CC36_REGEX_FLAGS)
    AND 15
    CALL regex36_new
    RET C
    LD (U32_VALUE),HL
    LD (U32_VALUE+2),DE
    PUSH DE
    PUSH HL
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_adopt_constant
    JR C,semantic36_static_failed
    POP HL
    POP DE
    PUSH DE
    PUSH HL
    LD HL,(CC36_REGEX_OP)
    LD DE,(CC36_REGEX_OP+2)
    CALL op32_view
    LD DE,16
    ADD HL,DE
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    XOR A
    RET
semantic36_static_failed:
    POP HL
    POP DE
    PUSH AF
    CALL sv32_release
    POP AF
    RET

semantic32_pos:
    LD HL,1
    JR semantic37_pos_rhs
semantic32_pos_call:
    LD HL,2
semantic37_pos_rhs:
    CALL semantic32_rhs
    RET C
    LD A,6
    CALL context32_sem
    RET C
    JR semantic37_pos_build
semantic32_pos_default:
    CALL semantic32_default
    RET C
semantic37_pos_build:
    LD A,6
    CALL context32_sem
    RET C
    LD A,135
    JP semantic32_reference_append

; Interpolated arrays use the ordinary list-context array OP and JOIN.
; The separator is the normal special scalar $", resolved at runtime.
CC37_ARRAY_QUOTE EQU 0xC594
semantic32_59_quote_array_value:
    CALL semantic32_first
    RET C
    JR semantic59_quote_join
semantic32_quote_array:
    LD A,50
    LD B,2
    CALL semantic32_collection
    RET C
semantic59_quote_join:
    LD A,3
    CALL context32_sem
    RET C
    LD HL,CC32_SEM
    LD DE,CC37_ARRAY_QUOTE
    LD BC,32
    LDIR
    LD A,34
    CALL symbol32_literal_global
    RET C
    LD A,4
    CALL semantic32_setup
    LD HL,CC32_SYMBOL_BINDING
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    CALL semantic32_leaf
    RET C
    LD HL,CC37_ARRAY_QUOTE
    LD DE,CC32_RIGHT
    LD BC,32
    LDIR
    CALL semantic32_combine
    RET C
    CALL semantic32_prepend_mark
    RET C
    LD A,91
    JP semantic32_reference_append
