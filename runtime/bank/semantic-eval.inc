; The unit's constant pool owns this PAD-shaped, value-free environment.
; Keys borrow binding records from that same unit. Runtime SVs are never
; placed in it. Each string eval records the names visible at its own site.
CE38_ENV EQU 0xCA20
CE38_VECTOR EQU 0xCA24
CE38_INDEX EQU 0xCA28
CE38_COUNT EQU 0xCA2C
CE38_BINDING EQU 0xCA30
CE38_SAVED_SEM EQU 0xCA34
semantic32_eval_default:
    CALL semantic32_default
    RET C
    JR semantic38_eval_loaded
semantic32_eval_string:
    CALL semantic32_second
    RET C
semantic38_eval_loaded:
    XOR A
    CALL context32_sem
    RET C
    LD HL,CC32_SEM
    LD DE,CE38_SAVED_SEM
    LD BC,28
    LDIR
    CALL pad32_new
    RET C
    LD (CE38_ENV),HL
    LD (CE38_ENV+2),DE
    LD (ST32_VALUE),HL
    LD (ST32_VALUE+2),DE
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_view
    JR C,semantic38_env_release
    LD DE,12
    ADD HL,DE
    CALL eval38_id
    CALL stack32_push
semantic38_env_release:
    PUSH AF
    LD HL,(CE38_ENV)
    LD DE,(CE38_ENV+2)
    CALL sv32_release
    POP AF
    RET C
    CALL symbol32_vector
    RET C
    LD HL,CC32_SYMBOL_VECTOR
    LD DE,CE38_VECTOR
    LD BC,4
    LDIR
    LD HL,CC32_SYMBOL_INDEX
    LD DE,CE38_COUNT
    LD BC,4
    LDIR
    LD HL,0
    LD (CE38_INDEX),HL
    LD (CE38_INDEX+2),HL
semantic38_scan:
    LD HL,(CE38_INDEX)
    LD DE,(CE38_COUNT)
    OR A
    SBC HL,DE
    LD HL,(CE38_INDEX+2)
    LD DE,(CE38_COUNT+2)
    SBC HL,DE
    JP NC,semantic38_done
    LD HL,CE38_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(CE38_VECTOR)
    LD DE,(CE38_VECTOR+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,CE38_BINDING
    LD BC,4
    LDIR
    LD HL,(CE38_BINDING)
    LD DE,(CE38_BINDING+2)
    CALL binding32_read
    RET C
    LD A,(B32_CACHE+12)
    AND 1
    JP NZ,semantic38_next
    LD A,(B32_CACHE+24)
    CP 1
    JP NZ,semantic38_next
    LD HL,CE38_BINDING
    LD DE,CC32_SYMBOL_BINDING
    LD BC,4
    LDIR
    LD A,(B32_CACHE+12)
    AND 16
    JR NZ,semantic38_add
    ; eval performs a runtime lexical lookup. Merely mentioning its name
    ; must not turn an outer lexical into a strongly captured CV value.
    LD HL,(B32_CACHE+8)
    LD DE,(CC32_FUNCTION)
    OR A
    SBC HL,DE
    JR NZ,semantic38_add
    LD HL,(B32_CACHE+10)
    LD DE,(CC32_FUNCTION+2)
    OR A
    SBC HL,DE
    JR NZ,semantic38_add
    LD HL,CE38_BINDING
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    CALL compiler32_pad_slot
    RET C
semantic38_add:
    LD HL,CE38_BINDING
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    LD HL,0
    LD (C32_VALUE),HL
    LD (C32_VALUE+2),HL
    LD HL,(CE38_ENV)
    LD DE,(CE38_ENV+2)
    CALL pad32_set
    RET C
semantic38_next:
    LD HL,CE38_INDEX
    CALL call32_increment
    JP semantic38_scan
semantic38_done:
    LD HL,CE38_SAVED_SEM
    LD DE,CC32_SEM
    LD BC,28
    LDIR
    CALL semantic32_first_location
    RET C
    LD A,140
    CALL semantic32_setup
    LD HL,CE38_ENV
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    LD HL,NS32_PACKAGE
    LD DE,CC32_NODE+24
    LD BC,4
    LDIR
    JP semantic32_append
