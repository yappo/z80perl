semantic32_rand:
    LD A,141
    LD HL,1
    JR semantic42_random_arg
semantic32_rand_call:
    LD A,141
    LD HL,2
    JR semantic42_random_arg
semantic32_srand:
    LD A,142
    LD HL,1
    JR semantic42_random_arg
semantic32_srand_call:
    LD A,142
    LD HL,2
semantic42_random_arg:
    LD (CC32_COLLECTION_KIND),A
    CALL semantic32_rhs
    RET C
    XOR A
    CALL context32_sem
    RET C
    LD A,(CC32_COLLECTION_KIND)
    CALL semantic32_setup
    LD HL,1
    LD (CC32_NODE+16),HL
    JP semantic32_append
semantic32_rand_empty:
    LD A,141
    JR semantic42_random_empty
semantic32_srand_empty:
    LD A,142
semantic42_random_empty:
    LD (CC32_COLLECTION_KIND),A
    CALL semantic32_first
    RET C
    LD A,(CC32_COLLECTION_KIND)
    CALL semantic32_setup
    JP semantic32_leaf
