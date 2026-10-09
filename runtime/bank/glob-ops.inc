; A supported glob value owns a printable PV range and canonical name buffer.
; Slots live in the shared symbol HV: sigil-prefixed data keys, bare CODE key.
; Only CODE installation is enabled here; arbitrary glob aliases are deferred.
G32_KEY EQU 0xC740
G32_DISPLAY EQU 0xC744
G32_CV EQU 0xC748
G32_PREFIX_BYTES EQU 0xC74C
G32_LENGTH EQU 0xC750
G32_ERROR EQU 0xC754

run32_glob:
    CALL run32_pop_left
    RET C
    CALL scalar32_string
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    LD HL,X32_OP+16
    LD DE,NS32_PREFIX
    LD BC,4
    LDIR
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL stash32_runtime_symbol
    RET C
    LD A,128
    CALL namespace32_name
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    CALL scalar32_key
    RET C
    LD (G32_CV),HL
    LD (G32_CV+2),DE
    CALL sv32_view
    JP C,glob32_failed
    CALL sv32_payload_id
    PUSH DE
    PUSH HL
    CALL buf_retain
    POP HL
    POP DE
    JP C,glob32_failed
    LD (G32_KEY),HL
    LD (G32_KEY+2),DE
    LD HL,G32_CV
    CALL sv32_clear_owner
    JP C,glob32_failed
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    CALL namespace32_scan
    JP C,glob32_failed
    LD HL,(NS32_RANGE+8)
    LD DE,(NS32_RANGE+10)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,glob32_bad_name
    LD BC,7
    LD A,(NS32_EXPLICIT)
    OR A
    JR Z,glob32_prefix_ready
    LD BC,1
glob32_prefix_ready:
    LD (G32_PREFIX_BYTES),BC
    ADD HL,BC
    LD (G32_LENGTH),HL
    EX DE,HL
    LD BC,0
    ADC HL,BC
    JP C,glob32_overflow
    LD (G32_LENGTH+2),HL
    EX DE,HL
    LD HL,(G32_LENGTH)
    CALL buf_new
    JP C,glob32_failed
    LD (G32_DISPLAY),HL
    LD (G32_DISPLAY+2),DE
    LD BC,0
    LD (BF_POS),BC
    LD (BF_POS+2),BC
    CALL buf_page
    JP C,glob32_failed
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    EX DE,HL
    LD HL,glob32_prefix
    LD BC,(G32_PREFIX_BYTES)
    LDIR
    LD HL,G32_KEY
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,G32_DISPLAY
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_SRC_POS),HL
    LD (BF_SRC_POS+2),HL
    LD (BF_DST_POS+2),HL
    LD HL,(G32_PREFIX_BYTES)
    LD (BF_DST_POS),HL
    LD HL,NS32_RANGE+8
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL buf_copy
    JP C,glob32_failed
    LD HL,(G32_DISPLAY)
    LD DE,(G32_DISPLAY+2)
    CALL sv32_make_pv
    JP C,glob32_failed
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    CALL sv32_view
    RET C
    LD (HL),V32_GV
    LD DE,20
    ADD HL,DE
    EX DE,HL
    LD HL,G32_KEY
    LD BC,4
    LDIR
    LD HL,0
    LD (G32_KEY),HL
    LD (G32_KEY+2),HL
    CALL glob32_clear
    RET C
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    JP run32_push_owned
glob32_prefix:
    DB "*main::"
glob32_bad_name:
    LD A,MM_E_UNSUPPORTED
    JR glob32_failed
glob32_overflow:
    LD A,MM_E_OVERFLOW
glob32_failed:
    LD (G32_ERROR),A
    CALL glob32_clear
    LD A,(G32_ERROR)
    SCF
    RET
glob32_clear:
    LD HL,G32_CV
    CALL sv32_clear_owner
    RET C
    LD HL,(G32_KEY)
    LD DE,(G32_KEY+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,glob32_clear_display
    CALL buf_release
    RET C
    LD HL,0
    LD (G32_KEY),HL
    LD (G32_KEY+2),HL
glob32_clear_display:
    LD HL,(G32_DISPLAY)
    LD DE,(G32_DISPLAY+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL buf_release
    RET C
    LD HL,0
    LD (G32_DISPLAY),HL
    LD (G32_DISPLAY+2),HL
    XOR A
    RET

; STORE's target and source are already resolved. A scalar holding a glob
; keeps its own copy of the name; CODE installation changes only that slot.
glob32_store_or_assign:
    LD A,(X32_OP+2)
    AND 2
    JP Z,sv32_assign
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_GV
    JR Z,glob32_install
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    JP sv32_assign
glob32_install:
    LD DE,20
    ADD HL,DE
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(V32_SOURCE_ID)
    LD DE,(V32_SOURCE_ID+2)
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_RV
    JP NZ,av32_type_error
    CALL sv32_payload_id
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_CV
    JP NZ,av32_type_error
    LD HL,(V32_SOURCE_ID)
    LD DE,(V32_SOURCE_ID+2)
    CALL sv32_clone
    RET C
    LD (G32_CV),HL
    LD (G32_CV+2),DE
    LD (H32_VALUE),HL
    LD (H32_VALUE+2),DE
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    CALL hv32_set
    JP C,glob32_failed
    JP glob32_clear

; Payload helpers are also called during iterative release. They must not
; overwrite glob handler scratch or recurse through Perl's execution stack.
glob32_release_payload:
    PUSH HL
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    CALL buf_release
    POP HL
    RET C
    JP sv32_release_pv
glob32_copy_retain:
    LD HL,(V32_COPY_CACHE+8)
    LD DE,(V32_COPY_CACHE+10)
    CALL buf_retain
    RET C
    LD HL,(V32_COPY_CACHE+20)
    LD DE,(V32_COPY_CACHE+22)
    CALL buf_retain
    RET NC
    PUSH AF
    LD HL,(V32_COPY_CACHE+8)
    LD DE,(V32_COPY_CACHE+10)
    CALL buf_release
    POP AF
    RET
glob32_string:
    LD HL,(S32_CACHE+8)
    LD DE,(S32_CACHE+10)
    JP sv32_make_pv
