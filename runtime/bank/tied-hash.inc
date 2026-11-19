; HV+20 owns the tie object RV. Deferred hash aliases keep the HV and frozen
; key; +20 owns their last FETCH result. No field contains a CPU address.
T59_HV EQU 0xEE40
T59_KEY EQU 0xEE44
T59_VALUE EQU 0xEE48
T59_ARGS EQU 0xEE4C
T59_NAME EQU 0xEE50
T59_RESULT EQU 0xEE54
T59_OLD EQU 0xEE58
T59_MODE EQU 0xEE5C
; EE60..EE6B belongs to I/O diagnostic state.
T59_ALIAS EQU 0xEE6C
; Borrowed HV -> borrowed tie RV, zero when untied.
tie59_object:
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_HV
    JP NZ,av32_type_error
    LD DE,20
    ADD HL,DE
    JP named32_read_id
run59_tie:
    CALL run32_mark_pop
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    LD (T59_HV),HL
    LD (T59_HV+2),DE
    CALL hv32_mutable
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_PACK_BEGIN
    LD BC,8
    LDIR
    LD HL,X32_PACK_BEGIN
    CALL source32_increment
    RET C
    CALL call32_pack_arguments
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    LD (T59_HV),HL
    LD (T59_HV+2),DE
    LD HL,X32_RIGHT
    LD DE,CB59_ARGS
    LD BC,4
    LDIR
    LD HL,tie59_constructor
    LD DE,S32_BYTES
    LD BC,7
    LDIR
    LD HL,7
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD (CB59_METHOD),HL
    LD (CB59_METHOD+2),DE
    CALL callback59_method
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_RV
    JR NZ,tie59_return
    CALL object32_captured_class
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,tie59_return
    ; Reject self-ties before replacing any existing magic.
    LD HL,(S32_CACHE+8)
    LD BC,(T59_HV)
    OR A
    SBC HL,BC
    LD HL,(S32_CACHE+10)
    LD BC,(T59_HV+2)
    SBC HL,BC
    JR NZ,tie59_install
    ; Compare low words separately: SBC high alone can be zero on mismatch.
    LD HL,(S32_CACHE+8)
    LD BC,(T59_HV)
    OR A
    SBC HL,BC
    JP Z,tie59_self_error
tie59_install:
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    CALL sv32_retain
    RET C
    LD HL,(T59_HV)
    LD DE,(T59_HV+2)
    CALL sv32_view
    RET C
    LD DE,20
    ADD HL,DE
    PUSH HL
    CALL named32_read_id
    LD (T59_OLD),HL
    LD (T59_OLD+2),DE
    POP DE
    LD HL,X32_RESULT
    LD BC,4
    LDIR
    LD HL,T59_OLD
    CALL sv32_clear_owner
    RET C
tie59_return:
    ; Consume the original target and argument range after the callback.
    LD HL,X32_LIST_BEGIN
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    JP run32_push_owned
tie59_constructor:
    DB "TIEHASH"
tie59_self_error:
    LD HL,tie59_self_text
    LD BC,tie59_self_end-tie59_self_text
    JP tie59_error
tie59_self_text:
    DB "Self-ties of arrays and hashes are not supported"
tie59_self_end:
run59_tied:
    CALL run32_pop_left
    RET C
    ; Inspect the target itself, not the value reached through a scalar RV.
    ; Only HV currently owns tie magic; ordinary scalars, AVs and IO are untied.
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_HV
    JR Z,tie59_query_hash
    LD HL,0
    LD DE,0
    JR tie59_query_result
tie59_query_hash:
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL tie59_object
    RET C
tie59_query_result:
    CALL sv32_clone
    RET C
    JP run32_push_owned
run59_untie:
    ; The UNTIE callback and outstanding-reference warning are added before
    ; exposing this operation as complete. A checked error is never a no-op.
    JP run32_unported

