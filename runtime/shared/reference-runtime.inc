; RV payload is an owned SV ID. Copying an RV retains the referent.
m18_retain_rv:
    CALL m18_payload
    CALL sv_retain
    JP pv_owner_done
m18_release_rv:
    CALL m18_payload
    CALL sv_release
    JP pv_owner_done
m18_payload:
    INC HL
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    RET
pp_refgen:
    CALL pop_sv
m18_wrap_owned:
    PUSH HL
    CALL sv_alloc
    PUSH HL
    CALL resolve_sv_raw
    LD (HL),SV_RV
    INC HL
    INC HL
    POP BC
    POP DE
    LD (HL),E
    INC HL
    LD (HL),D
    LD H,B
    LD L,C
    CALL push_owned_sv
    JP op_next
pp_rv2sv:
    LD A,SV_UNDEF
    CALL m18_deref_value
    CALL resolve_sv
    LD A,(HL)
    CP SV_AV
    JP Z,m18_error_reference
    CP SV_HV
    JP Z,m18_error_reference
    JP op_next
pp_rv2av:
    LD A,SV_AV
    CALL m18_deref_value
    BIT 0,(IX+1)
    JP NZ,op_next
    CALL pop_sv
    PUSH HL
    CALL m14_av_read
    CALL m15_list_context
    CALL NZ,m14_av_list
    CALL m15_list_context
    JR NZ,m18_container_done
    LD HL,(AV_LENGTH)
    CALL m3_push_number
    JR m18_container_done
pp_rv2hv:
    LD A,SV_HV
    CALL m18_deref_value
    BIT 0,(IX+1)
    JP NZ,op_next
    CALL pop_sv
    PUSH HL
    LD (REF_CONTAINER),HL
    LD A,(IX+10)
    LD (HASH_MODE),A
    CALL m14_av_read
    CALL m15_list_context
    CALL NZ,m17_hash_list
    CALL m15_list_context
    JR NZ,m18_container_done
    LD HL,(AV_LENGTH)
    SRL H
    RR L
    CALL m3_push_number
m18_container_done:
    POP HL
    CALL sv_release
    JP op_next
; Pop RV storage, autovivify undef, verify referent type, push referent owner.
; A=required AV/HV or zero for scalar. No symbolic references.
m18_deref_value:
    LD (REF_TYPE),A
    CALL pop_sv
    PUSH HL
    CALL resolve_sv
    LD A,(HL)
    OR A
    JR NZ,m18_deref_present
    POP HL
    PUSH HL
    CALL m15_writable
    CALL resolve_sv_raw
    PUSH HL
    CALL sv_alloc
    PUSH HL
    CALL resolve_sv_raw
    LD A,(REF_TYPE)
    LD (HL),A
    POP DE
    POP HL
    LD (HL),SV_RV
    INC HL
    INC HL
    LD (HL),E
    INC HL
    LD (HL),D
    DEC HL
    DEC HL
    DEC HL
m18_deref_present:
    ; Newly vivified path must check the stored tag, not allocation scratch A.
    LD A,(HL)
    CP SV_RV
    JP NZ,m18_error_reference
    CALL m18_payload
    PUSH HL
    CALL resolve_sv
    LD A,(REF_TYPE)
    OR A
    JR Z,m18_deref_typed
    CP (HL)
    JP NZ,m18_error_reference
m18_deref_typed:
    POP HL
    CALL push_sv
    POP HL
    CALL sv_release
    ; Return referent ID, borrowed from the value stack.
    LD HL,(VALUE_SP)
    DEC HL
    LD D,(HL)
    DEC HL
    LD E,(HL)
    EX DE,HL
    RET
pp_aindex:
    LD BC,pp_element
    JR m18_index_runtime
pp_hindex:
    LD BC,pp_helem
    JR m18_index_runtime
pp_rexists:
    LD BC,pp_exists
    JR m18_index_runtime
pp_rdelete:
    LD BC,pp_delete
m18_index_runtime:
    PUSH BC
    CALL pop_sv
    PUSH HL
    CALL pop_sv
    LD (REF_CONTAINER),HL
    POP DE
    POP BC
    PUSH HL
    EX DE,HL
    CALL push_owned_sv
    LD H,B
    LD L,C
    CALL call_handler
    JP m18_container_done
m18_indirect_container:
    LD HL,(REF_CONTAINER)
    JP m14_av_read
pp_anonav:
    LD A,SV_AV
    JR m18_anon_runtime
pp_anonhv:
    LD A,SV_HV
