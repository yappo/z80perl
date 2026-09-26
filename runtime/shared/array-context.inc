m14_context:
    LD A,B
    OR A
    LD A,0
    JP Z,m15_context
    LD A,3
    JP m15_context
