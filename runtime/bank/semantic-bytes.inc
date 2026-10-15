semantic32_ord:
    LD A,121
    JP semantic32_unary
semantic32_chr:
    LD A,122
    JP semantic32_unary
semantic32_ord_call:
    LD HL,2
    LD A,121
    JR semantic32_byte_call
semantic32_chr_call:
    LD HL,2
    LD A,122
semantic32_byte_call:
    LD (CC32_COLLECTION_KIND),A
    CALL semantic32_rhs
    RET C
    XOR A
    CALL context32_sem
    RET C
    LD A,(CC32_COLLECTION_KIND)
    JP semantic32_reference_append
semantic32_ord_default:
    LD A,121
    JR semantic32_byte_default
semantic32_chr_default:
    LD A,122
semantic32_byte_default:
    LD (CC32_COLLECTION_KIND),A
    CALL semantic32_default
    RET C
    LD A,(CC32_COLLECTION_KIND)
    JP semantic32_reference_append
semantic32_vec:
    LD HL,1
    JR semantic32_vec_args
semantic32_vec_call:
    LD HL,2
semantic32_vec_args:
    CALL semantic32_rhs
    RET C
    LD HL,(CC32_SEM+12)
    LD DE,3
    OR A
    SBC HL,DE
    JP NZ,semantic32_syntax
    LD HL,(CC32_SEM+14)
    LD A,H
    OR L
    JP NZ,semantic32_syntax
    LD A,123
    JP semantic32_reference_append
semantic32_sprintf:
    LD HL,1
    LD A,124
    JR semantic32_bytes_list
semantic32_sprintf_call:
    LD HL,2
    LD A,124
    JR semantic32_bytes_list
semantic32_pack:
    LD HL,1
    LD A,125
    JR semantic32_bytes_list
semantic32_pack_call:
    LD HL,2
    LD A,125
semantic32_bytes_list:
    LD (CC32_COLLECTION_KIND),A
    CALL semantic32_rhs
    RET C
    LD A,3
    CALL context32_sem
    RET C
    CALL semantic32_prepend_mark
    RET C
    LD A,(CC32_COLLECTION_KIND)
    JP semantic32_reference_append
semantic32_unpack:
    LD HL,1
    JR semantic32_unpack_args
semantic32_unpack_call:
    LD HL,2
semantic32_unpack_args:
    CALL semantic32_rhs
    RET C
    LD HL,(CC32_SEM+12)
    LD DE,2
    OR A
    SBC HL,DE
    JP NZ,semantic32_syntax
    LD A,126
    JP semantic32_reference_append
