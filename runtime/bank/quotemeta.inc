; pp.c pp_quotemeta. The shared string traversal supplies one codepoint;
; this stage inserts a backslash, then emits the original character.
quotemeta59_piece:
    LD A,(U51_FLAGS)
    OR A
    JR NZ,quotemeta59_unicode
    LD A,(U50_VALUE)
    CP 95
    JP Z,upper59_unmapped
    CP 48
    JR C,quotemeta59_escape
    CP 58
    JP C,upper59_unmapped
    CP 65
    JR C,quotemeta59_escape
    CP 91
    JP C,upper59_unmapped
    CP 97
    JR C,quotemeta59_escape
    CP 123
    JP C,upper59_unmapped
    JR quotemeta59_escape
quotemeta59_unicode:
    LD HL,U50_VALUE+4
    LD B,4
    XOR A
quotemeta59_high:
    OR (HL)
    INC HL
    DJNZ quotemeta59_high
    JP NZ,upper59_unmapped
    LD HL,U50_VALUE
    LD DE,U50_PROP_VALUE
    LD BC,4
    LDIR
    LD HL,U51_QUOTEMETA_PAGE
    LD (U50_PROP_PAGE),HL
    LD HL,U51_QUOTEMETA_COUNT
    LD (U50_PROP_COUNT),HL
    CALL u50_property
    OR A
    JP Z,upper59_unmapped
quotemeta59_escape:
    LD A,92
    LD (U50_ENCODED),A
    LD A,1
    LD (U50_LENGTH),A
    CALL upper59_piece
    JP C,unicode51_transform_failed
    JP upper59_unmapped
