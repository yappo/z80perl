; Sigils participate in the interned name identity. Element syntax names an AV.
m14_array_token:
    LD A,1
    LD (NAME_SIGIL),A
    LD A,TOK_AVAR
    LD (ARRAY_TOKEN),A
    JP m3_variable_token
m14_scalar_token:
    LD A,TOK_VAR
    LD (ARRAY_TOKEN),A
    LD HL,(LEX_PTR)
    INC HL
    LD A,(HL)
    CP 35
    JP NZ,m3_variable_token
    CALL m2_take
    LD A,1
    LD (NAME_SIGIL),A
    LD A,TOK_LASTVAR
    LD (ARRAY_TOKEN),A
    JP m3_variable_token