m18_anon_runtime:
    PUSH AF
    CALL sv_alloc
    PUSH HL
    CALL resolve_sv_raw
    POP BC
    POP AF
    LD (HL),A
    PUSH BC
    CALL m14_mark_push
    POP HL
    PUSH HL
    CALL push_sv
    CALL pp_lassign
    CALL pop_sv
    CALL sv_release
    POP HL
    JP m18_wrap_owned
pp_coderef:
    LD L,(IX+10)
    LD H,(IX+11)
    CALL m11_function_address
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    LD A,H
    OR L
    JP Z,m11_undefined
    CALL m12_unit_address
    LD DE,6
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    ; CODE payload is a code-object buffer, not a dynamic SV.
    PUSH HL
    CALL sv_alloc
    PUSH HL
    CALL resolve_sv_raw
    LD (HL),SV_CODE
    INC HL
    INC HL
    POP BC
    POP DE
    LD (HL),E
    INC HL
    LD (HL),D
    DEC HL
    DEC HL
    DEC HL
    CALL pv_retain_value
    LD H,B
    LD L,C
    CALL push_owned_sv
    JP op_next
; ref returns type text; references to scalar slots containing RV/CODE are REF.
pp_ref:
    CALL pop_sv
    PUSH HL
    CALL resolve_sv
    CALL m18_ref_name
    PUSH BC
    PUSH HL
    CALL pv_alloc
    POP DE
    POP BC
    PUSH BC
    PUSH HL
    EX DE,HL
    LD A,B
    OR C
    JR Z,m18_ref_text_copied
    LDIR
m18_ref_text_copied:
    CALL sv_alloc
    PUSH HL
    CALL resolve_sv_raw
    LD (HL),SV_PV
    INC HL
    INC HL
    POP BC
    POP DE
    CALL m11_write_word
    POP DE
    CALL m11_write_word
    LD H,B
    LD L,C
    CALL push_owned_sv
    POP HL
    CALL sv_release
    JP op_next
m18_ref_name:
    LD A,(HL)
    CP SV_CODE
    LD BC,4
    JR Z,m18_name_code
    CP SV_RV
    JR Z,m18_name_referent
    LD BC,0
    LD HL,m18_name_scalar_text
    RET
m18_name_referent:
    CALL m18_payload
    CALL resolve_sv_raw
    LD A,(HL)
    LD BC,6
    LD DE,m19_name_lvalue
    CP SV_SUBSTR
    JR Z,m18_name_done
    LD A,(HL)
    CP SV_AV
    LD BC,5
    LD DE,m18_name_array_text
    JR Z,m18_name_done
    CP SV_HV
    LD BC,4
    LD DE,m18_name_hash_text
    JR Z,m18_name_done
    CP SV_RV
    JR Z,m18_name_ref
    CP SV_CODE
    JR Z,m18_name_ref
    LD BC,6
    LD DE,m18_name_scalar_text
    JR m18_name_done
m18_name_ref:
    LD BC,3
    LD DE,m18_name_ref_text
m18_name_done:
    EX DE,HL
    RET
m18_name_code:
    LD HL,m18_name_code_text
    RET
m18_name_scalar_text: DB "SCALAR"
m18_name_array_text: DB "ARRAY"
m18_name_hash_text: DB "HASH"
m18_name_ref_text: DB "REF"
m18_name_code_text: DB "CODE"
; Stringification exposes a resident address only for observation, as CODE does.
m18_rv_view:
    PUSH HL
    CALL m18_payload
    CALL resolve_sv_raw
    EX DE,HL
    POP HL
    PUSH DE
    CALL m18_ref_name
    PUSH BC
    LD DE,CODE_TEXT
    LDIR
    LD HL,m18_ref_suffix
    LD BC,9
    LDIR
    POP BC
    LD HL,CODE_TEXT
    ADD HL,BC
    LD DE,3
    ADD HL,DE
    POP DE
    LD A,D
    CALL m12_hex_byte
    LD A,E
    CALL m12_hex_byte
    LD HL,CODE_TEXT
    LD A,C
    ADD A,8
    LD C,A
    RET
m18_print_rv:
    CALL m18_rv_view
    JP print_bytes
m18_warn_rv:
    CALL m18_rv_view
    JP m6_bytes
m18_ref_suffix: DB "(0x0000)",0

m18_error_reference:
    LD A,E_TYPE
    LD HL,m18_msg_reference
    JP m2_fail
m18_msg_reference: DB "Z80 reference type error",0

m19_name_lvalue: DB "LVALUE"
