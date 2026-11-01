; A GV owns its printable name, canonical name, and shared GP slot AV.
; Static and symbolic data/CODE access uses the same GV and GP identities.
G32_KEY EQU 0xC740
G32_DISPLAY EQU 0xC744
G32_CV EQU 0xC748
G32_PREFIX_BYTES EQU 0xC74C
G32_LENGTH EQU 0xC750
G32_ERROR EQU 0xC754

run32_glob:
    CALL run32_pop_left
    RET C
    LD HL,(X32_OP+24)
    LD DE,(X32_OP+26)
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,glob32_maybe_local
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    XOR A
    CALL alias32_resolve
    RET C
    LD (X32_TARGET),HL
    LD (X32_TARGET+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_RV
    JR NZ,glob32_direct
    CALL sv32_payload_id
    LD (X32_TARGET),HL
    LD (X32_TARGET+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_GV
    JP NZ,av32_type_error
glob32_direct:
    CP V32_GV
    JR Z,glob32_existing
    LD A,(X32_OP+2)
    AND 1
    JR NZ,glob41_named
    LD A,42
    CALL hints40_check_refs
    RET C
glob41_named:
    LD HL,X32_OP+16
    LD DE,NS32_PREFIX
    LD BC,4
    LDIR
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    LD A,42
    LD B,1
    CALL symbolref32_lookup
    RET C
    JR glob32_maybe_local
glob32_existing:
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
glob32_maybe_local:
    LD (X32_TARGET),HL
    LD (X32_TARGET+2),DE
    LD A,(X32_OP+2)
    AND 16
    CALL NZ,local32_glob
    RET C
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    JP run32_push_borrowed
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
; keeps its own canonical name; installing an RV changes only its slot.
glob32_store_or_assign:
    LD A,(X32_OP+2)
    AND 2
    JP Z,sv32_assign
    CALL inheritance34_glob_mutating
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_GV
    JR Z,glob32_install
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    JP sv32_assign
glob32_install:
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    LD (G32_KEY),HL
    LD (G32_KEY+2),DE
    LD HL,(V32_SOURCE_ID)
    LD DE,(V32_SOURCE_ID+2)
    XOR A
    CALL alias32_resolve
    RET C
    LD (G32_CV),HL
    LD (G32_CV+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_GV
    JP Z,glob32_share_gp
    CP V32_RV
    JP NZ,av32_type_error
    CALL sv32_payload_id
    LD (G32_CV),HL
    LD (G32_CV+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_GV
    JP Z,glob32_share_gp
    LD B,0
    CP V32_AV
    JR NZ,glob32_install_hash
    LD B,1
glob32_install_hash:
    CP V32_HV
    JR NZ,glob32_install_code
    LD B,2
glob32_install_code:
    CP V32_IO
    JR NZ,glob46_install_code
    LD B,4
    JR glob32_install_data
glob46_install_code:
    CP V32_CV
    JR NZ,glob32_install_data
    LD B,3
    LD HL,V32_SOURCE_ID
    LD DE,G32_CV
    PUSH BC
    LD BC,4
    LDIR
    POP BC
glob32_install_data:
    PUSH BC
    LD A,1
    INC B
hints40_glob_slot_mask:
    DEC B
    JR Z,hints40_glob_slot_ready
    ADD A,A
    JR hints40_glob_slot_mask
hints40_glob_slot_ready:
    CALL hints40_glob_import
    POP BC
    RET C
    LD L,B
    LD H,0
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    LD HL,G32_CV
    LD DE,A32_VALUE
    LD BC,4
    LDIR
    LD HL,(G32_KEY)
    LD DE,(G32_KEY+2)
    CALL av32_set
    JR glob32_install_done
; The name of the destination GV is stable; only its GP and display change.
glob32_share_gp:
    PUSH HL
    LD A,7
    CALL hints40_glob_import
    POP HL
    RET C
    ; The helper may remap the value window; reacquire the source view.
    LD HL,(G32_CV)
    LD DE,(G32_CV+2)
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,G32_DISPLAY
    LD BC,12
    LDIR
    LD HL,(G32_DISPLAY)
    LD DE,(G32_DISPLAY+2)
    CALL buf_retain
    RET C
    LD HL,(G32_CV)
    LD DE,(G32_CV+2)
    CALL sv32_retain
    JR NC,glob32_share_retained
    PUSH AF
    LD HL,(G32_DISPLAY)
    LD DE,(G32_DISPLAY+2)
    CALL buf_release
    POP AF
    RET
glob32_share_retained:
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    PUSH HL
    CALL named32_read_id
    PUSH DE
    PUSH HL
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_view
    LD DE,8
    ADD HL,DE
    EX DE,HL
    LD HL,G32_DISPLAY
    LD BC,12
    LDIR
    POP HL
    POP DE
    CALL buf_release
    POP HL
    RET C
    LD HL,(G32_KEY)
    LD DE,(G32_KEY+2)
    CALL sv32_release
glob32_install_done:
    CALL NC,package42_changed
    ; These are borrowed scratch fields during installation.
    PUSH AF
    LD HL,0
    LD (G32_KEY),HL
    LD (G32_KEY+2),HL
    LD (G32_DISPLAY),HL
    LD (G32_DISPLAY+2),HL
    LD (G32_CV),HL
    LD (G32_CV+2),HL
    POP AF
    RET

; Payload helpers are also called during iterative release. They must not
; overwrite glob handler scratch or recurse through Perl's execution stack.
glob32_release_payload:
    LD DE,20
    ADD HL,DE
    CALL glob35_take_id
    CALL buf_release
    RET C
    LD HL,(V32_DROPPING)
    LD DE,(V32_DROPPING+2)
    CALL sv32_raw_view
    LD DE,12
    ADD HL,DE
    CALL sv32_clear_owner
    RET C
    LD HL,(V32_DROPPING)
    LD DE,(V32_DROPPING+2)
    CALL sv32_raw_view
    LD DE,8
    ADD HL,DE
    CALL glob35_take_id
    JP buf_release
glob35_take_id:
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
    RET
glob32_copy_retain:
    LD HL,(V32_COPY_CACHE+12)
    LD DE,(V32_COPY_CACHE+14)
    CALL sv32_retain
    RET C
    CALL glob32_copy_buffers
    RET NC
    PUSH AF
    LD HL,(V32_COPY_CACHE+12)
    LD DE,(V32_COPY_CACHE+14)
    CALL sv32_release
    POP AF
    RET
glob32_copy_buffers:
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

G32_TEXT EQU 0xC758
G32_RANGE EQU 0xC760
G32_MODE EQU 0xC76C
G32_INDEX EQU 0xC770
G32_LAST_COLON EQU 0xC774
; Runtime slot names are expressions too; inspect at most seven bytes and
; compare complete names. Page-boundary names use the same buffer API.
glob32_slot:
    CALL run32_pop_right
    RET C
    CALL run32_pop_left
    RET C
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL scalar32_string
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,G32_RANGE
    LD BC,12
    LDIR
    LD HL,(G32_RANGE+10)
    LD A,H
    OR L
    JP NZ,glob32_slot_missing
    LD HL,(G32_RANGE+8)
    LD A,H
    OR A
    JP NZ,glob32_slot_missing
    LD A,L
    CP 8
    JP NC,glob32_slot_missing
    LD (G32_LENGTH),A
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_GV
    JP NZ,av32_type_error
    LD A,(G32_LENGTH)
    LD B,A
    LD HL,G32_TEXT
    OR A
    JP Z,glob32_slot_missing
 glob32_slot_read:
    PUSH BC
    PUSH HL
    CALL glob32_read_byte
    POP HL
    POP BC
    RET C
    LD (HL),A
    INC HL
    DJNZ glob32_slot_read
    XOR A
    LD (HL),A
    LD IX,glob32_slot_names
    LD B,0
glob32_slot_match:
    LD A,(IX+0)
    OR A
    JR Z,glob32_slot_missing
    LD C,A
    INC IX
    LD A,(G32_LENGTH)
    CP C
    JR NZ,glob32_slot_skip
    PUSH BC
    LD HL,G32_TEXT
glob32_slot_compare:
    LD A,(IX+0)
    CP (HL)
    JR NZ,glob32_slot_different
    INC IX
    INC HL
    DEC C
    JR NZ,glob32_slot_compare
    POP BC
    LD A,B
    LD (G32_MODE),A
    JP glob32_slot_selected
glob32_slot_different:
    POP DE
    ; C is the remaining byte count, B remains the slot number.
glob32_slot_skip:
    INC IX
    DEC C
    JR NZ,glob32_slot_skip
    INC B
    JR glob32_slot_match
glob32_slot_missing:
    LD HL,0
    LD DE,0
    JP run32_push_borrowed
glob32_slot_names:
    DB 6,"SCALAR",5,"ARRAY",4,"HASH",4,"CODE",4,"GLOB",4,"NAME",7,"PACKAGE",2,"IO",0
 ; A weak cache of one validated buffer span. Buffers never relocate or
; resize; final release, namespace reset and callback restoration invalidate it.
GPC_ID EQU 0xEB94
GPC_START EQU 0xEB98
GPC_LENGTH EQU 0xEB9C
GPC_PAGE EQU 0xEB9E
GPC_OFFSET EQU 0xEBA0
; G32_RANGE holds buffer, cursor, remaining length.
glob32_read_byte:
    LD A,(GPC_VALID)
    OR A
    JR Z,glob53_refill
    LD HL,G32_RANGE
    LD DE,GPC_ID
    LD B,4
glob53_compare_id:
    LD A,(DE)
    CP (HL)
    JR NZ,glob53_refill
    INC HL
    INC DE
    DJNZ glob53_compare_id
    LD HL,(G32_RANGE+4)
    LD DE,(GPC_START)
    OR A
    SBC HL,DE
    LD C,L
    LD B,H
    LD HL,(G32_RANGE+6)
    LD DE,(GPC_START+2)
    SBC HL,DE
    JR C,glob53_refill
    LD A,H
    OR L
    JR NZ,glob53_refill
    LD HL,(GPC_LENGTH)
    OR A
    SBC HL,BC
    JR C,glob53_refill
    JR Z,glob53_refill
    LD HL,(GPC_OFFSET)
    ADD HL,BC
    EX DE,HL
    LD HL,(GPC_PAGE)
    JR glob53_read
glob53_refill:
    LD HL,G32_RANGE+4
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(G32_RANGE)
    LD DE,(G32_RANGE+2)
    CALL buf_page
    RET C
    LD (GPC_PAGE),HL
    LD (GPC_OFFSET),DE
    LD HL,4096
    OR A
    SBC HL,DE
    LD (GPC_LENGTH),HL
    LD HL,(BF_CACHE+4)
    LD DE,(G32_RANGE+4)
    OR A
    SBC HL,DE
    LD C,L
    LD B,H
    LD HL,(BF_CACHE+6)
    LD DE,(G32_RANGE+6)
    SBC HL,DE
    LD A,H
    OR L
    JR NZ,glob53_span_ready
    LD HL,(GPC_LENGTH)
    OR A
    SBC HL,BC
    JR C,glob53_span_ready
    LD (GPC_LENGTH),BC
glob53_span_ready:
    LD HL,G32_RANGE
    LD DE,GPC_ID
    LD BC,8
    LDIR
    LD A,1
    LD (GPC_VALID),A
    LD HL,(GPC_PAGE)
    LD DE,(GPC_OFFSET)
glob53_read:
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    LD A,(HL)
    PUSH AF
    LD HL,G32_RANGE+4
    CALL source32_increment
    POP BC
    RET C
    LD A,B
    OR A
    RET
glob32_slot_selected:
    CP 7
    JR NZ,glob46_slot_existing
    LD A,4
    JR glob46_slot_index
glob46_slot_existing:
    CP 4
    JR Z,glob32_slot_self
    JP NC,glob32_slot_name
glob46_slot_index:
    LD L,A
    LD H,0
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL sv32_view
    RET C
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    LD (G32_KEY),HL
    LD (G32_KEY+2),DE
    CALL av32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,glob32_slot_value
    LD A,(G32_MODE)
    OR A
    JR NZ,glob32_slot_missing
    CALL sv32_new
    RET C
    LD (X32_RECORD_TEMP),HL
    LD (X32_RECORD_TEMP+2),DE
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,(G32_KEY)
    LD DE,(G32_KEY+2)
    CALL av32_set
    RET C
    LD HL,(X32_RECORD_TEMP)
    LD DE,(X32_RECORD_TEMP+2)
glob32_slot_value:
    LD A,(G32_MODE)
    CP 3
    JP Z,run32_push_borrowed
    CALL sv32_make_rv
    RET C
    JP run32_push_owned
glob32_slot_self:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL sv32_make_rv
    RET C
    JP run32_push_owned
glob32_slot_name:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL sv32_view
    RET C
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    CALL sv32_make_pv
    RET C
    LD (X32_RECORD_TEMP),HL
    LD (X32_RECORD_TEMP+2),DE
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,G32_RANGE
    LD BC,12
    LDIR
    LD HL,0
    LD (G32_LAST_COLON),HL
    LD (G32_LAST_COLON+2),HL
glob32_name_scan:
    LD HL,(G32_RANGE+4)
    LD BC,(G32_RANGE+8)
    OR A
    SBC HL,BC
    JR NZ,glob32_name_more
    LD HL,(G32_RANGE+6)
    LD BC,(G32_RANGE+10)
    OR A
    SBC HL,BC
    JR Z,glob32_name_end
glob32_name_more:
    CALL glob32_read_byte
    RET C
    CP 58
    JR NZ,glob32_name_scan
    LD HL,G32_RANGE+4
    LD DE,G32_LAST_COLON
    LD BC,4
    LDIR
    JR glob32_name_scan
glob32_name_end:
    LD A,(G32_MODE)
    CP 5
    JR Z,glob32_name_tail
    LD HL,(G32_LAST_COLON)
    LD DE,(G32_LAST_COLON+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,glob32_name_package
    LD HL,0x616D
    LD (S32_BYTES),HL
    LD HL,0x6E69
    LD (S32_BYTES+2),HL
    LD HL,4
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    JP run32_push_owned
glob32_name_package:
    LD BC,2
    OR A
    SBC HL,BC
    LD (G32_RANGE+8),HL
    EX DE,HL
    LD BC,0
    SBC HL,BC
    LD (G32_RANGE+10),HL
    LD HL,0
    LD (G32_LAST_COLON),HL
    LD (G32_LAST_COLON+2),HL
    JR glob32_name_publish
glob32_name_tail:
    LD HL,(G32_RANGE+8)
    LD DE,(G32_RANGE+10)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,glob32_name_nonempty
    LD HL,0x616D
    LD (S32_BYTES),HL
    LD HL,0x6E69
    LD (S32_BYTES+2),HL
    LD HL,0x3A3A
    LD (S32_BYTES+4),HL
    LD HL,6
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    JP run32_push_owned
glob32_name_nonempty:
    LD HL,(G32_RANGE+8)
    LD BC,(G32_LAST_COLON)
    OR A
    SBC HL,BC
    LD (G32_RANGE+8),HL
    LD HL,(G32_RANGE+10)
    LD BC,(G32_LAST_COLON+2)
    SBC HL,BC
    LD (G32_RANGE+10),HL
glob32_name_publish:
    LD HL,(X32_RECORD_TEMP)
    LD DE,(X32_RECORD_TEMP+2)
    CALL sv32_view
    RET C
    LD DE,12
    ADD HL,DE
    EX DE,HL
    LD HL,G32_LAST_COLON
    LD BC,4
    LDIR
    LD HL,G32_RANGE+8
    LD BC,4
    LDIR
    LD HL,(X32_RECORD_TEMP)
    LD DE,(X32_RECORD_TEMP+2)
    LD BC,0
    LD (X32_RECORD_TEMP),BC
    LD (X32_RECORD_TEMP+2),BC
    JP run32_push_owned

local32_glob:
    CALL sv32_retain
    RET C
    LD (LC32_HASH),HL
    LD (LC32_HASH+2),DE
    CALL sv32_clone
    JP C,local32_failed
    LD (LC32_OLD),HL
    LD (LC32_OLD+2),DE
    CALL av32_new
    JP C,local32_failed
    LD (LC32_NEW),HL
    LD (LC32_NEW+2),DE
    LD A,64
    LD (LC32_KIND),A
    JP local32_created
local32_install_glob:
    LD HL,0
    LD (LC32_HASH),HL
    LD (LC32_HASH+2),HL
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_view
    RET C
    LD DE,12
    ADD HL,DE
    PUSH HL
    CALL named32_read_id
    PUSH DE
    PUSH HL
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_view
    LD DE,12
    ADD HL,DE
    EX DE,HL
    LD HL,LC32_NEW
    LD BC,4
    LDIR
    LD HL,0
    LD (LC32_NEW),HL
    LD (LC32_NEW+2),HL
    POP HL
    POP DE
    CALL sv32_release
    POP HL
    RET
local32_restore_glob:
    LD HL,H32_VALUE
    LD DE,V32_SOURCE_ID
    LD BC,4
    LDIR
    LD HL,LC32_RESTORE_HASH
    LD DE,X32_TARGET
    LD BC,4
    LDIR
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_view
    RET C
    CALL glob32_install
    RET C
    JP local32_restored

glob32_deref:
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    LD (G32_KEY),HL
    LD (G32_KEY+2),DE
    LD A,(X32_REF_TYPE)
    OR A
    LD B,0
    JR Z,glob32_deref_index
    CP V32_AV
    LD B,1
    JR Z,glob32_deref_index
    INC B
glob32_deref_index:
    PUSH DE
    PUSH HL
    LD L,B
    LD H,0
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    POP HL
    POP DE
    CALL av32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,symbolref32_deref_value
    LD A,(X32_OP+2)
    AND 1
    JP Z,symbolref32_deref_value
    CALL sv32_new
    RET C
    LD (X32_RECORD_TEMP),HL
    LD (X32_RECORD_TEMP+2),DE
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,(G32_KEY)
    LD DE,(G32_KEY+2)
    CALL av32_set
    RET C
    LD HL,(X32_RECORD_TEMP)
    LD DE,(X32_RECORD_TEMP+2)
    JP symbolref32_deref_value

; GV+28 is a per-slot import mask. Assignment from a different package marks
; that slot; sharing the GP never shares or clears these destination flags.
G40_MASK EQU 0xC75C
hints40_glob_import:
    LD (G40_MASK),A
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_view
    RET C
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    LD (G32_RANGE),HL
    LD (G32_RANGE+2),DE
    CALL buf_length
    RET C
    LD (G32_RANGE+8),HL
    LD (G32_RANGE+10),DE
    LD HL,0
    LD (G32_RANGE+4),HL
    LD (G32_RANGE+6),HL
    LD (G32_LAST_COLON),HL
    LD (G32_LAST_COLON+2),HL
hints40_glob_scan:
    LD HL,(G32_RANGE+4)
    LD DE,(G32_RANGE+8)
    OR A
    SBC HL,DE
    LD HL,(G32_RANGE+6)
    LD DE,(G32_RANGE+10)
    SBC HL,DE
    JR NC,hints40_glob_compare
    CALL glob32_read_byte
    RET C
    CP 58
    JR NZ,hints40_glob_scan
    LD HL,G32_RANGE+4
    LD DE,G32_LAST_COLON
    LD BC,4
    LDIR
    JR hints40_glob_scan
hints40_glob_compare:
    LD HL,(X32_OP+24)
    LD DE,(X32_OP+26)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,hints40_glob_prefix
    LD HL,(G32_LAST_COLON)
    LD DE,(G32_LAST_COLON+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JR hints40_glob_mark
hints40_glob_prefix:
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,NS32_PREFIX_RANGE
    LD BC,12
    LDIR
    LD HL,(NS32_PREFIX_RANGE+8)
    LD DE,(G32_LAST_COLON)
    OR A
    SBC HL,DE
    JR NZ,hints40_glob_mark
    LD HL,(NS32_PREFIX_RANGE+10)
    LD DE,(G32_LAST_COLON+2)
    SBC HL,DE
    JR NZ,hints40_glob_mark
    LD HL,G32_RANGE
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,NS32_PREFIX_RANGE
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD DE,BF_DST_POS
    LD BC,4
    LDIR
    LD HL,G32_LAST_COLON
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_SRC_POS),HL
    LD (BF_SRC_POS+2),HL
    CALL buf_compare
    RET C
    OR A
    RET Z
hints40_glob_mark:
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_view
    RET C
    LD DE,28
    ADD HL,DE
    LD A,(G40_MASK)
    OR (HL)
    LD (HL),A
    XOR A
    RET
