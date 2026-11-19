; File predicates inspect the virtual filesystem through its Z80 routines.
; A missing path returns undef and errno, while a type mismatch is false.
lexer59_filetest:
    CALL lexer32_ahead
    LD HL,lexer59_tests
    LD B,4
lexer59_test_scan:
    CP (HL)
    JR Z,lexer59_test_found
    INC HL
    INC HL
    DJNZ lexer59_test_scan
    XOR A
    RET
lexer59_test_found:
    INC HL
    LD A,(HL)
    PUSH AF
    LD L,A
    LD H,0
    CALL parser32_token_position
    POP BC
    RET C
    OR A
    RET Z
    PUSH BC
    CALL source32_take
    CALL source32_take
    POP AF
    CALL lexer32_emit
    RET C
    LD A,1
    OR A
    RET
lexer59_tests:
    DB 101,TOK_FEXISTS,102,TOK_FREGULAR,100,TOK_FDIRECTORY,115,TOK_FSIZE
semantic32_59_fexists:
    LD A,101
    JR semantic59_filetest
semantic32_59_fregular:
    LD A,102
    JR semantic59_filetest
semantic32_59_fdirectory:
    LD A,100
    JR semantic59_filetest
semantic32_59_fsize:
    LD A,115
semantic59_filetest:
    PUSH AF
    CALL semantic32_second
    POP BC
    RET C
    PUSH BC
    XOR A
    CALL context32_sem
    POP BC
    RET C
    PUSH BC
    LD A,154
    CALL semantic32_setup
    POP BC
    LD A,B
    LD (CC32_NODE+2),A
    JP semantic32_append

run59_filetest:
    ; The outer I/O gate preserves windows 6 and D for the execution engine.
    CALL run32_pop_left
    RET C
    CALL scalar32_string
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    CALL io46_range
    RET C
    CALL io46_contiguous
    RET C
    CALL file59_lookup
    PUSH AF
    PUSH DE
    PUSH HL
    CALL io46_release_buffer
    POP HL
    POP DE
    POP BC
    RET C
    PUSH BC
    POP AF
    JP C,file59_error
    LD A,(X32_OP+2)
    CP 115
    JR Z,file59_size
    CP 101
    LD A,1
    JP Z,run32_boolean
    LD A,(IO46_MODE)
    LD B,A
    LD A,(X32_OP+2)
    CP 100
    LD A,1
    JR NZ,file59_kind
    INC A
file59_kind:
    CP B
    LD A,0
    JR NZ,file59_boolean
    INC A
file59_boolean:
    JP run32_boolean
file59_size:
    CALL n39_from_u32
    CALL n39_make
    RET C
    JP run32_push_owned
file59_error:
    ; Allocation failures remain kernel errors; device/path errors set $!.
    LD B,A
    LD A,(IO46_SYSTEM)
    OR A
    LD A,B
    SCF
    RET NZ
    CALL io46_set_errno
    CALL sv32_new
    RET C
    JP run32_push_owned
file59_lookup:
    CALL mm_get5
    PUSH HL
    XOR A
    LD (IO46_SYSTEM),A
    CALL mm_page_alloc
    JR C,file59_no_page
    LD (IO46_PAGE),HL
    CALL mm_map5
    CALL fs45_mount
    JR C,file59_lookup_done
    LD HL,(IO46_POINTER)
    LD BC,(IO46_COUNT)
    CALL fs45_lookup
    JR C,file59_lookup_done
    LD A,(F45_NODE)
    LD (IO46_MODE),A
    LD HL,(F45_NODE+16)
    LD DE,(F45_NODE+18)
    OR A
file59_lookup_done:
    PUSH AF
    PUSH BC
    PUSH DE
    PUSH HL
    LD HL,(IO46_PAGE)
    CALL mm_page_free
    POP HL
    POP DE
    POP BC
    POP AF
    JR file59_restore
file59_no_page:
    PUSH AF
    LD A,1
    LD (IO46_SYSTEM),A
    POP AF
file59_restore:
    EX AF,AF'
    EXX
    POP HL
    CALL mm_map5
    EXX
    EX AF,AF'
    RET