; Copy the diagnostic before calling any other ROM group.
tie59_error:
    PUSH BC
    LD DE,U51_DIAG_BUFFER
    LDIR
    POP BC
    PUSH BC
    CALL diagnostic32_location
    CALL NC,exception32_begin_message
    POP BC
    RET C
    LD HL,U51_DIAG_BUFFER
tie59_error_text:
    LD A,(HL)
    CALL exception32_emit_byte
    RET C
    INC HL
    DEC BC
    LD A,B
    OR C
    JR NZ,tie59_error_text
    CALL diagnostic32_suffix_only
    CALL NC,exception32_end_message
    CALL NC,exception32_uncaught_die
    RET C
    LD A,MM_E_DIE
    SCF
    RET

; The ordinary HALIAS was decoded into L32_CONTAINER and H32_KEY.
tie59_alias:
    LD HL,L32_CURRENT
    LD DE,T59_ALIAS
    LD BC,4
    LDIR
    LD HL,L32_CONTAINER
    LD DE,T59_HV
    LD BC,4
    LDIR
    LD HL,H32_KEY
    LD DE,T59_KEY
    LD BC,4
    LDIR
    LD HL,(T59_HV)
    LD DE,(T59_HV+2)
    CALL tie59_object
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,tie59_alias_tied
    LD HL,(L32_CONTAINER)
    LD DE,(L32_CONTAINER+2)
    JP alias59_hash_plain
tie59_alias_tied:
    LD A,(L32_MODE)
    OR A
    JR Z,tie59_fetch
    LD HL,(T59_ALIAS)
    LD DE,(T59_ALIAS+2)
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD (L32_VIEW),HL
    POP HL
    POP DE
    RET
tie59_fetch:
    XOR A
    LD (T59_MODE),A
    CALL tie59_call
    RET C
    PUSH DE
    PUSH HL
    LD HL,T59_ALIAS
    LD DE,PS37_ALIAS
    LD BC,4
    LDIR
    POP HL
    POP DE
    JP pos37_read_cache

tie59_store:
    LD HL,V32_DEST_ID
    LD DE,T59_ALIAS
    LD BC,4
    LDIR
    LD HL,(V32_SOURCE_ID)
    LD DE,(V32_SOURCE_ID+2)
    CALL sv32_clone
    RET C
    LD (T59_VALUE),HL
    LD (T59_VALUE+2),DE
    LD HL,(T59_ALIAS)
    LD DE,(T59_ALIAS+2)
    CALL sv32_view
    JP C,tie59_failed
    LD DE,8
    ADD HL,DE
    LD DE,T59_HV
    LD BC,8
    LDIR
    LD A,1
    LD (T59_MODE),A
    CALL tie59_call
    RET C
    CALL sv32_release
    RET C
    LD HL,(T59_ALIAS)
    LD DE,(T59_ALIAS+2)
    XOR A
    RET

 ; Borrowed hash/key from run32_hash_query. Preserve ordinary HV APIs for
; internal symbol tables and for the backing hash inside user methods.
tie59_query:
    LD (T59_HV),HL
    LD (T59_HV+2),DE
    LD HL,H32_KEY
    LD DE,T59_KEY
    LD BC,4
    LDIR
    LD HL,(T59_HV)
    LD DE,(T59_HV+2)
    CALL tie59_object
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET
tie59_exists:
    CALL tie59_query
    RET C
    JR NZ,tie59_exists_magic
    LD HL,(T59_HV)
    LD DE,(T59_HV+2)
    JP hv32_exists
tie59_exists_magic:
    LD A,2
    LD (T59_MODE),A
    CALL tie59_call
    RET C
    LD (T59_RESULT),HL
    LD (T59_RESULT+2),DE
    CALL scalar32_truth
    PUSH AF
    LD HL,T59_RESULT
    CALL sv32_clear_owner
    POP AF
    RET
