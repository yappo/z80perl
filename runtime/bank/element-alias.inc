; Deferred AV/HV element aliases own their container, not a transient slot
; address. Hash aliases also own a frozen key buffer. Array aliases store an
; unsigned magnitude and a negative-index flag; subtraction uses the current
; u32 length, not a truncated language IV. Reads never materialize a hole.
; array(DE:HL AV, L32_INDEX:u32, L32_NEGATIVE:0/1) -> owned alias.
; hash(DE:HL HV, H32_KEY) -> owned alias.
; resolve(DE:HL value, A=0 read/1 write/2 raw read/5 prepare lvalue)
; -> borrowed resolved SV ID. Preparing an element materializes missing slots
; but does not write the final scalar: a readonly RV may still be dereferenced.
; Actual assignment/vivification uses mode 1 and checks its destination.
; Successful resolve also leaves L32_VIEW pointing at its last validated SV.
; That borrowed view expires on the next window-A mapping or destruction.
; resolve follows deferred elements without CPU recursion. A language value
; copy must resolve aliases before copying their scalar payload.
V32_ALIAS EQU 5
V32_HALIAS EQU 7
L32_CONTAINER EQU 0xE380
L32_INDEX EQU 0xE384
L32_NEGATIVE EQU 0xE388
L32_KEY EQU 0xE38C
L32_TAG EQU 0xE390
L32_ERRNO EQU 0xE391
L32_MODE EQU 0xE392
L32_CURRENT EQU 0xE394
L32_VIEW EQU 0xE398

alias32_array:
    LD (L32_CONTAINER),HL
    LD (L32_CONTAINER+2),DE
    CALL av32_load
    RET C
    LD A,V32_ALIAS
    JR alias32_new
alias32_hash:
    LD (L32_CONTAINER),HL
    LD (L32_CONTAINER+2),DE
    CALL hv32_load
    RET C
    LD HL,H32_KEY
    LD DE,L32_KEY
    LD BC,4
    LDIR
    LD HL,(L32_KEY)
    LD DE,(L32_KEY+2)
    CALL buf_retain
    RET C
    LD A,V32_HALIAS
alias32_new:
    LD (L32_TAG),A
    LD HL,(L32_CONTAINER)
    LD DE,(L32_CONTAINER+2)
    CALL sv32_retain
    JR C,alias32_key_rollback
    CALL sv32_new
    JR C,alias32_container_rollback
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD A,(L32_TAG)
    LD (HL),A
    CP V32_ALIAS
    JR NZ,alias32_fields
    INC HL
    LD A,(L32_NEGATIVE)
    AND 1
    LD (HL),A
    DEC HL
alias32_fields:
    LD DE,8
    ADD HL,DE
    EX DE,HL
    LD HL,L32_CONTAINER
    LD BC,4
    LDIR
    LD HL,L32_INDEX
    LD A,(L32_TAG)
    CP V32_ALIAS
    JR Z,alias32_index_field
    LD HL,L32_KEY
alias32_index_field:
    LD BC,4
    LDIR
    POP HL
    POP DE
    XOR A
    RET
alias32_container_rollback:
    LD (L32_ERRNO),A
    LD HL,(L32_CONTAINER)
    LD DE,(L32_CONTAINER+2)
    CALL sv32_release
    LD A,(L32_ERRNO)
alias32_key_rollback:
    LD (L32_ERRNO),A
    LD A,(L32_TAG)
    CP V32_HALIAS
    JR NZ,alias32_failed
    LD HL,(L32_KEY)
    LD DE,(L32_KEY+2)
    CALL buf_release
alias32_failed:
    LD A,(L32_ERRNO)
    SCF
    RET

alias32_resolve:
    LD (L32_MODE),A
alias32_resolve_next:
    LD (L32_CURRENT),HL
    LD (L32_CURRENT+2),DE
    CALL sv32_view
    RET C
    LD (L32_VIEW),HL
    LD A,(L32_MODE)
    BIT 2,A
    JR NZ,alias32_readable
    AND 1
    JR Z,alias32_readable
    INC HL
    BIT 7,(HL)
    DEC HL
    JP NZ,sv32_assign_readonly
