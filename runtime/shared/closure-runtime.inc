; Unit records: parent:u8, anonymous:u8, entry:u16, root:u16, named CV:u16.
m12_unit_address:
    LD A,H
    OR L
    JP Z,error_op
    PUSH HL
    LD DE,(UNIT_COUNT)
    OR A
    SBC HL,DE
    JP C,m12_unit_valid
    JP NZ,error_op
m12_unit_valid:
    POP HL
    DEC HL
    LD DE,UNIT_BASE
    JP m3_sv_address
; Code payload: unit:u16, capture-count:u16, (binding:u16, SV:u16)*.
; Uses the same first-fit heap as PVs. The block count owns code objects.
m12_init:
    LD HL,UNIT_BASE
    LD DE,UNIT_BASE+1
    LD BC,SEED_END-UNIT_BASE-1
    LD (HL),0
    LDIR
    LD HL,M12_STATE_BASE
    LD DE,M12_STATE_BASE+1
    LD BC,M12_STATE_END-M12_STATE_BASE-1
    LD (HL),0
    LDIR
    RET
; After parsing, materialize only the final named definitions.
m12_prepare_named:
    CALL fold_clear_units
    LD HL,FUNC_BASE
    LD BC,(FUNC_COUNT)
m12_prepare_loop:
    LD A,B
    OR C
    JP Z,m12_prepare_main
    PUSH BC
    PUSH HL
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD A,D
    OR E
    JP Z,m12_prepare_next
    LD (CODE_UNIT),DE
    LD A,1
    LD (CODE_MODE),A
    CALL m12_new_code
    PUSH HL
    LD HL,(CODE_UNIT)
    CALL m12_unit_address
    LD DE,6
    ADD HL,DE
    POP DE
    CALL m11_write_word
m12_prepare_next:
    POP HL
    LD DE,8
    ADD HL,DE
    POP BC
    DEC BC
    JP m12_prepare_loop
m12_prepare_main:
    LD HL,PAD_BASE
    LD DE,SEED_BASE
    LD BC,(PAD_COUNT)
m12_main_seed_loop:
    LD A,B
    OR C
    RET Z
    PUSH BC
    PUSH DE
    PUSH HL
    LD BC,7
    ADD HL,BC
    LD A,(HL)
    OR A
    JP NZ,m12_main_seed_next
    POP HL
    PUSH HL
    LD BC,4
    ADD HL,BC
    LD A,(DE)
    LD (HL),A
    XOR A
    LD (DE),A
    INC DE
    INC HL
    LD A,(DE)
    LD (HL),A
    XOR A
    LD (DE),A
m12_main_seed_next:
    POP HL
    LD BC,8
    ADD HL,BC
    POP DE
    INC DE
    INC DE
    POP BC
    DEC BC
    JP m12_main_seed_loop
; Shared capture table iterator. Carry=end, otherwise HL=binding ID.
m12_scan_init:
    LD HL,CAPTURE_BASE
    LD (CAP_CURSOR),HL
    LD HL,(CAPTURE_COUNT)
    LD (CAP_REMAIN),HL
    RET
m12_scan_next:
    LD HL,(CAP_REMAIN)
    LD A,H
    OR L
    JP Z,m12_scan_end
    DEC HL
    LD (CAP_REMAIN),HL
    LD HL,(CAP_CURSOR)
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD (CAP_CURSOR),HL
    LD HL,(CODE_UNIT)
    OR A
    SBC HL,DE
    JP NZ,m12_scan_next
    LD H,B
    LD L,C
    OR A
    RET
m12_scan_end:
    SCF
    RET
m12_new_code:
    CALL m12_scan_init
    LD HL,0
    LD (CODE_COUNT),HL
m12_count_captures:
    CALL m12_scan_next
    JP C,m12_captures_counted
    LD HL,(CODE_COUNT)
    INC HL
    LD (CODE_COUNT),HL
    JP m12_count_captures
