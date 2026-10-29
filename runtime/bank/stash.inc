; Package identity is shared by all units in one machine. The registry HV
; maps (parent name-SV ID:u32, component bytes) to the first full spelling PV.
; Parent ID 0 denotes main. Names are immutable and retained until registry
; teardown; objects retain their name buffer independently. No host lookup.
; Scratch CD30..CD7F lies between context-work and lexer-name-cache storage.
PK32_UNIT EQU 0xCD30
PK32_RAW EQU 0xCD34
PK32_REG EQU 0xCD38
PK32_PARENT EQU 0xCD3C
PK32_POS EQU 0xCD40
PK32_START EQU 0xCD44
PK32_RANGE EQU 0xCD48
PK32_KEY EQU 0xCD54
PK32_NAME EQU 0xCD58
PK32_LENGTH EQU 0xCD5C
PK32_MODE EQU 0xCD60
PK32_ERROR EQU 0xCD61
PK32_SEPARATOR EQU 0xCD62
PK32_BYTE EQU 0xCD63
PK32_SAVED_TOKEN EQU 0xCD64
PK51_HIGH EQU 0xCD68
PK51_UTF8 EQU 0xCD69

; Bind a newly created unit to the machine registry, if this is a machine
; session. Standalone units create their own registry on first use.
stash32_bind_unit:
    PUSH DE
    PUSH HL
    CALL unit32_view
    LD DE,52
    ADD HL,DE
    EX DE,HL
    LD HL,M32_STASH
    LD BC,4
    LDIR
    LD HL,(M32_STASH)
    LD DE,(M32_STASH+2)
    CALL sv32_retain
    POP HL
    POP DE
    RET
; Package declaration returns a borrowed unit constant with stash spelling.
stash32_package:
    PUSH DE
    PUSH HL
    LD HL,CC32_UNIT_ID
    LD DE,PK32_UNIT
    LD BC,4
    LDIR
    POP HL
    POP DE
    XOR A
    CALL stash32_resolve
    RET C
    LD (PK32_NAME),HL
    LD (PK32_NAME+2),DE
    CALL sv32_clone
    PUSH AF
    PUSH DE
    PUSH HL
    LD HL,PK32_NAME
    CALL sv32_clear_owner
    POP HL
    POP DE
    POP AF
    RET C
    LD (PK32_NAME),HL
    LD (PK32_NAME+2),DE
    LD HL,CC32_TOKEN_VALUE
    LD DE,PK32_SAVED_TOKEN
    LD BC,4
    LDIR
    LD HL,(PK32_NAME)
    LD DE,(PK32_NAME+2)
    CALL lexer32_constant
    PUSH AF
    LD HL,PK32_SAVED_TOKEN
    LD DE,CC32_TOKEN_VALUE
    LD BC,4
    LDIR
    POP AF
    RET C
    LD HL,(PK32_NAME)
    LD DE,(PK32_NAME+2)
    RET
; Register qualification prefixes, preserving the original name and flags.
; A bare name does not create a package. In particular A->m is not a GV.
stash32_compiler_symbol:
    PUSH AF
    PUSH DE
    PUSH HL
    LD HL,CC32_UNIT_ID
    LD DE,PK32_UNIT
    LD BC,4
    LDIR
    JR stash32_symbol_saved
stash32_runtime_symbol:
    PUSH AF
    PUSH DE
    PUSH HL
    LD HL,X32_UNIT_ID
    LD DE,PK32_UNIT
    LD BC,4
    LDIR
stash32_symbol_saved:
    POP HL
    POP DE
    PUSH DE
    PUSH HL
    LD A,1
    CALL stash32_resolve
    JR C,stash32_symbol_error
    CALL sv32_release
    JR C,stash32_symbol_error
    POP HL
    POP DE
    POP AF
    RET
stash32_symbol_error:
    POP HL
    POP DE
    POP BC
    SCF
    RET
stash32_runtime_class:
    PUSH DE
    PUSH HL
    LD HL,X32_UNIT_ID
    LD DE,PK32_UNIT
    LD BC,4
    LDIR
    POP HL
    POP DE
    XOR A
    JP stash32_resolve

; DE:HL borrowed flat/ranged PV, PK32_UNIT borrowed unit; A=0 complete
; package, A=1 symbol (omit the final component). Return owned name PV or 0.
stash32_resolve:
    PUSH IY
    CALL stash32_resolve_inner
    POP IY
    RET
stash32_resolve_inner:
    LD (PK32_RAW),HL
    LD (PK32_RAW+2),DE
    LD (PK32_MODE),A
    LD HL,0
    LD (PK32_KEY),HL
    LD (PK32_KEY+2),HL
    LD (PK32_NAME),HL
    LD (PK32_NAME+2),HL
    LD (PK32_PARENT),HL
    LD (PK32_PARENT+2),HL
    LD (PK32_POS),HL
    LD (PK32_POS+2),HL
    LD (PK32_START),HL
    LD (PK32_START+2),HL
    LD (NS51_COMPONENT),HL
    LD (NS51_COMPONENT+2),HL
    XOR A
    LD (PK51_HIGH),A
    LD HL,(PK32_RAW)
    LD DE,(PK32_RAW+2)
    CALL sv32_view
    RET C
    PUSH HL
    INC HL
    INC HL
    INC HL
    LD A,(HL)
    AND V51_UTF8
    LD (PK51_UTF8),A
    POP HL
    LD DE,8
    ADD HL,DE
    LD DE,PK32_RANGE
    LD BC,12
    LDIR
    ; gv.c accepts a stringified glob spelling such as *A. Only an ASCII
    ; identifier start after '*' triggers this alias; *0 remains literal.
    CALL stash32_end
    JR Z,stash32_scan
    CALL stash32_byte
    RET C
    CP 42
    JR NZ,stash32_scan
    LD HL,PK32_POS
    CALL source32_increment
    RET C
    CALL stash32_end
    JR Z,stash32_keep_star
    CALL stash32_byte
    RET C
    CP 95
    JR Z,stash32_skip_star
    CP 65
    JR C,stash32_keep_star
    CP 91
    JR C,stash32_skip_star
    CP 97
    JR C,stash32_keep_star
    CP 123
    JR NC,stash32_keep_star
stash32_skip_star:
    LD HL,1
    LD (PK32_START),HL
    JR stash32_scan
stash32_keep_star:
    LD HL,0
    LD (PK32_POS),HL
stash32_scan:
    CALL stash32_end
    JP Z,stash32_final
    CALL stash32_byte
    RET C
    BIT 7,A
    JR Z,stash51_scan_ascii
    LD B,A
    LD A,1
    LD (PK51_HIGH),A
    LD A,B
stash51_scan_ascii:
    CP 39
    JR Z,stash32_quote_separator
    CP 58
    JR NZ,stash32_next
    LD HL,PK32_POS
    CALL source32_increment
    RET C
    CALL stash32_end
    JR Z,stash32_single_colon
    CALL stash32_byte
    RET C
    CP 58
    JR Z,stash32_colon_separator
stash32_single_colon:
    ; The first colon is an ordinary byte unless followed by another colon.
    JP stash32_scan
stash32_next:
    LD HL,PK32_POS
    CALL source32_increment
    RET C
    JR stash32_scan
stash32_colon_separator:
    LD A,2
    LD (PK32_SEPARATOR),A
    ; Restore position to the start of the two-byte separator.
    LD HL,(PK32_POS)
    LD DE,(PK32_POS+2)
    LD A,H
    OR L
    DEC HL
    JR NZ,stash32_colon_position
    DEC DE
stash32_colon_position:
    LD (PK32_POS),HL
    LD (PK32_POS+2),DE
    JR stash32_separator
stash32_quote_separator:
    LD A,1
    LD (PK32_SEPARATOR),A
