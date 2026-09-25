INCLUDE "m10-base.inc"
INCLUDE "m10-abi.inc"
INCLUDE "shared/scalar-runtime.inc"
m3_handlers:
    DW pp_const,pp_print,pp_padsv,pp_gvsv,pp_declare,pp_sassign
    DW pp_add,pp_subtract,pp_multiply,pp_divide,pp_positive,pp_negate
    DW pp_inc,pp_dec,pp_enter,pp_leave
    DW pp_compare,pp_compare,pp_compare,pp_compare,pp_compare,pp_compare
    DW pp_cond_expr,m3_statement_done
    DW pp_warn,pp_die
    DW pp_concat,pp_interpolate,pp_discard
INCLUDE "shared/sv-ownership.inc"
INCLUDE "m3-values.inc"
INCLUDE "m4-values.inc"
INCLUDE "m6-values.inc"
INCLUDE "shared/string-heap.inc"
INCLUDE "shared/string-values.inc"
runtime_end:
