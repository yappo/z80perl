; Managed traversal scratch borrows OP IDs. It does not own graph records.
; Execution cycles are never followed: only child/sibling edges form a tree.
CC32_TREE_CACHE EQU 0xC2A0
CC32_TREE_WORK EQU 0xC2C0
CC32_TREE_ID EQU 0xC2C4
CC32_TREE_COUNT EQU 0xC2C8
CC32_TREE_ERROR EQU 0xC2CC

tree32_destroy:
    LD HL,(CC32_TREE_WORK)
    LD DE,(CC32_TREE_WORK+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP vec_delete
tree32_push:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD (VC_ITEM),HL
    LD (VC_ITEM+2),DE
    LD HL,(CC32_TREE_WORK)
    LD DE,(CC32_TREE_WORK+2)
    JP vec_append
tree32_condition:
    LD (CC32_TREE_ID),HL
    LD (CC32_TREE_ID+2),DE
    LD HL,(CC32_TREE_WORK)
    LD DE,(CC32_TREE_WORK+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,tree32_start
    LD BC,4
    CALL vec_new
    RET C
    LD (CC32_TREE_WORK),HL
    LD (CC32_TREE_WORK+2),DE
tree32_start:
    LD HL,(CC32_TREE_ID)
    LD DE,(CC32_TREE_ID+2)
    CALL tree32_push
    RET C
tree32_next:
    LD HL,(CC32_TREE_WORK)
    LD DE,(CC32_TREE_WORK+2)
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD A,H
    OR L
    JR NZ,tree32_last_low
    DEC DE
tree32_last_low:
    DEC HL
    LD (CC32_TREE_COUNT),HL
    LD (CC32_TREE_COUNT+2),DE
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(CC32_TREE_WORK)
    LD DE,(CC32_TREE_WORK+2)
    CALL vec_read
    JR C,tree32_failed
    LD HL,VC_ITEM
    LD DE,CC32_TREE_ID
    LD BC,4
    LDIR
    LD HL,CC32_TREE_COUNT
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(CC32_TREE_WORK)
    LD DE,(CC32_TREE_WORK+2)
    CALL vec_resize
    JR C,tree32_failed
    LD HL,(CC32_TREE_ID)
    LD DE,(CC32_TREE_ID+2)
    CALL op32_view
    JR C,tree32_failed
    LD DE,CC32_TREE_CACHE
    LD BC,32
    LDIR
    LD A,(CC32_TREE_CACHE)
    CP 5
    JR Z,tree32_declaration
    CP 55
    JR Z,tree32_collection
    CP 71
    JR NZ,tree32_children
tree32_collection:
    LD A,(CC32_TREE_CACHE+2)
    AND 4
    JR Z,tree32_children
tree32_declaration:
    LD A,MM_E_UNSUPPORTED
    JR tree32_failed
tree32_children:
    LD HL,(CC32_TREE_CACHE+12)
    LD DE,(CC32_TREE_CACHE+14)
    CALL tree32_push
    JR C,tree32_failed
    LD HL,(CC32_TREE_CACHE+8)
    LD DE,(CC32_TREE_CACHE+10)
    CALL tree32_push
    JR C,tree32_failed
    JR tree32_next
tree32_failed:
    LD (CC32_TREE_ERROR),A
    LD HL,0
    LD (VC_COUNT),HL
    LD (VC_COUNT+2),HL
    LD HL,(CC32_TREE_WORK)
    LD DE,(CC32_TREE_WORK+2)
    CALL vec_resize
    LD A,(CC32_TREE_ERROR)
    SCF
    RET
semantic32_condition:
    CALL semantic32_first
    RET C
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    JP tree32_condition
