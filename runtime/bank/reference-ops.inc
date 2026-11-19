; RVs own managed SV IDs. Never retain a value-page pointer across a helper.
; LEFT owns the popped reference storage; RIGHT/RESULT own unpublished
; autovivification allocations until the storage acquires its own owner.
X32_REF_TYPE EQU 0xC114

run32_refgen:
    CALL run32_pop_left
    RET C
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_ALIAS
    JR Z,run32_refgen_element
    CP V32_HALIAS
    JR Z,run32_refgen_element
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    JR run32_refgen_value
run32_refgen_element:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    LD A,1
    CALL alias32_resolve
    RET C
run32_refgen_value:
    CALL sv32_make_rv
    RET C
    JP run32_push_owned

run32_rv2sv:
    XOR A
    JR run32_deref
run32_rv2av:
    LD A,V32_AV
    JR run32_deref
run32_rv2hv:
    LD A,V32_HV
run32_deref:
    LD (X32_REF_TYPE),A
    CALL run32_pop_left
    RET C
    LD A,(X32_OP+3)
    BIT 5,A
    JP NZ,code42_deref_bound
    XOR A
    CALL alias32_resolve
    RET C
    LD (X32_TARGET),HL
    LD (X32_TARGET+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    OR A
    JR NZ,run32_deref_present
    LD A,(X32_OP+2)
    AND 1
    CALL Z,hints40_refs_deref
    RET C
    ; Reading an undefined whole array/hash produces undef (or an empty
    ; list), without vivification. Arrow access and collection lvalues set
    ; bit 0 and require a real container. Scalar dereference vivifies.
    LD A,(X32_REF_TYPE)
    OR A
    JR Z,run32_deref_vivify
    LD A,(X32_OP+2)
    AND 1
    JR NZ,run32_deref_vivify
    CALL run32_list_context
    RET C
    JR NZ,run32_deref_empty
    LD HL,0
    LD DE,0
    JP run32_push_borrowed
run32_deref_empty:
    XOR A
    RET
run32_deref_vivify:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    LD A,1
    CALL alias32_resolve
    RET C
    LD (X32_TARGET),HL
    LD (X32_TARGET+2),DE
    LD A,(X32_REF_TYPE)
    CP V32_AV
    JR Z,run32_vivify_array
    CP V32_HV
    JR Z,run32_vivify_hash
    CALL sv32_new
    JR run32_vivify_ready
run32_vivify_array:
    CALL av32_new
    JR run32_vivify_ready
run32_vivify_hash:
    CALL hv32_new
run32_vivify_ready:
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    CALL sv32_make_rv
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD (V32_SOURCE_ID),HL
    LD (V32_SOURCE_ID+2),DE
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_assign
    RET C
    LD HL,X32_RESULT
    CALL run32_clear_owner
    RET C
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_view
    RET C
run32_deref_present:
    LD A,(HL)
    CP V32_GV
    JP Z,glob32_deref
    CP V32_RV
    JP NZ,symbolref32_deref
    LD A,(X32_OP+2)
    AND 16
    JP NZ,symbolref32_local_reference_error
    CALL sv32_payload_id
    LD (X32_CONTAINER),HL
    LD (X32_CONTAINER+2),DE
    CALL sv32_view
    RET C
run32_deref_container:
    LD A,(X32_REF_TYPE)
    OR A
    JR Z,run32_deref_scalar
    CP (HL)
    JP NZ,av32_type_error
    LD (X32_CONTAINER_TYPE),A
    LD A,(X32_OP+2)
    AND 1
    JP NZ,run32_avref_push
    CALL run32_array_length
    RET C
    CALL run32_list_context
    RET C
    JP Z,run32_array_number
    LD HL,X32_VALUES
    LD DE,X32_ENUM_STACK
    LD BC,4
    LDIR
    LD A,(X32_REF_TYPE)
    CP V32_AV
    JP Z,run32_array_enumerate
    LD A,(X32_OP+16)
    CP 3
    JP NC,run32_binding_bad
    LD (X32_HASH_MODE),A
    JP run32_hash_enumerate
run32_deref_scalar:
    CP V32_HALIAS
    JP Z,run32_avref_push
    LD A,(HL)
    CP V32_HELEM
    JP Z,run32_avref_push
    CP V32_GLOBAL_PHASE
    JP Z,run32_avref_push
    CP V32_STATUS
    JP Z,run32_avref_push
    CP V32_ERRSTATE
    JP Z,run32_avref_push
    CP V32_WARNING
    JP Z,run32_avref_push
    CP V32_HINT
    JP Z,run32_avref_push
    CP V32_ALAST
    JP Z,run32_avref_push
    CP V32_POS
    JP Z,run32_avref_push
    CP V32_CAPTURE
    JP Z,run32_avref_push
    CP V32_SUBSTR
    JP Z,run32_avref_push
    ; A CV, AV or HV is not a scalar referent. Another RV is a scalar.
    CALL sv32_scalar_tag
    RET C
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    JP run59_push_writable

; The operand ID is borrowed from a live pad, element or scalar reference.
; RECORD_TEMP owns the fresh referent until dispatch cleanup. The temporary
; RV is released after assignment on both the success and the failure path.
run59_vivify_operand:
    LD (X32_TARGET),HL
    LD (X32_TARGET+2),DE
    XOR A
    CALL alias32_resolve
    RET C
    CALL sv32_view
    RET C
    LD A,(HL)
    OR A
    JR NZ,run59_vivified
    LD A,(X32_OP+3)
    AND 3
    CP 2
    JR Z,run59_new_array
    JR NC,run59_new_hash
    CALL sv32_new
    JR run59_new_referent
run59_new_array:
    CALL av32_new
    JR run59_new_referent
run59_new_hash:
    CALL hv32_new
run59_new_referent:
    RET C
    LD (X32_RECORD_TEMP),HL
    LD (X32_RECORD_TEMP+2),DE
    CALL sv32_make_rv
    RET C
    PUSH DE
    PUSH HL
    LD (V32_SOURCE_ID),HL
    LD (V32_SOURCE_ID+2),DE
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    LD A,1
    CALL alias32_resolve
    CALL NC,sv32_assign
    POP HL
    POP DE
    PUSH AF
    CALL sv32_release
    POP BC
    RET C
    PUSH BC
    POP AF
    RET C
run59_vivified:
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    JP run32_push_borrowed

; The parser places container then index on the value stack. Reuse the
; existing element handlers with an indirect-container flag in the copied
; OP cache only; the immutable unit-owned OP remains unchanged.
run32_aindex:
    LD HL,X32_OP+2
    SET 7,(HL)
    JP run32_element
run32_hindex:
    LD HL,X32_OP+2
    SET 7,(HL)
    JP run32_helem
run32_rexists:
    LD HL,X32_OP+2
    SET 7,(HL)
    JP run32_exists
run32_rdelete:
    LD HL,X32_OP+2
    SET 7,(HL)
    JP run32_delete

run32_anonav:
    CALL run32_mark_pop
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_PACK_BEGIN
    LD BC,8
    LDIR
    LD A,1
    LD (X32_PACK_CLONE),A
    CALL run32_pack
    RET C
    JR run32_anon_result
run32_anonhv:
    CALL run32_mark_pop
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_ASSIGN_RHS
    LD BC,4
    LDIR
    LD HL,X32_LIST_END
    LD DE,X32_ASSIGN_RHS_END
    LD BC,4
    LDIR
    LD A,1
    LD (X32_PACK_CLONE),A
    CALL run32_build_hash
    RET C
run32_anon_result:
    LD HL,X32_LIST_BEGIN
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    CALL sv32_make_rv
    RET C
    JP run32_push_owned
