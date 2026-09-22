; Same expression/list fragment contract as PRINT. Arguments run first.
m6_action_warn:
    LD A,OP_WARN
    JP m6_action_diagnostic
m6_action_die:
    LD A,OP_DIE
m6_action_diagnostic:
    LD (NODE_KIND),A
    CALL m3_action_second
    CALL m3_token_line
    LD HL,(SEM_COUNT)
    LD (NODE_OPERAND),HL
    XOR A
    LD (NODE_FLAGS),A
    JP m3_statement_node
