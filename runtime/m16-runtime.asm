INCLUDE "m16-base.inc"
INCLUDE "m16-abi.inc"
INCLUDE "shared/scalar-runtime.inc"
m3_handlers:
    DW pp_const,pp_print,pp_padsv,pp_gvsv,pp_declare,pp_sassign
    DW pp_add,pp_subtract,pp_multiply,pp_divide,pp_positive,pp_negate
    DW pp_inc,pp_dec,pp_enter,pp_leave
    DW pp_compare,pp_compare,pp_compare,pp_compare,pp_compare,pp_compare
    DW pp_cond_expr,m3_statement_done
    DW pp_warn,pp_die
    DW pp_concat,pp_interpolate,pp_discard
    DW pp_entersub,pp_return,pp_leavesub,pp_anoncode,pp_callref
    DW pp_logic,pp_logic,pp_logic,pp_not,pp_defined,pp_compare
    DW pp_string_compare,pp_string_compare,pp_string_compare,pp_string_compare,pp_string_compare,pp_string_compare,pp_string_compare
    DW pp_select,op_next
    DW pp_array,pp_element,pp_alast,pp_mark,pp_list,pp_avref,pp_lvalue,pp_store,pp_lassign,pp_freeze,pp_apush,pp_apop
    DW pp_dup,op_next,pp_wantarray
    DW pp_loop_enter,pp_iter,pp_loop_exit,pp_loop_control
INCLUDE "shared/sv-ownership.inc"
INCLUDE "m3-values.inc"
INCLUDE "m4-values.inc"
INCLUDE "m6-values.inc"
INCLUDE "shared/string-heap.inc"
INCLUDE "shared/string-values.inc"
INCLUDE "shared/sub-runtime.inc"
INCLUDE "shared/closure-runtime.inc"
INCLUDE "shared/general-expressions-runtime.inc"
INCLUDE "shared/array-runtime.inc"
INCLUDE "../build/m16/parser-readers.inc"
INCLUDE "shared/array-context.inc"
; Dictionary pages preserve exact Bison signed16 entries.
m16_table_block:
    LD A,L
    AND 3
    PUSH AF
    SRL H
    RR L
    SRL H
    RR L
    ADD HL,DE
    LD L,(HL)
    LD H,0
    ADD HL,HL
    ADD HL,HL
    ADD HL,BC
    POP AF
    LD E,A
    LD D,0
    ADD HL,DE
    LD L,(HL)
    LD H,0
    RET
runtime_end:
