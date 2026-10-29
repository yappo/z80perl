; HL=path bytes, BC=length (1..4096). Result CUR is inode; on final ENOENT,
; PARENT, NAME/NLEN identify the creation point. Paths are never host paths.
fs45_lookup:
    LD (F45_PATH),HL
    LD (F45_PLEN),BC
    LD A,B
    OR C
    JP Z,fs45_enoent
    LD A,B
    CP 16
    JP C,fs45_path_size_ok
    JP NZ,fs45_enametoolong
    LD A,C
    OR A
    JP NZ,fs45_enametoolong
fs45_path_size_ok:
    ; Reject an embedded NUL before resolving a prefix or changing the medium.
    PUSH HL
    PUSH BC
fs45_path_check:
    LD A,(HL)
    OR A
    JP Z,fs45_path_nul
    INC HL
    DEC BC
    LD A,B
    OR C
    JR NZ,fs45_path_check
    POP BC
    POP HL
    LD HL,1
    LD (F45_CUR),HL
    LD HL,0
    LD (F45_CUR+2),HL
fs45_path_component:
    CALL fs45_readnode
    RET C
    LD A,(F45_NODE)
    CP 2
    JP NZ,fs45_enotdir
    LD HL,(F45_PATH)
    LD BC,(F45_PLEN)
fs45_path_slashes:
    LD A,B
    OR C
    RET Z
    LD A,(HL)
    CP 47
    JR NZ,fs45_path_start
    INC HL
    DEC BC
    JR fs45_path_slashes
fs45_path_nul:
    POP BC
    POP HL
    JP fs45_einval
fs45_path_start:
    LD (F45_NAME),HL
    LD DE,0
fs45_path_scan:
    LD A,B
    OR C
    JR Z,fs45_path_scanned
    LD A,(HL)
    CP 47
    JR Z,fs45_path_scanned
    INC HL
    INC DE
    DEC BC
    JR fs45_path_scan
fs45_path_scanned:
    LD (F45_PATH),HL
    LD (F45_PLEN),BC
    LD (F45_NLEN),DE
    LD A,D
    OR A
    JP NZ,fs45_enametoolong
    LD HL,F45_CUR
    LD DE,F45_PARENT
    CALL fs45_copy4
    LD HL,(F45_NAME)
    LD BC,(F45_NLEN)
    LD A,C
    CP 1
    JR NZ,fs45_path_dotdot
    LD A,(HL)
    CP 46
    JR Z,fs45_path_found
fs45_path_dotdot:
    LD A,C
    CP 2
    JR NZ,fs45_path_children
    LD A,(HL)
    CP 46
    JR NZ,fs45_path_children
    INC HL
    LD A,(HL)
    CP 46
    JR NZ,fs45_path_children
    LD HL,F45_NODE+8
    LD DE,F45_CUR
    CALL fs45_copy4
    JR fs45_path_found
fs45_path_children:
    LD HL,F45_NODE+12
    LD DE,F45_CHILD
    CALL fs45_copy4
    CALL fs45_budget
fs45_path_next:
    LD HL,F45_CHILD
    CALL fs45_iszero
    JP Z,fs45_enoent
    LD HL,F45_LEFT
    CALL fs45_iszero
    JP Z,fs45_eio
    CALL fs45_decrement
    LD HL,F45_CHILD
    LD DE,F45_CUR
    CALL fs45_copy4
    CALL fs45_readnode
    RET C
    LD HL,F45_NODE+8
    LD DE,F45_PARENT
    CALL fs45_compare
    JP NZ,fs45_eio
    LD HL,(F45_NLEN)
    LD DE,(F45_NODE+24)
    OR A
    SBC HL,DE
    JR NZ,fs45_path_sibling
    LD HL,(F45_NAME)
    LD DE,F45_NODE+32
    LD A,(F45_NLEN)
    LD B,A
fs45_name_match:
    LD A,(DE)
    CP (HL)
    JR NZ,fs45_path_sibling
    INC DE
    INC HL
    DJNZ fs45_name_match
fs45_path_found:
    LD HL,(F45_PLEN)
    LD A,H
    OR L
    JP NZ,fs45_path_component
    JP fs45_readnode
fs45_path_sibling:
    LD HL,F45_NODE+4
    LD DE,F45_CHILD
    CALL fs45_copy4
    JR fs45_path_next
; Create regular file (A=1) or directory (A=2) after a final ENOENT.
fs45_create:
    LD (F45_KIND),A
    PUSH AF
    LD HL,(F45_PLEN)
    LD A,H
    OR L
    JR Z,fs45_create_parent
    LD A,(F45_KIND)
    CP 2
    JR NZ,fs45_create_missing_parent
    LD HL,(F45_PATH)
    LD BC,(F45_PLEN)
fs45_create_trailing_slash:
    LD A,(HL)
    CP 47
    JR NZ,fs45_create_missing_parent
    INC HL
    DEC BC
    LD A,B
    OR C
    JR NZ,fs45_create_trailing_slash
    LD (F45_PLEN),BC
    JR fs45_create_parent
fs45_create_missing_parent:
    POP AF
    JP fs45_enoent
fs45_create_parent:
    LD HL,F45_PARENT
    LD DE,F45_CUR
    CALL fs45_copy4
    CALL fs45_readnode
    JR C,fs45_create_parent_error
    POP AF
    CALL fs45_allocate
    RET C
    LD HL,F45_NODE+12
    LD DE,F45_TARGET
    CALL fs45_copy4
    LD HL,F45_DATA
    LD DE,F45_NODE
    LD BC,512
    LDIR
    LD HL,F45_TARGET
    LD DE,F45_NODE+4
    CALL fs45_copy4
    LD HL,F45_PARENT
    LD DE,F45_NODE+8
    CALL fs45_copy4
    LD HL,(F45_NLEN)
    LD (F45_NODE+24),HL
    LD HL,(F45_NAME)
    LD DE,F45_NODE+32
    LD BC,(F45_NLEN)
    LDIR
    LD HL,F45_NEW
    LD DE,F45_CUR
    CALL fs45_copy4
    CALL fs45_writenode
    RET C
    LD HL,F45_PARENT
    LD DE,F45_CUR
    CALL fs45_copy4
    CALL fs45_readnode
    RET C
    LD HL,F45_NEW
    LD DE,F45_NODE+12
    CALL fs45_copy4
    CALL fs45_writenode
    RET C
    LD HL,F45_NEW
    LD DE,F45_CUR
    CALL fs45_copy4
    JP fs45_readnode
fs45_create_parent_error:
    POP BC
    RET
; Validate an entire data chain before truncate changes anything.
fs45_validate_chain:
    LD HL,F45_NODE+12
    LD DE,F45_CHAIN
    CALL fs45_copy4
    CALL fs45_budget
fs45_validate_next:
    LD HL,F45_CHAIN
    CALL fs45_iszero
    RET Z
    CALL fs45_readdata
    RET C
    LD HL,F45_DATA+4
    LD DE,F45_CHAIN
    CALL fs45_copy4
    JR fs45_validate_next
fs45_truncate:
    CALL fs45_writable
    RET C
    CALL fs45_readsuper
    RET C
    CALL fs45_validate_chain
    RET C
    LD HL,F45_NODE+12
    LD DE,F45_CHAIN
    CALL fs45_copy4
    LD HL,F45_NODE+12
    CALL fs45_zero4
    LD HL,F45_NODE+16
    CALL fs45_zero4
    LD HL,F45_NODE+20
    LD B,4
fs45_generation:
    INC (HL)
    JR NZ,fs45_generation_done
    INC HL
    DJNZ fs45_generation
fs45_generation_done:
    CALL fs45_writenode
    RET C
    CALL fs45_budget
fs45_truncate_next:
    LD HL,F45_CHAIN
    CALL fs45_iszero
    RET Z
    CALL fs45_readdata
    RET C
    LD HL,F45_DATA+4
    LD DE,F45_TARGET
    CALL fs45_copy4
    LD HL,F45_ZERO
    LD DE,F45_DATA
    LD BC,512
    LDIR
    LD HL,F45_FREE
    LD DE,F45_DATA+4
    CALL fs45_copy4
    LD HL,F45_CHAIN
    CALL fs45_load4
    LD BC,F45_DATA
    CALL fs45_writeblock
    RET C
    LD HL,F45_CHAIN
    LD DE,F45_FREE
    CALL fs45_copy4
    CALL fs45_writesuper
    RET C
    LD HL,F45_TARGET
    LD DE,F45_CHAIN
    CALL fs45_copy4
    JR fs45_truncate_next
; IX=open description, A=read1|write2|create4|truncate8|append16.
; Reopening replaces this description; ownership/close belongs to the IO layer.
fs45_open:
    LD D,A
    AND 0xE0
    JP NZ,fs45_einval
    LD A,D
    AND 3
    JP Z,fs45_einval
    LD A,D
    AND 24
    JR Z,fs45_open_flags_ok
    BIT 1,D
    JP Z,fs45_einval
fs45_open_flags_ok:
    LD A,D
    LD (F45_FLAGS),A
    PUSH HL
    PUSH BC
    PUSH IX
    POP HL
    LD B,32
    XOR A
fs45_open_clear:
    LD (HL),A
    INC HL
    DJNZ fs45_open_clear
    CALL fs45_mount
    POP BC
    POP HL
    RET C
    LD A,(F45_FLAGS)
    AND 2
    CALL NZ,fs45_writable
    RET C
    CALL fs45_lookup
    JR NC,fs45_open_found
    CP 2
    JR Z,fs45_open_missing
    SCF
    RET
fs45_open_missing:
    LD A,(F45_FLAGS)
    AND 4
    JP Z,fs45_enoent
    LD A,1
    CALL fs45_create
    RET C
fs45_open_found:
    LD A,(F45_NODE)
    CP 1
    JP NZ,fs45_eisdir
    LD A,(F45_FLAGS)
    AND 8
    CALL NZ,fs45_truncate
    RET C
    LD HL,F45_CUR
    PUSH IX
    POP DE
    CALL fs45_copy4
    LD A,(F45_FLAGS)
    LD (IX+8),A
    LD HL,F45_NODE+20
    PUSH IX
    POP DE
    LD BC,20
    EX DE,HL
    ADD HL,BC
    EX DE,HL
    CALL fs45_copy4
    LD A,(F45_FLAGS)
    AND 16
    RET Z
    LD HL,F45_NODE+16
    PUSH IX
    POP DE
    INC DE
    INC DE
    INC DE
    INC DE
    CALL fs45_copy4
    XOR A
    RET
fs45_mkdir:
    PUSH HL
    PUSH BC
    CALL fs45_mount
    POP BC
    POP HL
    RET C
    CALL fs45_lookup
    JP NC,fs45_eexist
    CP 2
    JR Z,fs45_mkdir_missing
    SCF
    RET
fs45_mkdir_missing:
    LD A,2
    JP fs45_create
fs45_close:
    LD A,(IX+8)
    OR A
    JP Z,fs45_ebadf
    LD (IX+8),0
    XOR A
    RET