stash32_separator:
    ; Only the initial :: is a root qualifier; later empty components are
    ; real package slots (A::::B and trailing A:: must not collapse).
    LD HL,(PK32_POS)
    LD DE,(PK32_POS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,stash32_component_separator
    JR stash32_after_component
stash32_component_separator:
    CALL stash32_component
    JP C,stash32_failed
stash32_after_component:
    LD HL,PK32_POS
    CALL source32_increment
    RET C
    LD A,(PK32_SEPARATOR)
    CP 2
    JR NZ,stash32_start_component
    LD HL,PK32_POS
    CALL source32_increment
    RET C
stash32_start_component:
    XOR A
    LD (PK51_HIGH),A
    LD HL,PK32_POS
    LD DE,PK32_START
    LD BC,4
    LDIR
    JP stash32_scan
stash32_final:
    LD A,(PK32_MODE)
    OR A
    JR NZ,stash32_symbol_done
    CALL stash32_component
    JP C,stash32_failed
    LD HL,(PK32_PARENT)
    LD DE,(PK32_PARENT+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,object32_main
    JP sv32_retain
stash32_symbol_done:
    LD HL,0
    LD DE,0
    XOR A
    RET
stash32_end:
    LD HL,(PK32_POS)
    LD DE,(PK32_RANGE+8)
    OR A
    SBC HL,DE
    RET NZ
    LD HL,(PK32_POS+2)
    LD DE,(PK32_RANGE+10)
    OR A
    SBC HL,DE
    RET
stash32_byte:
    LD HL,(PK32_POS)
    LD DE,(PK32_RANGE+4)
    ADD HL,DE
    LD (BF_POS),HL
    LD HL,(PK32_POS+2)
    LD DE,(PK32_RANGE+6)
    ADC HL,DE
    LD (BF_POS+2),HL
    LD HL,(PK32_RANGE)
    LD DE,(PK32_RANGE+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    LD A,(HL)
    OR A
    RET

stash32_component:
    LD HL,(PK32_POS)
    LD DE,(PK32_START)
    OR A
    SBC HL,DE
    LD (PK32_LENGTH),HL
    LD HL,(PK32_POS+2)
    LD DE,(PK32_START+2)
    SBC HL,DE
    LD (PK32_LENGTH+2),HL
    ; main is a self-link only in the root stash.
    LD HL,(PK32_PARENT)
    LD DE,(PK32_PARENT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,stash32_child
    LD HL,(PK32_LENGTH)
    LD DE,4
    OR A
    SBC HL,DE
    JR NZ,stash32_child
    LD HL,(PK32_LENGTH+2)
    LD A,H
    OR L
    JR NZ,stash32_child
    ; Inspect four bytes without changing the parser cursor permanently.
    LD HL,(PK32_POS)
    PUSH HL
    LD HL,(PK32_POS+2)
    PUSH HL
    LD HL,PK32_START
    LD DE,PK32_POS
    LD BC,4
    LDIR
    LD IY,stash32_main_text
    LD B,4
stash32_main_compare:
    PUSH BC
    CALL stash32_byte
    POP BC
    JR C,stash32_main_compared
    CP (IY+0)
    JR NZ,stash32_main_compared
    INC IY
    PUSH BC
    LD HL,PK32_POS
    CALL source32_increment
    POP BC
    DJNZ stash32_main_compare
    XOR A
stash32_main_compared:
    POP HL
    LD (PK32_POS+2),HL
    POP HL
    LD (PK32_POS),HL
    RET Z
stash32_child:
    CALL stash32_registry
    RET C
    CALL unicode51_stash_component
    JP C,stash32_failed
    LD HL,(NS51_COMPONENT_RANGE+8)
    LD BC,4
    ADD HL,BC
    EX DE,HL
    LD HL,(NS51_COMPONENT_RANGE+10)
    LD BC,0
    ADC HL,BC
    JP C,stash51_key_overflow
    EX DE,HL
    CALL buf_new
    JP C,stash32_failed
    LD (PK32_KEY),HL
    LD (PK32_KEY+2),DE
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    LD HL,(PK32_KEY)
    LD DE,(PK32_KEY+2)
    CALL buf_page
    JP C,stash32_failed
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    EX DE,HL
    LD HL,PK32_PARENT
    LD BC,4
    LDIR
    LD HL,NS51_COMPONENT_RANGE
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,NS51_COMPONENT_RANGE+4
    LD DE,BF_SRC_POS
    LD BC,4
    LDIR
    LD HL,4
    LD (BF_DST_POS),HL
    LD HL,0
    LD (BF_DST_POS+2),HL
    LD HL,NS51_COMPONENT_RANGE+8
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL buf_copy
    JP C,stash32_failed
    LD HL,NS51_COMPONENT
    CALL sv32_clear_owner
    JP C,stash32_failed
    LD HL,PK32_KEY
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(PK32_REG)
    LD DE,(PK32_REG+2)
    CALL hv32_get
    JP C,stash32_failed
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,stash32_found
    LD HL,0
    LD (P32_OFFSET),HL
    LD (P32_OFFSET+2),HL
    LD HL,PK32_POS
    LD DE,P32_COUNT
    LD BC,4
    LDIR
    LD HL,(PK32_RAW)
    LD DE,(PK32_RAW+2)
    CALL pv32_slice
    JP C,stash32_failed
    LD (PK32_NAME),HL
    LD (PK32_NAME+2),DE
    CALL scalar32_key
    PUSH AF
    PUSH DE
    PUSH HL
    LD HL,PK32_NAME
    CALL sv32_clear_owner
    POP HL
    POP DE
    POP AF
    JP C,stash32_failed
    LD (PK32_NAME),HL
    LD (PK32_NAME+2),DE
    LD (H32_VALUE),HL
    LD (H32_VALUE+2),DE
    LD HL,PK32_KEY
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(PK32_REG)
    LD DE,(PK32_REG+2)
    CALL hv32_set
    JP C,stash32_failed
    LD HL,(PK32_NAME)
    LD DE,(PK32_NAME+2)
stash32_found:
    LD (PK32_PARENT),HL
    LD (PK32_PARENT+2),DE
    CALL stash32_clear
    RET
stash32_registry:
    LD HL,(PK32_UNIT)
    LD DE,(PK32_UNIT+2)
    CALL unit32_view
    RET C
    LD DE,52
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,stash32_registry_ready
    CALL hv32_new
    RET C
    LD (PK32_REG),HL
    LD (PK32_REG+2),DE
    LD HL,(PK32_UNIT)
    LD DE,(PK32_UNIT+2)
    CALL unit32_view
    RET C
    LD DE,52
    ADD HL,DE
    EX DE,HL
    LD HL,PK32_REG
    LD BC,4
    LDIR
    JP stash32_seed_if_needed
stash32_registry_ready:
    LD (PK32_REG),HL
    LD (PK32_REG+2),DE
    JP stash32_seed_if_needed
stash32_failed:
    LD (PK32_ERROR),A
    CALL stash32_clear
    LD A,(PK32_ERROR)
    SCF
    RET
stash51_key_overflow:
    LD A,MM_E_OVERFLOW
    JP stash32_failed
stash32_clear:
    LD HL,NS51_COMPONENT
    CALL sv32_clear_owner
    RET C
    CALL stash32_clear_key
    RET C
    LD HL,PK32_NAME
    JP sv32_clear_owner
stash32_main_text:
    DB "main"

stash32_clear_key:
    LD HL,(PK32_KEY)
    LD DE,(PK32_KEY+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL buf_release
    RET C
    LD HL,0
    LD (PK32_KEY),HL
    LD (PK32_KEY+2),HL
    XOR A
    RET

; The pinned Perl starts with these package names before compiling a program.
; Register names only: this does not provide their functions or load modules.
; The private registry HV+28 is 0=unseeded, 1=seeding, 2=complete. A failed
; seed resets to 0 so a later attempt finishes it instead of hiding failure.
stash32_seed_if_needed:
    LD HL,(PK32_REG)
    LD DE,(PK32_REG+2)
    CALL sv32_view
    RET C
    LD DE,28
    ADD HL,DE
    LD A,(HL)
    OR A
    RET NZ
    LD (HL),1
    ; A bounded 80-byte save, independent of package depth and name length.
    PUSH IY
    LD HL,PK32_UNIT
    LD B,40
stash32_seed_save:
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH DE
    DJNZ stash32_seed_save
    CALL stash32_seed_names
    LD C,A
    LD HL,PK32_UNIT+79
    LD B,40
stash32_seed_restore:
    POP DE
    LD (HL),D
    DEC HL
    LD (HL),E
    DEC HL
    DJNZ stash32_seed_restore
    POP IY
    PUSH BC
    LD HL,(PK32_REG)
    LD DE,(PK32_REG+2)
    CALL sv32_view
    POP BC
    RET C
    LD DE,28
    ADD HL,DE
    LD (HL),0
    LD A,C
    OR A
    JR NZ,stash32_seed_error
    LD (HL),2
    RET
stash32_seed_error:
    SCF
    RET
stash32_seed_names:
    LD IY,stash32_seed_table
stash32_seed_next:
    LD A,(IY+0)
    OR A
    RET Z
    INC IY
    LD C,A
    LD B,0
    LD (S32_LOCAL_LENGTH),BC
    PUSH IY
    POP HL
    ADD IY,BC
    LD DE,S32_BYTES
    LDIR
    PUSH IY
    CALL scalar32_local_pv
    POP IY
    RET C
    PUSH DE
    PUSH HL
    PUSH IY
    XOR A
    CALL stash32_resolve
    JR C,stash32_seed_drop_input
    CALL sv32_release
stash32_seed_drop_input:
    POP IY
    POP HL
    POP DE
    PUSH AF
    CALL sv32_release
    POP AF
    RET C
    JR stash32_seed_next
stash32_seed_table:
    DB 4,"CORE"
    DB 12,"CORE::GLOBAL"
    DB 2,"DB"
    DB 10,"DynaLoader"
    DB 8,"Exporter"
    DB 2,"IO"
    DB 8,"IO::File"
    DB 10,"IO::Handle"
    DB 12,"IO::Seekable"
    DB 9,"Internals"
    DB 6,"PerlIO"
    DB 13,"PerlIO::Layer"
    DB 6,"Regexp"
    DB 3,"Tie"
    DB 9,"Tie::Hash"
    DB 23,"Tie::Hash::NamedCapture"
    DB 9,"UNIVERSAL"
    DB 7,"builtin"
    DB 8,"constant"
    DB 3,"mro"
    DB 2,"re"
    DB 4,"utf8"
    DB 7,"version"
    DB 0