m12_captures_counted:
    LD HL,(CODE_COUNT)
    ADD HL,HL
    ADD HL,HL
    LD BC,4
    ADD HL,BC
    LD B,H
    LD C,L
    CALL pv_alloc
    LD (CODE_PTR),HL
    LD DE,(CODE_UNIT)
    CALL m11_write_word
    LD DE,(CODE_COUNT)
    CALL m11_write_word
    LD (CODE_DEST),HL
    CALL m12_scan_init
m12_capture_values:
    CALL m12_scan_next
    JP C,m12_code_ready
    LD (CAP_BIND),HL
    CALL m12_capture_value
    PUSH HL
    LD HL,(CODE_DEST)
    LD DE,(CAP_BIND)
    CALL m11_write_word
    POP DE
    CALL m11_write_word
    LD (CODE_DEST),HL
    JP m12_capture_values
m12_code_ready:
    LD HL,(CODE_LIVE)
    INC HL
    LD (CODE_LIVE),HL
    PUSH HL
    LD DE,(CODE_HIGH_WATER)
    OR A
    SBC HL,DE
    POP HL
    JP C,m12_code_peak_ready
    LD (CODE_HIGH_WATER),HL
m12_code_peak_ready:
    LD HL,(CODE_PTR)
    RET
; Get one owned captured SV. Named definitions use first-activation seeds;
; anonymous definitions use the actual current binding, including captures.
m12_capture_value:
    LD A,(CODE_MODE)
    OR A
    JP Z,m12_capture_current
    CALL binding_slot
    LD DE,3
    ADD HL,DE
    LD A,(HL)
    OR A
    JP Z,m12_capture_seed
    LD L,A
    LD H,0
    CALL m12_unit_address
    INC HL
    LD A,(HL)
    OR A
    AND 1
    ; Named sub inside an anonymous prototype does not capture its instances.
    JP NZ,sv_alloc
m12_capture_seed:
    LD HL,(CAP_BIND)
    LD DE,257
    OR A
    SBC HL,DE
    ADD HL,HL
    LD DE,SEED_BASE
    ADD HL,DE
    PUSH HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD A,D
    OR E
    JP NZ,m12_seed_exists
    CALL sv_alloc
    EX DE,HL
m12_seed_exists:
    POP HL
    LD (HL),E
    INC HL
    LD (HL),D
    EX DE,HL
    JP sv_retain
m12_capture_current:
    LD HL,(CAP_BIND)
    CALL m3_target_id
    LD HL,(ASSIGN_TARGET)
    JP sv_retain
pp_anoncode:
    LD L,(IX+10)
    LD H,(IX+11)
    LD (CODE_UNIT),HL
    XOR A
    LD (CODE_MODE),A
    CALL m12_new_code
    PUSH HL
    CALL sv_alloc
    PUSH HL
    CALL resolve_sv
    LD (HL),SV_CODE
    INC HL
    INC HL
    POP BC
    POP DE
    CALL m11_write_word
    LD H,B
    LD L,C
    CALL push_owned_sv
    JP op_next
pp_callref:
    CALL m15_code_argument
    PUSH HL
    CALL resolve_sv
    LD A,(HL)
    OR A
    JP Z,m12_error_undef_ref
    CP SV_CODE
    JP NZ,m12_error_symbolic
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL m12_cv_retain
    LD (CALL_CODE),HL
    POP HL
    CALL sv_release
    JP m12_enter_code
; HL=pad SV cell. Move its owned ID to the save stack, preserve BC and HL.
m12_save_pad:
    PUSH BC
    PUSH HL
    LD B,H
    LD C,L
    LD HL,(PAD_SAVE_SP)
    LD DE,PAD_SAVE_END
    OR A
    SBC HL,DE
    JP NC,m11_error_pad_save
    LD HL,(PAD_SAVE_SP)
    LD D,B
    LD E,C
    CALL m11_write_word
    EX DE,HL
    LD C,(HL)
    LD (HL),0
    INC HL
    LD B,(HL)
    LD (HL),0
    EX DE,HL
    LD D,B
    LD E,C
    CALL m11_write_word
    LD (PAD_SAVE_SP),HL
    LD DE,(PAD_SAVE_HIGH_WATER)
    PUSH HL
    OR A
    SBC HL,DE
    POP HL
    JP C,m12_save_done
    LD (PAD_SAVE_HIGH_WATER),HL
