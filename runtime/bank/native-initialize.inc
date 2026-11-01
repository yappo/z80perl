; Boot-only registration of fixed, fully qualified native names. The resulting
; GV/GP/CV records and the three indexes are the ordinary mutable symbol table.
; Package creation still uses the normal route, once per package. No user code
; runs here. CE90..CEFF overlaps later parser/DOES work, and is cleared on exit.
NB53_GP EQU 0xCE90
NB53_BARE EQU 0xCE94
NB53_DISPLAY EQU 0xCE98
NB53_LOCAL EQU 0xCE9C
NB53_GV EQU 0xCEA0
NB53_PACKAGE EQU 0xCEA4
NB53_PREFIX_LENGTH EQU 0xCEA8
NB53_REMAIN EQU 0xCEA9
NB53_LOCAL_LENGTH EQU 0xCEAA
NB53_FULL_LENGTH EQU 0xCEAB
NB53_PTR EQU 0xCEAC
NB53_ERROR EQU 0xCEAE
NB53_PREFIX EQU 0xCEB0
NB53_NAME EQU 0xCEC0
NB53_KEY EQU 0xCEE0
NB53_STAGE EQU 0xCEE4
NB53_PACKAGE_PTR EQU 0xCEE6
NB53_PACKAGES EQU 0xCEF0

native53_install:
    LD (UN34_TABLE),HL
    LD (UN34_TABLE+2),DE
    CALL native53_zero
    LD A,1
    LD (NB53_STAGE),A
native53_begin_pass:
    LD HL,NB53_PACKAGES
    LD (NB53_PACKAGE_PTR),HL
    LD HL,native53_names
    LD (NB53_PTR),HL
    LD A,1
    LD (UN34_KIND),A
native53_package:
    LD HL,(NB53_PTR)
    LD A,(HL)
    OR A
    JP Z,native53_pass_done
    LD (NB53_PREFIX_LENGTH),A
    LD C,A
    LD B,0
    INC HL
    LD A,(HL)
    LD (NB53_REMAIN),A
    INC HL
    LD DE,NB53_PREFIX
    LDIR
    LD (NB53_PTR),HL
    LD A,(NB53_STAGE)
    OR A
    JP Z,native53_package_loaded
    LD A,42
    LD (S32_BYTES),A
    LD HL,NB53_PREFIX
    LD DE,S32_BYTES+1
    LD A,(NB53_PREFIX_LENGTH)
    LD C,A
    LD B,0
    LDIR
    INC A
    LD L,A
    LD H,0
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    JP C,native53_error
    LD (UN34_NAME),HL
    LD (UN34_NAME+2),DE
    CALL sv32_view
    CALL NC,sv32_payload_id
    JP C,native53_error
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD HL,(UN34_TABLE)
    LD DE,(UN34_TABLE+2)
    CALL hv32_ensure
    CALL NC,sv32_view
    JP C,native53_error
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    PUSH DE
    PUSH HL
    LD HL,2
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    POP HL
    POP DE
    CALL av32_get
    JP C,native53_error
    LD (NB53_PACKAGE),HL
    LD (NB53_PACKAGE+2),DE
    LD HL,UN34_NAME
    CALL sv32_clear_owner
    JP C,native53_error
    LD HL,(NB53_PACKAGE_PTR)
    EX DE,HL
    LD HL,NB53_PACKAGE
    LD BC,4
    LDIR
    LD (NB53_PACKAGE_PTR),DE
native53_skip_function:
    LD HL,(NB53_PTR)
    LD E,(HL)
    LD D,0
    INC HL
    ADD HL,DE
    LD (NB53_PTR),HL
    LD HL,NB53_REMAIN
    DEC (HL)
    JR NZ,native53_skip_function
    JP native53_package
native53_pass_done:
    LD A,(NB53_STAGE)
    OR A
    JP Z,native53_done
    XOR A
    LD (NB53_STAGE),A
    JP native53_begin_pass
native53_package_loaded:
    LD HL,(NB53_PACKAGE_PTR)
    LD DE,NB53_PACKAGE
    LD BC,4
    LDIR
    LD (NB53_PACKAGE_PTR),HL
native53_function:
    LD HL,NB53_PREFIX
    LD DE,NB53_NAME
    LD A,(NB53_PREFIX_LENGTH)
    LD C,A
    LD B,0
    LDIR
    LD HL,(NB53_PTR)
    LD A,(HL)
    LD (NB53_LOCAL_LENGTH),A
    LD C,A
    INC HL
    LDIR
    LD (NB53_PTR),HL
    LD A,(NB53_PREFIX_LENGTH)
    LD C,A
    LD A,(NB53_LOCAL_LENGTH)
    ADD A,C
    LD (NB53_FULL_LENGTH),A
    CALL sv32_new
    JP C,native53_error
    LD (UN34_CV),HL
    LD (UN34_CV+2),DE
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_CV
    INC HL
    SET 6,(HL)
    LD DE,19
    ADD HL,DE
    LD A,(UN34_KIND)
    LD (HL),A
    LD HL,(UN34_CV)
    LD DE,(UN34_CV+2)
    CALL sv32_make_rv
    JP C,native53_error
    LD (UN34_RV),HL
    LD (UN34_RV+2),DE
    CALL av32_new
    JP C,native53_error
    LD (NB53_GP),HL
    LD (NB53_GP+2),DE
    LD HL,UN34_RV
    LD DE,A32_VALUE
    LD BC,4
    LDIR
    LD HL,3
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    LD HL,(NB53_GP)
    LD DE,(NB53_GP+2)
    CALL av32_set
    JP C,native53_error
    LD HL,NB53_NAME
    LD A,(NB53_FULL_LENGTH)
    CALL native53_buffer
    JP C,native53_error
    LD (NB53_BARE),HL
    LD (NB53_BARE+2),DE
    LD (NB53_KEY),HL
    LD (NB53_KEY+2),DE
    LD HL,NB53_NAME
    LD DE,S32_BYTES+1
    LD A,(NB53_FULL_LENGTH)
    LD C,A
    LD B,0
    LDIR
    LD A,42
    LD (S32_BYTES),A
    LD A,(NB53_FULL_LENGTH)
    INC A
    LD HL,S32_BYTES
    CALL native53_buffer
    JP C,native53_error
    LD (NB53_DISPLAY),HL
    LD (NB53_DISPLAY+2),DE
    CALL sv32_make_pv
    JP C,native53_error
    LD (NB53_GV),HL
    LD (NB53_GV+2),DE
    CALL sv32_view
    JP C,native53_error
    LD (HL),V32_GV
    LD DE,12
    ADD HL,DE
    EX DE,HL
    LD HL,NB53_GP
    LD BC,4
    LDIR
    EX DE,HL
    LD DE,4
    ADD HL,DE
    EX DE,HL
    LD HL,NB53_BARE
    LD BC,4
    LDIR
    ; Transfer these two owners to the completed GV before anything can fail.
    LD HL,0
    LD (NB53_GP),HL
    LD (NB53_GP+2),HL
    LD (NB53_BARE),HL
    LD (NB53_BARE+2),HL
    LD HL,NB53_DISPLAY
    CALL native53_global_entry
    JP C,native53_error
    LD HL,NB53_KEY
    CALL native53_global_entry
    JP C,native53_error
    LD HL,NB53_NAME
    LD A,(NB53_PREFIX_LENGTH)
    LD E,A
    LD D,0
    ADD HL,DE
    LD A,(NB53_LOCAL_LENGTH)
    CALL native53_buffer
    JP C,native53_error
    LD (NB53_LOCAL),HL
    LD (NB53_LOCAL+2),DE
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    CALL native53_value
    LD HL,(NB53_PACKAGE)
    LD DE,(NB53_PACKAGE+2)
    CALL native53_append_unique
    JP C,native53_error
    CALL native53_clear
    JP C,native53_error
    LD A,(UN34_KIND)
    INC A
    LD (UN34_KIND),A
    LD A,(NB53_REMAIN)
    DEC A
    LD (NB53_REMAIN),A
    JP NZ,native53_function
    JP native53_package
native53_global_entry:
    LD DE,H32_KEY
    LD BC,4
    LDIR
    CALL native53_value
    LD HL,(UN34_TABLE)
    LD DE,(UN34_TABLE+2)
    JP native53_append_unique
; The fixed registration table contains distinct names. All packages have
; already been created, and no Perl callback can define another symbol here.
; Append ordinary owned rows without re-searching the growing table. Any old
; optional index has an older count and is rebuilt by hx_prepare on first use.
native53_append_unique:
    CALL hv32_mutable
    RET C
    LD HL,(H32_VECTOR)
    LD DE,(H32_VECTOR+2)
    CALL vec_length
    RET C
    LD (H32_LENGTH),HL
    LD (H32_LENGTH+2),DE
    LD (H32_INDEX),HL
    LD (H32_INDEX+2),DE
    XOR A
    LD (H32_FOUND),A
    LD (HX_ACTIVE),A
    JP hv32_store_found
native53_value:
    LD HL,NB53_GV
    LD DE,H32_VALUE
    LD BC,4
    LDIR
    RET
; HL points into resident scratch, A is a nonzero length (at most 24).
; Keep that source across allocators; the newly allocated BUF starts at 0.
native53_buffer:
    PUSH HL
    LD L,A
    LD H,0
    PUSH HL
    LD DE,0
    CALL buf_new
    JR C,native53_buffer_failed
    PUSH DE
    PUSH HL
    LD BC,0
    LD (BF_POS),BC
    LD (BF_POS+2),BC
    CALL buf_page
    JR C,native53_buffer_page_failed
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    EX DE,HL
    POP HL
    POP BC
    ; Hold the returned BUF ID and destination in the alternate set while
    ; retrieving the saved source and count. No calls occur until EXX back.
    EXX
    POP BC
    POP HL
    EXX
    PUSH BC
    PUSH HL
    PUSH DE
    EXX
    POP DE
    LDIR
    POP HL
    POP DE
    XOR A
    RET
native53_buffer_page_failed:
    POP HL
    POP DE
    PUSH AF
    CALL buf_release
    POP AF
native53_buffer_failed:
    POP BC
    POP HL
    RET
native53_clear:
    LD HL,UN34_NAME
    CALL sv32_clear_owner
    RET C
    LD HL,UN34_RV
    CALL sv32_clear_owner
    RET C
    LD HL,UN34_CV
    CALL sv32_clear_owner
    RET C
    LD HL,NB53_GV
    CALL sv32_clear_owner
    RET C
    LD HL,NB53_GP
    CALL sv32_clear_owner
    RET C
    LD HL,NB53_BARE
    CALL global32_clear_buffer
    RET C
    LD HL,NB53_DISPLAY
    CALL global32_clear_buffer
    RET C
    LD HL,NB53_LOCAL
    JP global32_clear_buffer
native53_error:
    LD (NB53_ERROR),A
    CALL native53_clear
    LD HL,(UN34_TABLE)
    LD DE,(UN34_TABLE+2)
    CALL sv32_release
    LD A,(NB53_ERROR)
    PUSH AF
    CALL native53_zero
    POP AF
    SCF
    RET
native53_done:
    CALL native53_zero
    LD HL,(UN34_TABLE)
    LD DE,(UN34_TABLE+2)
    XOR A
    RET
native53_zero:
    XOR A
    LD HL,NB53_GP
    LD (HL),A
    LD DE,NB53_GP+1
    LD BC,0x70-1
    LDIR
    RET
; Prefix length, function count, prefix, then local length/name pairs.
; Ordinals must stay in the universal34_call dispatch order.
native53_names:
    DB 11,4,"UNIVERSAL::",3,"isa",3,"can",7,"VERSION",4,"DOES"
    DB 8,1,"Regexp::",7,"DESTROY"
    DB 9,5,"version::",6,"normal",6,"numify",9,"stringify",3,"new",5,"parse"
    DB 6,8,"utf8::",7,"is_utf8",5,"valid",7,"upgrade",9,"downgrade",6,"encode",6,"decode",17,"native_to_unicode",17,"unicode_to_native"
    DB 0
