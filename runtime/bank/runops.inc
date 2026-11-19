; Managed OP execution. The handler table contains CPU addresses local to this
; code pair; OP records hold kind IDs and managed edges, never CPU pointers.
; exec32_run takes a context ID, restores the caller's window C and returns
; A=0/NC or a kernel error/C. OP handlers update X32_NEXT and return status.
; A copied OP survives helpers remapping OP/value windows. Four owned operand
; slots are cleared after each handler and on failure, independently of SP.
X32_EVALUATING EQU 0xC018
; Unlike EVALUATING (also used by destruction), this denotes an optional
; compiler evaluation whose diagnostics must abandon the fold silently.
X56_FOLDING EQU 0xC019
exec32_run:
    ; Public boundary: save stack window and active state. The inner runtime
    ; restores C before this wrapper restores window 8 and the previous flag.
    PUSH DE
    PUSH HL
    LD A,(ST32_ACTIVE)
    PUSH AF
    IN A,(0x90)
    LD L,A
    IN A,(0x91)
    LD H,A
    PUSH HL
    ; Recover input identity while keeping the boundary state on CPU SP.
    LD HL,4
    ADD HL,SP
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    EX DE,HL
    LD D,B
    LD E,C
    CALL exec32_run_inner
    PUSH AF
    POP BC
    POP HL
    LD A,L
    OUT (0x90),A
    LD A,H
    OUT (0x91),A
    POP AF
    LD (ST32_ACTIVE),A
    POP HL
    POP DE
    PUSH BC
    POP AF
    RET
exec32_run_inner:
    PUSH IX
    PUSH IY
    PUSH DE
    PUSH HL
    CALL exec32_mapping
    EX (SP),HL
    POP BC
    POP DE
    PUSH BC
    CALL exec32_view
    JP C,exec32_run_restore
    LD A,(X32_BUSY)
    OR A
    JP NZ,exec32_run_busy
    LD A,(X32_ERRNO)
    OR A
    JP NZ,exec32_prior_error
    INC A
    LD (X32_BUSY),A
    XOR A
    LD (X32_ERRNO),A
    CALL named32_prepare
    JP C,run32_failed
    CALL stack32_enter
run32_next:
    LD HL,(X32_NEXT)
    LD DE,(X32_NEXT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,run32_done
    LD (X32_CURRENT),HL
    LD (X32_CURRENT+2),DE
    LD HL,X32_UNIT_ID
    LD DE,U32_OWNER
    LD BC,4
    LDIR
    LD HL,(X32_CURRENT)
    LD DE,(X32_CURRENT+2)
    CALL unit32_execution_op
    JR C,run32_failed
    ; unit32_execution_op returns the window9 view it has already validated.
    LD DE,X32_OP
    LD BC,32
    LDIR
    LD HL,X32_OP+4
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    LD A,(X32_CURRENT+2)
    OUT (0xF8),A
    LD A,(X32_CURRENT+3)
    OUT (0xF9),A
    LD A,(X32_CURRENT)
    OUT (0xF3),A
    LD A,(X32_CURRENT+1)
    OUT (0xF4),A
    LD HL,(X32_OP)
    LD A,H
    OR A
    JR NZ,run32_bad_op
    LD A,L
    OR A
    JR Z,run32_bad_op
    CP 174
    JR NC,run32_bad_op
    DEC A
    LD L,A
    ADD HL,HL
    LD DE,run32_handlers
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    XOR A
    LD (IS34_DIRTY),A
    LD (IS34_CHECK),A
    CALL run32_dispatch
    JR C,run32_failed
    LD A,(IS34_DIRTY)
    OR A
    CALL NZ,inheritance34_validate
    JR C,run32_failed
    CALL run32_cleanup
    JR C,run32_failed
    LD HL,(X32_REQUEST)
    LD DE,(X32_REQUEST+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,run32_next
    XOR A
    LD (X32_BUSY),A
    LD A,5
    OR A
    JP exec32_run_restore
run32_dispatch:
    JP (HL)
run32_done:
    CALL loop32_done
    JR C,run32_failed
    CALL call32_calls_done
    JR C,run32_failed
    LD A,(X32_EVALUATING)
    OR A
    CALL Z,phase32_statement
    JR C,run32_failed
    CALL run32_marks_done
    JR C,run32_failed
    CALL run32_scopes_done
    JR C,run32_failed
    CALL local32_restore_all
    JR C,run32_failed
    XOR A
    JR run32_return
run32_bad_op:
    LD A,MM_E_OP
run32_failed:
    LD (X32_ERRNO),A
    LD HL,0
    LD (I49_CAST_OP),HL
    LD (I49_CAST_OP+2),HL
    LD (WN41_OP),HL
    LD (WN41_OP+2),HL
    CALL run32_cleanup
    CALL exception32_runtime_error
    JR C,run32_catch_error
    LD A,(HK32_RUNTIME_PENDING)
    OR A
    JR Z,run32_try_catch
    XOR A
    LD (HK32_RUNTIME_PENDING),A
    JP run32_next
run32_try_catch:
    CALL exception32_catch
    JR C,run32_catch_error
    OR A
    JP NZ,run32_next
    LD A,(X32_ERRNO)
    JR run32_return
run32_catch_error:
    LD (X32_ERRNO),A
run32_return:
    LD B,A
    XOR A
    LD (X32_BUSY),A
    LD A,B
    OR A
    JR Z,exec32_run_restore
    SCF
exec32_run_restore:
    PUSH AF
    POP BC
    POP HL
    CALL exec32_map
    PUSH BC
    POP AF
    POP IY
    POP IX
    RET
exec32_run_busy:
    LD A,MM_E_BUSY
exec32_prior_error:
    SCF
    JR exec32_run_restore

; Per-OP owner cleanup. Most slots are empty for most OPs, and clearing an
; empty slot still pays the full CALL round trip through sv32_clear_owner
; into sv32_release. Test the stored ID inline and call only when nonzero.
; Nonempty slots keep the identical release path, order and carry contract;
; no owner is retained or released differently.
run32_cleanup:
    ; Empty optional owners need no ROM call. The warning mode is reset
    ; even when its target is empty, just as warning42_clear would do.
    LD HL,(AZ42_SAVED)
    LD A,H
    OR L
    LD HL,(AZ42_SAVED+2)
    OR H
    OR L
    JR Z,run55_cleanup_warning
    CALL alast42_clear_saved
    RET C
run55_cleanup_warning:
    XOR A
    LD (WN42_MODE),A
    LD HL,(WN42_TARGET)
    LD A,H
    OR L
    LD HL,(WN42_TARGET+2)
    OR H
    OR L
    JR Z,run55_cleanup_slice
    CALL warning42_clear
    RET C
run55_cleanup_slice:
    LD HL,(X32_SLICE_BASE)
    LD A,H
    OR L
    LD HL,(X32_SLICE_BASE+2)
    OR H
    OR L
    JR Z,run32_cleanup_slice_input
    LD HL,X32_SLICE_BASE
    CALL run32_clear_owner
    RET C
run32_cleanup_slice_input:
    LD HL,(X32_SLICE_INPUT)
    LD A,H
    OR L
    LD HL,(X32_SLICE_INPUT+2)
    OR H
    OR L
    JR Z,run32_cleanup_values
    LD HL,X32_SLICE_INPUT
    CALL run32_clear_owner
    RET C
run32_cleanup_values:
    LD HL,(X32_LEFT)
    LD A,H
    OR L
    LD HL,(X32_LEFT+2)
    OR H
    OR L
    JR Z,run32_cleanup_right
    LD HL,X32_LEFT
    CALL run32_clear_owner
    RET C
run32_cleanup_right:
    LD HL,(X32_RIGHT)
    LD A,H
    OR L
    LD HL,(X32_RIGHT+2)
    OR H
    OR L
    JR Z,run32_cleanup_result
    LD HL,X32_RIGHT
    CALL run32_clear_owner
    RET C
run32_cleanup_result:
    LD HL,(X32_RESULT)
    LD A,H
    OR L
    LD HL,(X32_RESULT+2)
    OR H
    OR L
    JR Z,run32_cleanup_extra
    LD HL,X32_RESULT
    CALL run32_clear_owner
    RET C
run32_cleanup_extra:
    LD HL,(X32_EXTRA)
    LD A,H
    OR L
    LD HL,(X32_EXTRA+2)
    OR H
    OR L
    JR Z,run32_cleanup_record_temp
    LD HL,X32_EXTRA
    CALL run32_clear_owner
    RET C
run32_cleanup_record_temp:
    LD HL,(X32_RECORD_TEMP)
    LD A,H
    OR L
    LD HL,(X32_RECORD_TEMP+2)
    OR H
    OR L
    RET Z
    LD HL,X32_RECORD_TEMP
run32_clear_owner:
    JP sv32_clear_owner
run32_floor:
    LD HL,X32_FLOOR
    LD DE,ST32_FLOOR
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    RET
run32_pop:
    CALL run32_floor
    JP stack32_pop
run32_pop_left:
    CALL run32_pop
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    RET
run32_pop_right:
    CALL run32_pop
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    RET
run32_push_borrowed:
    LD (ST32_VALUE),HL
    LD (ST32_VALUE+2),DE
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    JP stack32_push
run32_push_owned:
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD (ST32_VALUE),HL
    LD (ST32_VALUE+2),DE
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL stack32_push_owned
    RET C
    LD HL,0
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),HL
    XOR A
    RET
run32_number:
    JP run32_integer_temporary
run32_boolean:
    OR A
    LD BC,0
    LD A,129
    JR Z,run32_boolean_new
    INC C
    DEC A
run32_boolean_new:
    PUSH AF
    CALL sv32_make_iv
    POP BC
    RET C
    PUSH DE
    PUSH HL
    PUSH BC
    CALL sv32_view
    POP BC
    INC HL
    LD (HL),B
    POP HL
    POP DE
    JP run32_push_owned
run32_statement:
    CALL run32_floor
    CALL av32_length
    RET C
    LD BC,(X32_FLOOR)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    JR NZ,run32_stack_remains
    EX DE,HL
    LD BC,(X32_FLOOR+2)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    RET Z
run32_stack_remains:
    LD A,MM_E_STACK_REMAINS
    SCF
    RET
run32_noop:
    XOR A
    RET
run32_unported:
    LD A,MM_E_OP
    SCF
    RET

; The remaining entries are rejected while the language migration is in
; progress. The B4 phase cannot complete until all current OPs are connected.
run32_handlers:
    DW run32_const,run32_print,run32_gate_variable,run32_gate_variable,run32_gate_declare,run32_gate_assign
    DW run32_arithmetic,run32_arithmetic,run32_arithmetic,run32_arithmetic,run32_unary,run32_unary
    DW run32_gate_update,run32_gate_update,run32_gate_enter,run32_gate_leave,run32_compare,run32_compare
    DW run32_compare,run32_compare,run32_compare,run32_compare,run32_gate_cond,run32_statement
    DW run32_gate_warn,run32_gate_die,run32_concat,run32_gate_interpolate,run32_discard,run32_gate_entersub
    DW run32_gate_return,run32_gate_leavesub,run32_gate_anoncode,run32_gate_callref,run32_logic,run32_logic
    DW run32_logic,run32_not,run32_defined,run32_compare,run32_string_compare,run32_string_compare
    DW run32_string_compare,run32_string_compare,run32_string_compare,run32_string_compare,run32_string_compare,run32_select
    DW run32_noop,run32_array,run32_element,run32_alast,run32_mark,run32_list
    DW run32_avref,run32_lvalue,run32_store,run32_lassign,run32_freeze,run32_apush
    DW run32_apop,run32_dup,run32_noop,run32_gate_wantarray,run32_gate_loop_enter,run32_gate_iter
    DW run32_gate_loop_exit,run32_gate_loop_control,run42_gate_hash,run42_gate_helem,run42_gate_hvref,run42_gate_hash
    DW run42_gate_hash,run42_gate_exists,run42_gate_delete,run32_gate_rv2sv,run32_gate_rv2av,run32_gate_rv2hv
    DW run32_gate_refgen,run32_gate_anonav,run32_gate_anonhv,run32_ref,run32_gate_aindex,run32_gate_hindex
    DW run32_gate_coderef,run32_gate_rexists,run32_gate_rdelete,run32_length,run32_gate_index,run32_gate_substr
    DW run32_gate_string_join,run32_gate_list_enter,run32_gate_list_step,run32_gate_list_capture

; The indirect dispatch target must live in the current code pair. These
; local tail stubs are linked to ordinary resident-gate calls, so handlers
; in other ROM pairs never expose a mapped CPU address in a managed OP.
    DW run32_unported,run32_gate_glob,run32_gate_bless,run32_gate_method,run32_gate_caller,run32_gate_require

    DW run32_gate_eval,run32_gate_endeval,run32_gate_phase
    DW run32_gate_do_capture,run32_gate_do,run32_gate_do_leave
    DW run32_gate_slice,run32_gate_slice,run32_gate_slice,run32_gate_slice_base,run32_gate_repeat
    DW run32_gate_range
    DW run32_gate_flip
    DW run32_gate_flop
    DW run32_gate_byte_binary,run32_gate_byte_binary,run32_gate_byte_binary
    DW run32_gate_byte_not,run32_gate_byte_shift,run32_gate_byte_shift
    DW run32_gate_ord,run32_gate_chr,run32_gate_vec,run32_gate_sprintf,run32_gate_pack,run32_gate_unpack
    DW run32_gate_dynamic_coderef,run32_gate_amp_call,run32_gate_goto,run32_gate_glob_slot,run32_gate_defined_code
    DW run36_gate_qr,run36_gate_match,run32_noop,run37_gate_pos,run37_gate_split,run37_gate_substitute,run37_gate_substitute_continue,run37_gate_translate,run38_gate_eval
    DW run42_gate_rand,run42_gate_srand
    DW run46_gate_file,run46_gate_file,run46_gate_file,run46_gate_file,run46_gate_file,run46_gate_file,run46_gate_file,run46_gate_file
    DW run47_gate_readline,run47_gate_select
    DW run58_gate_fileno,run46_gate_file,run59_gate_label,run59_gate_goto_label
    DW run59_gate_tie,run59_gate_tied,run59_gate_untie
    DW run59_gate_chomp
    DW run59_gate_undef_code,run59_gate_time,run59_gate_sleep
    DW run59_gate_uc,run59_gate_reverse,run59_gate_exit,run59_gate_alarm,run59_gate_uc
    DW run59_gate_chomp
    DW run59_gate_xor,run59_gate_alarm,run59_gate_uc,run59_gate_uc
run59_gate_xor:
    JP xor59_run
run59_gate_alarm:
    LD A,MM_E_UNSUPPORTED
    SCF
    RET
run59_gate_exit:
    JP exit59_run
run59_gate_reverse:
    JP reverse59_run
run59_gate_uc:
    JP upper59_run
run59_gate_chomp:
    JP chomp59_run
run59_gate_tie:
    JP run59_tie
run59_gate_tied:
    JP run59_tied
run59_gate_untie:
    JP run59_untie
run59_gate_label:
    JP label59_run
run59_gate_goto_label:
    JP run32_unported
run58_gate_fileno:
    JP io58_fileno
run42_gate_rand:
    JP random42_rand
run42_gate_srand:
    JP random42_srand
run38_gate_eval:
    JP run38_eval
run37_gate_translate:
    JP run37_translate
run37_gate_substitute:
    JP run37_substitute
run37_gate_substitute_continue:
    JP run37_substitute_continue
run37_gate_split:
    JP run37_split
run37_gate_pos:
    JP run37_pos
run36_gate_qr:
    JP run36_qr
run36_gate_match:
    JP run36_match
run46_gate_file:
    JP run46_file

run32_gate_byte_binary:
    JP byte32_binary
run32_gate_byte_not:
    JP byte32_not
run32_gate_byte_shift:
    JP byte32_shift_run
run32_gate_ord:
    JP byte32_ord
run32_gate_chr:
    JP byte32_chr
run32_gate_vec:
    JP vec32_run
run32_gate_sprintf:
    JP sprintf32_run
run32_gate_pack:
    JP pack32_run
run32_gate_dynamic_coderef:
    JP symbolref32_coderef
run32_gate_amp_call:
    JP run32_callref
run32_gate_defined_code:
    JP symbolref32_defined_code
run32_gate_glob_slot:
    JP glob32_slot
run32_gate_goto:
    JP forward32_run
run32_gate_unpack:
    JP unpack32_run
run32_gate_range:
    JP flip32_range
run32_gate_flip:
    JP flip32_left
run32_gate_flop:
    JP flip32_right
run32_gate_repeat:
    JP repeat32_run
run32_gate_slice_base:
    JP slice32_base
run32_gate_slice:
    JP slice32_run
run32_gate_do_capture:
    JP do32_capture
run32_gate_do:
    JP exception32_enter
run32_gate_do_leave:
    JP do32_leave
run32_gate_phase:
    JP run32_phase
run32_gate_eval:
    JP exception32_enter
run32_gate_endeval:
    JP exception32_leave
run32_gate_rv2sv:
    JP run32_rv2sv
run32_gate_rv2av:
    JP run32_rv2av
run32_gate_rv2hv:
    JP run32_rv2hv
run32_gate_refgen:
    JP run32_refgen
run32_gate_anonav:
    JP run32_anonav
run32_gate_anonhv:
    JP run32_anonhv
run32_gate_aindex:
    JP run32_aindex
run32_gate_hindex:
    JP run32_hindex
run32_gate_rexists:
    JP run32_rexists
run32_gate_rdelete:
    JP run32_rdelete
run32_gate_interpolate:
    JP run32_interpolate
run32_gate_string_join:
    JP run32_string_join
run32_gate_index:
    JP run32_index
run32_gate_substr:
    JP run32_substr

run32_gate_callref:
    JP run32_callref
run32_gate_return:
    JP run32_returnop
run32_gate_leavesub:
    JP run32_leavesub
run32_gate_wantarray:
    JP run32_wantarray

run32_gate_cond:
    JP run32_cond

run32_gate_anoncode:
    JP run32_anoncode

run32_gate_entersub:
    JP run32_entersub
run32_gate_coderef:
    JP run32_coderef

run32_gate_warn:
    JP run32_warn
run32_gate_die:
    JP run32_die
run32_gate_loop_enter:
    JP run32_loop_enter
run32_gate_iter:
    JP run32_iter
run32_gate_loop_exit:
    JP run32_loop_exit
run32_gate_loop_control:
    JP run32_loop_control
run32_gate_list_enter:
    JP run32_list_enter
run32_gate_list_step:
    JP run32_list_step
run32_gate_list_capture:
    JP run32_list_capture
run32_gate_assign:
    JP run32_assign
run32_gate_declare:
    JP run32_declare
run32_gate_enter:
    JP run32_enter
run32_gate_leave:
    JP run32_leave
run32_gate_update:
    JP run32_update
run32_gate_variable:
    JP run32_variable

run32_gate_glob:
    JP run32_glob

run32_gate_bless:
    JP run32_bless
run32_gate_method:
    JP run32_method
run32_gate_caller:
    JP run32_caller

run32_gate_require:
    JP run32_require

run42_gate_hash:
    JP run32_hash

run42_gate_helem:
    JP run32_helem

run42_gate_hvref:
    JP run32_hvref

run42_gate_exists:
    JP run32_exists

run42_gate_delete:
    JP run32_delete

run47_gate_readline:
    JP run47_readline
run47_gate_select:
    JP run47_select

run59_gate_undef_code:
    JP undef59_run

run59_gate_time:
    JP clock59_run

run59_gate_sleep:
    JP sleep59_run