m12_save_done:
    POP HL
    POP BC
    RET
m12_install_captures:
    LD HL,(CALL_CODE)
    INC HL
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
m12_install_loop:
    LD A,B
    OR C
    RET Z
    PUSH BC
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH HL
    EX DE,HL
    CALL binding_slot
    CALL m12_save_pad
    EX DE,HL
    POP HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    PUSH HL
    EX DE,HL
    LD (HL),C
    INC HL
    LD (HL),B
    LD H,B
    LD L,C
    CALL sv_retain
    POP HL
    POP BC
    DEC BC
    JP m12_install_loop
; Direct code ownership operations preserve BC,DE,HL,IX.
m12_cv_retain:
    PUSH BC
    PUSH DE
    PUSH HL
    CALL pv_header
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC DE
    LD A,D
    OR E
    JP Z,sv_error_refcount
    LD (HL),D
    DEC HL
    LD (HL),E
    JP pv_owner_done
m12_release_code_value:
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL m12_cv_release
    JP pv_owner_done
m12_cv_release:
    PUSH BC
    PUSH DE
    PUSH HL
    ; Acyclic destruction may cascade. Stop before crossing the CPU stack.
    LD HL,0
    ADD HL,SP
    LD DE,CPU_STACK_MIN+128
    OR A
    SBC HL,DE
    JP C,error_cpu_stack
    POP HL
    PUSH HL
    CALL pv_header
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    DEC DE
    LD (HL),D
    DEC HL
    LD (HL),E
    LD A,D
    OR E
    JP NZ,pv_owner_done
    INC HL
    INC HL
    PUSH HL
    LD HL,(HEAP_USED)
    OR A
    SBC HL,BC
    LD (HEAP_USED),HL
    LD HL,(HEAP_LIVE)
    DEC HL
    LD (HEAP_LIVE),HL
    LD HL,(CODE_LIVE)
    DEC HL
    LD (CODE_LIVE),HL
    POP HL
    INC HL
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
m12_release_capture_loop:
    LD A,B
    OR C
    JP Z,m12_release_finished
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH HL
    PUSH BC
    EX DE,HL
    CALL sv_release
    POP BC
    POP HL
    DEC BC
    JP m12_release_capture_loop
m12_release_finished:
    CALL pv_coalesce
    JP pv_owner_done
m12_error_undef_ref:
    LD A,E_CODE_UNDEF
    LD HL,m12_msg_undef_ref
    JP m2_fail
m12_error_symbolic:
    LD A,E_CODE_SYMBOLIC
    LD HL,m12_msg_symbolic
    JP m2_fail
m12_msg_undef_ref: DB "Can't use an undefined value as a subroutine reference",0
m12_msg_symbolic: DB "Z80 unsupported symbolic subroutine reference",0
m12_print_code:
    CALL m12_code_view
    JP print_bytes
m12_warn_code:
    CALL m12_code_view
    JP m6_bytes
; Perl-like reference text, with the resident Z80 code-object address.
m12_code_view:
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    PUSH DE
    LD HL,m12_code_label
    LD DE,CODE_TEXT
    LD BC,12
    LDIR
    POP DE
    LD HL,CODE_TEXT+7
    LD A,D
    CALL m12_hex_byte
    LD A,E
    CALL m12_hex_byte
    LD HL,CODE_TEXT
    LD BC,12
    RET
m12_hex_byte:
    PUSH AF
    RRCA
    RRCA
    RRCA
    RRCA
    CALL m12_hex_digit
    POP AF
m12_hex_digit:
    AND 15
    ADD A,48
    CP 58
    JP C,m12_hex_store
    ADD A,39
m12_hex_store:
    LD (HL),A
    INC HL
    RET
m12_code_label: DB "CODE(0x0000)"
