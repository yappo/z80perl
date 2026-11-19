; Reference operands keep stable SV identity; autovivification receives
; writable scalar storage only for expressions that can represent it.
semantic32_refgen:
CALL semantic32_second
RET C
; scalar(EXPR) is an explicit single-value reference target, including
; temporary range results. Preserve aliases inside it using argument mode;
; do not treat the expression itself as an assignment destination.
LD HL,(CC32_SEM+8)
LD DE,(CC32_SEM+10)
CALL op32_view
RET C
LD A,(HL)
CP 63
JR NZ,semantic32_refgen_lvalue
LD DE,8
ADD HL,DE
CALL named32_read_id
LD A,6
CALL context32_set
JR semantic32_refgen_ready
semantic32_refgen_lvalue:
; Reference generation accepts temporary values as well as lvalues.
LD A,32
CALL context32_sem
semantic32_refgen_ready:
RET C
LD A,79
JP semantic32_reference_append
semantic32_ref:
CALL semantic32_second
RET C
JR semantic59_ref_ready
semantic32_59_ref_default:
CALL semantic32_default
RET C
semantic59_ref_ready:
LD A,82
JP semantic32_reference_append
semantic32_deref:
LD (CC32_COLLECTION_KIND),A
CALL semantic32_second
RET C
JR semantic32_deref_loaded
semantic32_reference_base:
LD (CC32_COLLECTION_KIND),A
CALL semantic32_first
RET C
CALL semantic32_vivify
RET C
LD A,(CC32_COLLECTION_KIND)
CALL semantic32_setup
CALL code42_constant_deref
RET C
OR A
JR Z,semantic42_reference_base_namespace
CALL semantic32_append
RET C
JR semantic42_reference_base_mark
semantic42_reference_base_namespace:
CALL semantic42_deref_namespace
RET C
JR semantic42_reference_base_mark
; ${EXPR}[index] / ${EXPR}{key}: EXPR names the AV/HV, not a
; scalar containing another reference. Use the existing RV2AV/RV2HV path.
semantic32_deref_base:
LD (CC32_COLLECTION_KIND),A
CALL semantic32_second
RET C
semantic32_reference_base_loaded:
CALL semantic32_deref_loaded
RET C
semantic42_reference_base_mark:
LD HL,(CC32_SEM+8)
LD DE,(CC32_SEM+10)
CALL op32_view
RET C
INC HL
INC HL
SET 0,(HL)
XOR A
RET
semantic32_deref_loaded:
CALL semantic32_vivify
RET C
LD A,(CC32_COLLECTION_KIND)
semantic32_reference_append:
CALL semantic32_setup
LD A,(CC32_NODE)
CP 76
JP C,semantic32_append
CP 79
JP NC,semantic32_append
semantic42_deref_namespace:
; Dynamic names are resolved in the package where the expression occurs.
LD HL,NS32_PREFIX
LD DE,CC32_NODE+24
LD BC,4
LDIR
JP semantic32_append
semantic32_vivify:
LD HL,(CC32_SEM+8)
LD DE,(CC32_SEM+10)
CALL op32_view
RET C
LD A,(HL)
CP 3
JP Z,semantic32_scalar_lvalue
CP 4
JP Z,semantic32_scalar_lvalue
CP 51
JP Z,semantic32_scalar_lvalue
CP 70
JP Z,semantic32_scalar_lvalue
CP 83
JP Z,semantic32_scalar_lvalue
CP 84
JP Z,semantic32_scalar_lvalue
CP 123
JP Z,semantic32_scalar_lvalue
CP 90
JP Z,semantic32_scalar_lvalue
XOR A
RET
semantic32_reference_index:
LD (CC32_COLLECTION_KIND),A
CALL semantic32_first
RET C
LD HL,1
CALL semantic32_right
RET C
LD HL,CC32_RIGHT
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_SEM+4)
LD DE,(CC32_SEM+4+2)
LD A,4
CALL semantic32_edge
RET C
LD HL,CC32_RIGHT+8
LD DE,CC32_EDGE_VALUE
LD BC,4
LDIR
LD HL,(CC32_SEM+8)
LD DE,(CC32_SEM+8+2)
LD A,12
CALL semantic32_edge
RET C
LD HL,CC32_RIGHT+4
LD DE,CC32_SEM+4
LD BC,4
LDIR
LD A,(CC32_COLLECTION_KIND)
CALL semantic32_setup
LD A,128
LD (CC32_NODE+2),A
JP semantic32_append
semantic32_anonymous_collection:
LD (CC32_COLLECTION_KIND),A
CALL semantic32_second
RET C
; The opening delimiter is the location of the generated collection and
; wrappers, including the empty form. Existing element OPs keep their lines.
CALL semantic32_first_location
RET C
LD HL,(CC32_SEM+8)
LD DE,(CC32_SEM+10)
LD A,H
OR L
OR D
OR E
CALL Z,semantic32_empty
RET C
LD A,3
CALL context32_sem
RET C
CALL semantic32_prepend_mark
RET C
LD A,59
CALL semantic32_setup
CALL semantic32_append
RET C
LD A,(CC32_COLLECTION_KIND)
JP semantic32_reference_append

; $#{$ref} uses the same AV binding as an indirect element.
semantic32_last_indirect:
    LD A,77
    CALL semantic32_deref
    RET C
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    INC HL
    INC HL
    SET 0,(HL)
    LD A,52
    CALL semantic32_setup
    LD A,128
    LD (CC32_NODE+2),A
    JP semantic32_append
semantic32_last_local:
    CALL semantic32_first
    RET C
    JP semantic32_lvalue
