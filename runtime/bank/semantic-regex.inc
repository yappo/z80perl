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
    LD A,5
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
    CP 133
    JR NZ,semantic32_regex_binary_build
    INC HL
    INC HL
    BIT 0,(HL)
    JR Z,semantic32_regex_binary_build
    ; Bind the regex operator to the supplied left operand. It no longer
    ; evaluates an implicit $_; this node only forwards its compiled value.
    LD (HL),0
    DEC HL
    DEC HL
    LD (HL),134
    LD A,(CC36_REGEX_MODE)
    OR 4
    LD (CC36_REGEX_MODE),A
semantic32_regex_binary_build:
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