tie59_delete:
    CALL tie59_query
    RET C
    JR NZ,tie59_delete_magic
    LD HL,(T59_HV)
    LD DE,(T59_HV+2)
    JP hv32_delete
tie59_delete_magic:
    LD A,3
    LD (T59_MODE),A
    JP tie59_call

; MODE 0 FETCH, 1 STORE, 2 EXISTS, 3 DELETE. All methods receive scalar
; context, including STORE whose result is discarded (mg.c magic_methcall).
; T59_VALUE owns STORE's detached scalar argument, when present.
tie59_call:
    CALL av32_new
    JP C,tie59_failed
    LD (T59_ARGS),HL
    LD (T59_ARGS+2),DE
    LD HL,(T59_HV)
    LD DE,(T59_HV+2)
    CALL tie59_object
    CALL NC,tie59_append
    JP C,tie59_failed
    LD HL,(T59_KEY)
    LD DE,(T59_KEY+2)
    CALL unicode51_key_pv
    JP C,tie59_failed
    LD (T59_RESULT),HL
    LD (T59_RESULT+2),DE
    CALL tie59_append
    JP C,tie59_failed
    LD HL,T59_RESULT
    CALL sv32_clear_owner
    JP C,tie59_failed
    LD A,(T59_MODE)
    CP 1
    JR NZ,tie59_method_name
    LD HL,(T59_VALUE)
    LD DE,(T59_VALUE+2)
    CALL tie59_append
    JP C,tie59_failed
tie59_method_name:
    LD HL,tie59_methods
    LD A,(T59_MODE)
    LD B,A
tie59_method_scan:
    LD A,B
    OR A
    JR Z,tie59_method_found
    LD E,(HL)
    LD D,0
    INC HL
    ADD HL,DE
    DJNZ tie59_method_scan
tie59_method_found:
    LD C,(HL)
    LD B,0
    INC HL
    LD (S32_LOCAL_LENGTH),BC
    LD DE,S32_BYTES
    LDIR
    CALL scalar32_local_pv
    JP C,tie59_failed
    LD (T59_NAME),HL
    LD (T59_NAME+2),DE
    LD (CB59_METHOD),HL
    LD (CB59_METHOD+2),DE
    LD HL,T59_ARGS
    LD DE,CB59_ARGS
    LD BC,4
    LDIR
    CALL callback59_method
    JP C,tie59_failed
    LD (T59_RESULT),HL
    LD (T59_RESULT+2),DE
    CALL tie59_clear_inputs
    JP C,tie59_failed
    LD HL,(T59_RESULT)
    LD DE,(T59_RESULT+2)
    LD BC,0
    LD (T59_RESULT),BC
    LD (T59_RESULT+2),BC
    XOR A
    RET
tie59_append:
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,(T59_ARGS)
    LD DE,(T59_ARGS+2)
    CALL av32_length
    RET C
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    LD HL,(T59_ARGS)
    LD DE,(T59_ARGS+2)
    JP av32_set
tie59_clear_inputs:
    LD HL,T59_VALUE
    CALL sv32_clear_owner
    RET C
    LD HL,T59_ARGS
    CALL sv32_clear_owner
    RET C
    LD HL,T59_NAME
    JP sv32_clear_owner
tie59_failed:
    PUSH AF
    CALL tie59_clear_inputs
    LD HL,T59_RESULT
    CALL sv32_clear_owner
    POP AF
    SCF
    RET
tie59_methods:
    DB 5,"FETCH",5,"STORE",6,"EXISTS",6,"DELETE"

; Release can remap the value window. Reacquire the dropping descriptor.
tie59_release_hv:
    LD DE,20
    JR tie59_release_field
tie59_release_alias:
    LD DE,20
tie59_release_field:
    ADD HL,DE
    CALL sv32_clear_owner
    RET C
    LD HL,(V32_DROPPING)
    LD DE,(V32_DROPPING+2)
    JP sv32_raw_view
