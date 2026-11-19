; A lexical declared in a compound condition lives through its branches,
; but not after the whole statement. Reuse the existing ENTER/LEAVE owner
; handling, including exception/last/next cleanup.
semantic32_scoped_if:
    CALL semantic32_if
    JR warning41_wrap_condition
semantic32_scoped_unless:
    CALL semantic32_unless
    JR warning41_wrap_condition
semantic32_scoped_while:
    CALL semantic32_while
    JR warning41_wrap_condition
semantic32_scoped_until:
    CALL semantic32_until
warning41_wrap_condition:
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_BLOCK_BODY
    LD BC,28
    LDIR
    LD HL,1
    CALL semantic32_rhs
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_BLOCK_SCOPE
    LD BC,4
    LDIR
    ; scope_enter is an empty production and has no source location.
    ; Attribute its synthetic ENTER to the compound statement keyword.
    CALL semantic32_first_location
    RET C
    LD HL,3
    LD (CC32_BLOCK_CLOSE),HL
    JP semantic32_block_loaded

; Hash-slice deletion keeps the ordinary slice's scalar/list context and
; deletes each key once in source order. Other slice kinds remain checked.
semantic32_delete_slice:
    LD A,(CC32_COLLECTION_KIND)
    CP 75
    JP NZ,lexer32_unsupported
    INC HL
    INC HL
    INC HL
    SET 1,(HL)
    XOR A
    RET
