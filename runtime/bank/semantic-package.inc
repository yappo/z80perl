semantic32_package_statement:
    LD HL,1
    CALL compile32_rhs
    RET C
    LD HL,(CC32_FRAME+4)
    LD DE,(CC32_FRAME+6)
    CALL namespace32_set
    CALL NC,package34_declare
    RET C
    JP semantic32_clear
semantic32_package_enter:
    CALL semantic32_scope_enter
    RET C
    ; package name is two frames before this empty action: name, '{'.
    LD HL,2
    CALL compile32_previous
    RET C
    LD HL,(CC32_FRAME+4)
    LD DE,(CC32_FRAME+6)
    CALL namespace32_set
    RET C
    JP package34_declare
semantic32_package_block:
    LD HL,5
    LD (CC32_BLOCK_CLOSE),HL
    LD HL,3
    CALL compile32_rhs
    RET C
    LD HL,CC32_FRAME+4
    LD DE,CC32_BLOCK_SCOPE
    LD BC,4
    LDIR
    LD HL,4
    CALL semantic32_rhs
    RET C
    LD HL,CC32_SEM
    LD DE,CC32_BLOCK_BODY
    LD BC,28
    LDIR
    LD HL,2
    CALL compile32_rhs
    RET C
    LD HL,CC32_FRAME+20
    LD DE,CC32_SEM+16
    LD BC,4
    LDIR
    JP semantic32_block_loaded
semantic32_our_scalar:
    LD A,4
    LD B,0
    JR semantic32_our_item
semantic32_our_array:
    LD A,50
    LD B,2
    JR semantic32_our_item
semantic32_our_hash:
    LD A,69
    LD B,4
semantic32_our_item:
    LD (CC32_COLLECTION_KIND),A
    LD A,B
    LD (CC32_COLLECTION_SIGIL),A
    CALL semantic32_first
    RET C
    LD HL,(CC32_SEM)
    LD DE,(CC32_SEM+2)
    LD A,(CC32_COLLECTION_SIGIL)
    CALL symbol32_our
    RET C
    LD A,(CC32_COLLECTION_KIND)
    CALL semantic32_setup
    LD HL,CC32_SYMBOL_BINDING
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    JP semantic32_leaf
semantic32_our_list:
    LD HL,2
    CALL semantic32_rhs
    RET C
    JP semantic32_wrap_list
