; Detailed caller fields describe the callee, not the suspended parent.
; Frame+44 borrows its function from the active CV (or a younger frame).
caller32_details:
    LD A,(OB32_FRAME+60)
    CP 5
    JP Z,caller32_eval_name
    CP 4
    JP Z,caller32_phase_name
    LD A,(OB32_FRAME+60)
    CP 1
    JR Z,caller32_eval_name
    CP 3
    JR Z,caller32_eval_name
    LD HL,(OB32_FRAME+44)
    LD DE,(OB32_FRAME+46)
    CALL function32_read
    RET C
    LD HL,(FN32_CACHE+4)
    LD DE,(FN32_CACHE+6)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,caller32_anon_name
    CALL caller32_named_name
    JR caller32_name_ready
caller32_anon_name:
    LD HL,(FN32_CACHE+48)
    LD DE,(FN32_CACHE+50)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,caller32_anon_main
    CALL sv32_clone
    JR caller32_anon_package
caller32_anon_main:
    CALL object32_main
caller32_anon_package:
    RET C
    LD (OB32_TEMP),HL
    LD (OB32_TEMP+2),DE
    LD HL,caller32_anon_suffix
    LD BC,10
    CALL caller32_literal
    RET C
    LD (OB32_TEXT),HL
    LD (OB32_TEXT+2),DE
    LD (P32_OTHER),HL
    LD (P32_OTHER+2),DE
    LD HL,(OB32_TEMP)
    LD DE,(OB32_TEMP+2)
    CALL pv32_concat
    RET C
    LD (OB32_RESULT),HL
    LD (OB32_RESULT+2),DE
    CALL caller32_clear_parts
    JR caller32_name_ready
caller32_eval_name:
    LD HL,caller32_eval_text
    LD BC,6
caller32_literal_name:
    CALL caller32_literal
caller32_name_ready:
    RET C
    CALL run32_push_owned
    RET C
    LD A,(OB32_FRAME+62)
    LD C,A
    LD B,0
    CALL sv32_make_iv
    RET C
    LD A,(OB32_FRAME+62)
    OR A
    JR NZ,caller32_hasargs_ready
    LD A,(OB32_FRAME+60)
    OR A
    JR NZ,caller32_hasargs_ready
    ; An ampersand call uses the canonical false; eval/require use IV zero.
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    INC HL
    LD (HL),1
    POP HL
caller32_hasargs_ready:
    CALL run32_push_owned
    RET C
    LD A,(OB32_FRAME+61)
    OR A
    JR Z,caller32_void
    CP 2
    JR Z,caller32_list
    LD HL,caller32_eval_text
    LD BC,0
    CALL caller32_literal
    JR caller32_want_ready
caller32_list:
    LD BC,1
    CALL sv32_make_iv
    JR caller32_want_ready
caller32_void:
    CALL sv32_new
caller32_want_ready:
    RET C
    CALL run32_push_owned
    RET C
    LD A,(OB32_FRAME+60)
    CP 3
    JR Z,caller32_require
    LD A,(OB32_FRAME+35)
    BIT 6,A
    JR NZ,caller38_eval_text
    CALL caller32_undef
    RET C
    CALL caller32_undef
    RET C
    JR caller32_hints
caller32_require:
    LD HL,(OB32_FRAME+44)
    LD DE,(OB32_FRAME+46)
    CALL sv32_clone
    RET C
    CALL run32_push_owned
    RET C
    LD BC,1
    CALL sv32_make_iv
    RET C
    CALL run32_push_owned
    RET C
    JR caller32_hints
caller38_eval_text:
    LD HL,(OB32_FRAME+44)
    LD DE,(OB32_FRAME+46)
    CALL sv32_clone
    RET C
    CALL run32_push_owned
    RET C
    CALL caller32_undef
    RET C
CR40_HINT_HASH EQU 0xCC9C
caller32_hints:
    LD HL,0
    LD (CR40_HINT_HASH),HL
    LD (CR40_HINT_HASH+2),HL
    LD (CR41_WARNING),HL
    LD (CR41_WARNING+2),HL
    LD HL,(OB32_FRAME+52)
    LD DE,(OB32_FRAME+54)
    LD A,(OB32_FRAME+60)
    CP 4
    JR NC,caller40_hint_location
    CALL op32_view
    RET C
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
caller40_hint_location:
    LD A,H
    OR L
    OR D
    OR E
    JR Z,caller40_hints_zero
    CALL location32_view
    RET C
    LD DE,24
    ADD HL,DE
    PUSH HL
    CALL named32_read_id
    LD (CR40_HINT_HASH),HL
    LD (CR40_HINT_HASH+2),DE
    POP HL
    LD DE,-4
    ADD HL,DE
    PUSH HL
    CALL named32_read_id
    LD (CR41_WARNING),HL
    LD (CR41_WARNING+2),DE
    POP HL
    LD DE,-4
    ADD HL,DE
    CALL named32_read_id
    JR caller32_hints_ready
caller40_hints_zero:
    LD HL,0
    LD DE,0
caller32_hints_ready:
    CALL n39_from_u32
    CALL n39_make
    RET C
    CALL run32_push_owned
    RET C
    LD HL,(CR41_WARNING)
    LD DE,(CR41_WARNING+2)
    CALL warning41_copy
    RET C
    CALL run32_push_owned
    RET C
    LD HL,(CR40_HINT_HASH)
    LD DE,(CR40_HINT_HASH+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,caller32_undef
    XOR A
    CALL hints40_hash_clone
    RET C
    LD (OB32_TEMP),HL
    LD (OB32_TEMP+2),DE
    CALL sv32_make_rv
    RET C
    PUSH DE
    PUSH HL
    LD HL,OB32_TEMP
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    JP run32_push_owned
caller32_undef:
    CALL sv32_new
    RET C
    JP run32_push_owned
caller32_literal:
    LD (S32_LOCAL_LENGTH),BC
    LD DE,S32_BYTES
    LD A,B
    OR C
    JR Z,caller32_literal_ready
    LDIR
caller32_literal_ready:
    JP scalar32_local_pv
caller32_eval_text:
    DB "(eval)"
caller32_anon_text:
    DB "main::__ANON__"

; Namespace lookup omits main:: in its canonical keys. caller exposes the
; Perl spelling. Qualified names already contain a colon and are unchanged.
caller32_named_name:
    LD (OB32_TARGET),HL
    LD (OB32_TARGET+2),DE
    CALL sv32_make_pv
    RET C
    LD (OB32_TEXT),HL
    LD (OB32_TEXT+2),DE
    LD HL,0
    LD (OB32_INDEX),HL
    LD (OB32_INDEX+2),HL
caller32_name_scan:
    LD HL,(OB32_TARGET)
    LD DE,(OB32_TARGET+2)
    CALL buf_length
    RET C
    LD BC,(OB32_INDEX)
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    EX DE,HL
    LD DE,(OB32_INDEX+2)
    SBC HL,DE
    LD A,H
    OR L
    OR B
    OR C
    JR Z,caller32_main_prefix
    LD HL,OB32_INDEX
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(OB32_TARGET)
    LD DE,(OB32_TARGET+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    LD A,(HL)
    CP 58
    JR Z,caller32_named_ready
    LD HL,OB32_INDEX
    CALL call32_increment
    JR caller32_name_scan
caller32_main_prefix:
    LD HL,caller32_main_prefix_text
    LD BC,6
    CALL caller32_literal
    RET C
    LD (OB32_TEMP),HL
    LD (OB32_TEMP+2),DE
    PUSH DE
    PUSH HL
    LD HL,OB32_TEXT
    LD DE,P32_OTHER
    LD BC,4
    LDIR
    POP HL
    POP DE
    CALL pv32_concat
    RET C
    LD (OB32_RESULT),HL
    LD (OB32_RESULT+2),DE
caller32_clear_parts:
    LD HL,OB32_TEXT
    CALL sv32_clear_owner
    RET C
    LD HL,OB32_TEMP
    CALL sv32_clear_owner
    RET C
    LD HL,OB32_RESULT
    LD DE,OB32_TEXT
    LD BC,4
    LDIR
    LD HL,0
    LD (OB32_RESULT),HL
    LD (OB32_RESULT+2),HL
caller32_named_ready:
    LD HL,(OB32_TEXT)
    LD DE,(OB32_TEXT+2)
    LD BC,0
    LD (OB32_TEXT),BC
    LD (OB32_TEXT+2),BC
    OR A
    RET
caller32_main_prefix_text:
    DB "main::"
caller32_anon_suffix:
    DB "::__ANON__"

; Phase calls have a real callee frame but no ordinary CALL OP at shutdown.
; Normalize them to the same source fields as synthetic use/phase boundaries.
caller32_prepare_frame:
    LD A,(OB32_FRAME+60)
    OR A
    RET NZ
    LD HL,(OB32_FRAME+44)
    LD DE,(OB32_FRAME+46)
    CALL function32_read
    RET C
    LD A,(FN32_CACHE+52)
    OR A
    RET Z
    LD (OB32_FRAME+63),A
    LD A,4
    LD (OB32_FRAME+60),A
    LD HL,FN32_CACHE+48
    LD DE,OB32_FRAME+44
    LD BC,4
    LDIR
    LD HL,FN32_CACHE+36
    LD DE,OB32_FRAME+52
    LD BC,4
    LDIR
    XOR A
    RET
caller32_synthetic_source:
    LD HL,OB32_FRAME+52
    LD DE,OB32_KEY
    LD BC,4
    LDIR
    LD HL,(OB32_FRAME+44)
    LD DE,(OB32_FRAME+46)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,object32_caller_main
    JP object32_caller_push_package
caller32_phase_name:
    LD HL,(OB32_FRAME+44)
    LD DE,(OB32_FRAME+46)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,caller32_phase_main
    CALL sv32_clone
    JR caller32_phase_package
caller32_phase_main:
    CALL object32_main
caller32_phase_package:
    RET C
    LD (OB32_TEMP),HL
    LD (OB32_TEMP+2),DE
    LD A,(OB32_FRAME+63)
    LD HL,caller32_phase_names
caller32_phase_find:
    DEC A
    JR Z,caller32_phase_found
    LD E,(HL)
    LD D,0
    INC HL
    ADD HL,DE
    JR caller32_phase_find
caller32_phase_found:
    LD C,(HL)
    LD B,0
    INC HL
    CALL caller32_literal
    RET C
    LD (OB32_TEXT),HL
    LD (OB32_TEXT+2),DE
    LD (P32_OTHER),HL
    LD (P32_OTHER+2),DE
    LD HL,(OB32_TEMP)
    LD DE,(OB32_TEMP+2)
    CALL pv32_concat
    RET C
    LD (OB32_RESULT),HL
    LD (OB32_RESULT+2),DE
    CALL caller32_clear_parts
    JP caller32_name_ready
caller32_phase_names:
    DB 7,"::BEGIN",11,"::UNITCHECK",7,"::CHECK",6,"::INIT",5,"::END"

X32_USE_LOCATION EQU 0xCC78
X32_USE_PACKAGE EQU 0xCC7C
X32_USE_UNIT EQU 0xCC80
; Called once when use/no starts its compile-time execution fragment.
caller32_use_begin:
    CALL exec32_mapping
    PUSH HL
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    CALL compile32_view
    JP C,caller32_mapping_return
    LD A,(CC32_PHASE_EVENT)
    OR A
    JR NZ,caller32_use_skip
    LD HL,CC32_USE_LOCATION
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,NS32_PACKAGE
    LD BC,4
    LDIR
    LD HL,CC32_UNIT_ID
    LD BC,4
    LDIR
    POP HL
    CALL exec32_map
    LD HL,VC_ITEM
    LD DE,X32_USE_LOCATION
    LD BC,12
    LDIR
    XOR A
    RET
caller32_use_skip:
    XOR A
    JP caller32_mapping_return
; DE:HL depth remaining after the real call frames. A=1 returns a synthetic
; row in VC_ITEM; A=0 returns depth after consuming the virtual boundaries.
caller32_boundary:
    PUSH DE
    PUSH HL
    LD HL,VC_ITEM
    LD DE,VC_ITEM+1
    LD BC,63
    LD (HL),0
    LDIR
    LD HL,X32_UNIT_ID
    LD DE,VC_ITEM+4
    LD BC,4
    LDIR
    LD HL,(X32_USE_LOCATION)
    LD DE,(X32_USE_LOCATION+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,caller32_boundary_phase
    LD HL,X32_USE_UNIT
    LD DE,VC_ITEM+4
    LD BC,4
    LDIR
    LD HL,X32_USE_LOCATION
    LD DE,VC_ITEM+52
    LD BC,4
    LDIR
    LD HL,X32_USE_PACKAGE
    LD DE,VC_ITEM+44
    LD BC,4
    LDIR
    LD A,1
    LD (VC_ITEM+63),A
    POP HL
    POP DE
    LD A,H
    OR L
    OR D
    OR E
    JR Z,caller32_boundary_begin
    CALL caller32_depth_decrement
    JR caller32_boundary_eval
caller32_boundary_phase:
    LD HL,(X32_PHASE_VALUE)
    LD DE,(X32_PHASE_VALUE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,caller32_boundary_none
    CALL sv32_view
    CALL sv32_payload_id
    CALL sv32_view
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    CALL function32_read
    LD HL,FN32_CACHE+48
    LD DE,VC_ITEM+44
    LD BC,4
    LDIR
    LD HL,FN32_CACHE+36
    LD DE,VC_ITEM+52
    LD BC,4
    LDIR
    LD A,(FN32_CACHE+52)
    LD (VC_ITEM+63),A
    POP HL
    POP DE
caller32_boundary_eval:
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,caller32_boundary_consumed
    LD A,5
    LD (VC_ITEM+60),A
    JR caller32_boundary_found
caller32_boundary_begin:
    LD A,4
    LD (VC_ITEM+60),A
    LD A,1
    LD (VC_ITEM+62),A
caller32_boundary_found:
    LD A,1
    OR A
    RET
caller32_boundary_none:
    POP HL
    POP DE
    XOR A
    RET
caller32_boundary_consumed:
    CALL caller32_depth_decrement
    XOR A
    RET
caller32_depth_decrement:
    LD A,H
    OR L
    DEC HL
    RET NZ
    DEC DE
    RET

caller32_mapping_return:
    PUSH AF
    POP BC
    POP HL
    CALL exec32_map
    PUSH BC
    POP AF
    RET
