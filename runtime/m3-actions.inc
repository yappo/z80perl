INCLUDE "shared/expression-actions.inc"
m3_statement_chain:
    LD HL,(LAST_PRINT)
    LD A,H
    OR L
    JP Z,m3_statement_first
    LD DE,(SEM_FIRST)
    CALL m2_link_next
    LD HL,(LAST_ROOT)
    LD DE,(NEW_NODE)
    CALL m2_link_sibling
    JP m3_statement_finish
m3_statement_first:
    LD HL,(SEM_FIRST)
    LD (IMAGE_ENTRY),HL
    LD HL,(NEW_NODE)
    LD (ROOT_PRINT),HL
m3_statement_finish:
    LD HL,(NEW_NODE)
    LD (LAST_PRINT),HL
    LD (LAST_ROOT),HL
    ; Runtime diagnostics use statement start, while tokens keep exact positions.
    LD HL,(SEM_FIRST)
m3_statement_lines:
    CALL resolve_op
    PUSH HL
    LD DE,12
    ADD HL,DE
    LD DE,(SEM_LINE)
    LD (HL),E
    INC HL
    LD (HL),D
    POP HL
    LD DE,4
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    LD A,H
    OR L
    JP NZ,m3_statement_lines
    RET