alias32_readable:
    LD A,(HL)
    CP V32_DBARG
    JP Z,weak42_resolve
    CP V32_HELEM
    JP Z,hints40_element_resolve
    CP V32_RS
    JP Z,io47_rs_resolve
    CP V32_LINE
    JP Z,io47_line_resolve
    CP V32_ERRSTATE
    JP Z,errno42_resolve
    CP V32_WARNING
    JP Z,warning41_resolve
    CP V32_HINT
    JP Z,hints40_resolve
    CP V32_ALAST
    JP Z,alast42_resolve
    CP V32_POS
    JP Z,pos37_resolve
    CP V32_CAPTURE
    JP Z,regex36_capture_read
    CP V32_SUBSTR
    JR Z,alias32_resolve_substr
    CP V32_ALIAS
    JR Z,alias32_resolve_array
    CP V32_HALIAS
    JP Z,alias32_resolve_hash
    LD HL,(L32_CURRENT)
    LD DE,(L32_CURRENT+2)
    XOR A
    RET
alias32_resolve_substr:
    LD HL,(L32_CURRENT)
    LD DE,(L32_CURRENT+2)
    LD A,(L32_MODE)
    OR A
    JR Z,alias32_read_substr
    XOR A
    RET
alias32_read_substr:
    CALL substr32_read
    RET C
    XOR A
    JP alias32_resolve
alias32_resolve_array:
    INC HL
    LD A,(HL)
    AND 1
    LD (L32_NEGATIVE),A
    LD DE,7
    ADD HL,DE
    LD DE,L32_CONTAINER
    LD BC,8
    LDIR
    LD A,(L32_NEGATIVE)
    OR A
    JR Z,alias32_positive
    LD HL,(L32_CONTAINER)
    LD DE,(L32_CONTAINER+2)
    CALL av32_length
    RET C
    LD BC,(L32_INDEX)
    OR A
    SBC HL,BC
    LD (L32_INDEX),HL
    EX DE,HL
    LD BC,(L32_INDEX+2)
    SBC HL,BC
    LD (L32_INDEX+2),HL
    JR NC,alias32_positive
    LD A,(L32_MODE)
    AND 1
    JP Z,alias32_read_absent
    JP mm_range
alias32_read_absent:
    LD HL,0
    LD DE,0
    JP alias32_resolve_next
alias32_positive:
    LD HL,L32_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(L32_CONTAINER)
    LD DE,(L32_CONTAINER+2)
    LD A,(L32_MODE)
    AND 1
    JR NZ,alias32_array_write
    CALL av32_get
    JR alias32_resolved
alias32_array_write:
    CALL av32_ensure
    JR alias32_resolved
alias32_resolve_hash:
    LD DE,8
    ADD HL,DE
    LD DE,L32_CONTAINER
    LD BC,4
    LDIR
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(L32_CONTAINER)
    LD DE,(L32_CONTAINER+2)
    LD A,(L32_MODE)
    AND 1
    JR NZ,alias32_hash_write
    CALL hv32_get
    JR alias32_resolved
alias32_hash_write:
    CALL hv32_ensure
alias32_resolved:
    RET C
    JP alias32_resolve_next

sv32_release_halias:
    LD DE,8
    ADD HL,DE
    LD C,(HL)
    LD (HL),0
    INC HL
    LD B,(HL)
    LD (HL),0
    INC HL
    LD E,(HL)
    LD (HL),0
    INC HL
    LD D,(HL)
    LD (HL),0
    INC HL
    PUSH DE
    PUSH BC
    LD C,(HL)
    LD (HL),0
    INC HL
    LD B,(HL)
    LD (HL),0
    INC HL
    LD E,(HL)
    LD (HL),0
    INC HL
    LD D,(HL)
    LD (HL),0
    LD H,B
    LD L,C
    CALL buf_release
    POP HL
    POP DE
    RET C
    JP sv32_release
