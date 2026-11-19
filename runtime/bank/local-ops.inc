; Save stack entries own {name buffer, previous SV, target HV or zero}. Restoring swaps the
; symbol slot, never overwrites the old SV. The vector grows in managed RAM.
X32_LOCALS EQU 0xC700
LC32_KEY EQU 0xC704
LC32_OLD EQU 0xC708
LC32_NEW EQU 0xC70C
LC32_TARGET EQU 0xC710
LC32_INDEX EQU 0xC714
LC32_CALL_COUNT EQU 0xC718
LC32_ERROR EQU 0xC71C
LC32_KIND EQU 0xC71D
LC32_HASH EQU 0xC720
LC32_RESTORE_HASH EQU 0xC724

local32_length:
    LD HL,(X32_LOCALS)
    LD DE,(X32_LOCALS+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP vec_length

; H32_KEY borrowed, B32_CACHE contains the resolved global binding.
local32_bind:
    LD A,(B32_CACHE+12)
    AND 6
    LD (LC32_KIND),A
    LD HL,(H32_KEY)
    LD DE,(H32_KEY+2)
    PUSH DE
    PUSH HL
    CALL buf_retain
    POP HL
    POP DE
    RET C
    LD (LC32_KEY),HL
    LD (LC32_KEY+2),DE
    CALL local42_bound_get
    JP C,local32_failed
    CALL sv32_retain
    JP C,local32_failed
    LD (LC32_OLD),HL
    LD (LC32_OLD+2),DE
    CALL warning41_local_scalar
    JP C,local32_failed
local32_make_value:
    LD A,(LC32_KIND)
    CP 136
    JR Z,local59_phase
    CP 135
    JR Z,local59_status
    CP 134
    JR Z,local58_flush
    CP 133
    JR Z,local47_separator
    CP 132
    JR Z,local47_scalar
    CP 131
    JR Z,local42_scalar
    CP 129
    JR Z,local41_scalar
    CP 130
    JR Z,local41_scalar
    CP 128
    JR Z,local40_scalar
    CP 8
    JR Z,local32_array
    CP 2
    JR Z,local32_array
    CP 4
    JR Z,local32_hash
    CALL sv32_new
    JR local32_created
local59_phase:
    CALL phase59_local_new
    JR local32_created
local59_status:
    CALL status59_new
    JR local32_created
local58_flush:
    CALL io58_flush_new
    JR local32_created
local47_separator:
    CALL io47_rs_new
    JR local32_created
local47_scalar:
    CALL io47_line_new
    JR local32_created
local42_scalar:
    CALL errno42_new
    JR local32_created
local41_scalar:
    CALL warning41_local_new
    JR local32_created
local40_scalar:
    CALL hints40_new
    JR local32_created
local32_array:
    CALL av32_new
    JR local32_created
local32_hash:
    CALL hv32_new
local32_created:
    JP C,local32_failed
    LD (LC32_NEW),HL
    LD (LC32_NEW+2),DE
    CALL hints40_local_hash
    JP C,local32_failed
    LD HL,(X32_LOCALS)
    LD DE,(X32_LOCALS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,local32_vector
    LD BC,32
    CALL vec_new
    JP C,local32_failed
    LD (X32_LOCALS),HL
    LD (X32_LOCALS+2),DE
local32_vector:
    LD HL,LC32_KEY
    LD DE,VC_ITEM
    LD BC,8
    LDIR
    LD HL,LC32_HASH
    LD DE,VC_ITEM+8
    LD BC,4
    LDIR
    LD HL,0
    LD (VC_ITEM+12),HL
    LD (VC_ITEM+14),HL
    LD (VC_ITEM+16),HL
    LD (VC_ITEM+18),HL
    LD (VC_ITEM+20),HL
    LD (VC_ITEM+22),HL
    LD (VC_ITEM+24),HL
    LD (VC_ITEM+26),HL
    LD (VC_ITEM+28),HL
    LD (VC_ITEM+30),HL
    LD A,(LC32_KIND)
    LD (VC_ITEM+20),A
    CP 32
    JR NZ,local32_record_ready
    LD HL,LC32_ARRAY_INDEX
    LD DE,VC_ITEM+12
    LD BC,8
    LDIR
local32_record_ready:
    LD A,(LC32_KIND)
    CP 128
    JR C,local40_record_saved
    LD HL,LC40_HINTS
    LD DE,VC_ITEM+24
    LD BC,4
    LDIR
local40_record_saved:
    LD HL,(X32_LOCALS)
    LD DE,(X32_LOCALS+2)
    CALL vec_append
    JP C,local32_failed
    ; The appended record now owns KEY and OLD, even if installation fails.
    LD HL,LC32_KEY
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,0
    LD (LC32_KEY),HL
    LD (LC32_KEY+2),HL
    LD (LC32_OLD),HL
    LD (LC32_OLD+2),HL
    CALL warning41_local_zero
    JP C,local32_failed
    LD A,(LC32_KIND)
    CP 64
    JP Z,local32_install_glob
    CP 32
    JP Z,local32_install_array
    CP 16
    JP Z,local32_install_hash
    LD A,(LC32_KIND)
    CP 8
    JR Z,local32_install_arguments
    LD HL,LC32_NEW
    LD DE,H32_VALUE
    LD BC,4
    LDIR
    CALL local42_bound_install
    RET C
    RET NZ
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    CALL hv32_set
    JP C,local32_failed
    LD HL,LC32_NEW
    CALL sv32_clear_owner
    RET C
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    JP hv32_get

local32_arguments:
    LD A,8
    LD (LC32_KIND),A
    LD HL,(X32_ARGS)
    LD DE,(X32_ARGS+2)
    CALL sv32_retain
    RET C
    LD (LC32_OLD),HL
    LD (LC32_OLD+2),DE
    JP local32_make_value
local32_install_arguments:
    LD HL,X32_ARGS
    CALL sv32_clear_owner
    JP C,local32_failed
    LD HL,(LC32_NEW)
    LD DE,(LC32_NEW+2)
    LD (X32_ARGS),HL
    LD (X32_ARGS+2),DE
    LD BC,0
    LD (LC32_NEW),BC
    LD (LC32_NEW+2),BC
    XOR A
    RET
local32_failed:
    LD (LC32_ERROR),A
    CALL local32_clear
    LD A,(LC32_ERROR)
    SCF
    RET
local32_clear:
    LD HL,LC41_SAVED
    CALL sv32_clear_owner
    RET C
    LD HL,LC32_HASH
    CALL sv32_clear_owner
    RET C
    LD HL,LC32_NEW
    CALL sv32_clear_owner
    RET C
    LD HL,LC32_OLD
    CALL sv32_clear_owner
    RET C
    LD HL,(LC32_KEY)
    LD DE,(LC32_KEY+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL buf_release
    RET C
    LD HL,0
    LD (LC32_KEY),HL
    LD (LC32_KEY+2),HL
    XOR A
    RET

; DE:HL number of entries to keep. No new allocation is required to put
; back an existing slot or remove a slot created by local.
local32_restore:
    LD (LC32_TARGET),HL
    LD (LC32_TARGET+2),DE
local32_restore_next:
    CALL local32_length
    RET C
    LD BC,(LC32_TARGET)
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    EX DE,HL
    LD DE,(LC32_TARGET+2)
    SBC HL,DE
    JP C,run32_scope_error
    LD A,H
    OR L
    OR B
    OR C
    RET Z
    CALL local32_length
    RET C
    LD A,H
    OR L
    DEC HL
    JR NZ,local32_last_index
    DEC DE
local32_last_index:
    LD (LC32_INDEX),HL
    LD (LC32_INDEX+2),DE
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(X32_LOCALS)
    LD DE,(X32_LOCALS+2)
    CALL vec_read
    RET C
    CALL warning41_local_restore
    RET C
    LD HL,VC_ITEM+8
    LD DE,LC32_RESTORE_HASH
    LD BC,4
    LDIR
    LD HL,VC_ITEM
    LD DE,H32_KEY
    LD BC,8
    LDIR
    LD HL,(H32_KEY)
    LD DE,(H32_KEY+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,local32_restore_nokey
    LD HL,(H32_VALUE)
    LD DE,(H32_VALUE+2)
    LD A,H
    OR L
    OR D
    OR E
    PUSH AF
    CALL local32_restore_container
    POP AF
    JR Z,local32_remove
    CALL hints40_local_element_set
    RET C
    CALL local42_restore_set
    RET C
    JR local32_restored
local32_restore_arguments:
    LD HL,(H32_VALUE)
    LD DE,(H32_VALUE+2)
    CALL sv32_retain
    RET C
    PUSH DE
    PUSH HL
    LD HL,X32_ARGS
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (X32_ARGS),HL
    LD (X32_ARGS+2),DE
    JR local32_restored
local32_remove:
    CALL local42_restore_delete
    RET C
    CALL sv32_release
    RET C
local32_restored:
    ; Reread after helpers have reused VC_ITEM. Transfer the two owners
    ; out of the vector before releasing them.
    LD HL,LC32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_LOCALS)
    LD DE,(X32_LOCALS+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,LC32_KEY
    LD BC,8
    LDIR
    LD HL,VC_ITEM+8
    LD DE,LC32_HASH
    LD BC,4
    LDIR
    LD HL,LC32_INDEX
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(X32_LOCALS)
    LD DE,(X32_LOCALS+2)
    CALL vec_resize
    RET C
    CALL local32_clear
    RET C
    JP local32_restore_next
local32_restore_all:
    LD HL,0
    LD DE,0
    JP local32_restore
local32_destroy:
    CALL local32_clear
    RET C
    CALL local32_restore_all
    RET C
    LD HL,(X32_LOCALS)
    LD DE,(X32_LOCALS+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL vec_delete
    RET C
    LD HL,0
    LD (X32_LOCALS),HL
    LD (X32_LOCALS+2),HL
    XOR A
    RET

local32_restore_container:
    LD HL,(LC32_RESTORE_HASH)
    LD DE,(LC32_RESTORE_HASH+2)
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    RET
; The original element remains alive in the save stack. Local installs a
; fresh scalar, including when the original was an existing undef scalar.
local32_hash_element:
    CALL run32_hash_query
    PUSH DE
    PUSH HL
    CALL buf_retain_key
    POP HL
    POP DE
    RET C
    CALL sv32_retain
    JP C,local32_failed
    LD (LC32_HASH),HL
    LD (LC32_HASH+2),DE
    CALL hv32_get
    JP C,local32_failed
    CALL sv32_retain
    JP C,local32_failed
    LD (LC32_OLD),HL
    LD (LC32_OLD+2),DE
    LD A,16
    LD (LC32_KIND),A
    JP local32_make_value
buf_retain_key:
    LD HL,(H32_KEY)
    LD DE,(H32_KEY+2)
    PUSH DE
    PUSH HL
    CALL buf_retain
    POP HL
    POP DE
    RET C
    LD (LC32_KEY),HL
    LD (LC32_KEY+2),DE
    RET
local32_install_hash:
    ; The vector now owns the target HV; this local slot is a borrowed copy
    ; until cleared below. Keep failure cleanup from releasing it twice.
    LD HL,(LC32_HASH)
    LD DE,(LC32_HASH+2)
    LD BC,0
    LD (LC32_HASH),BC
    LD (LC32_HASH+2),BC
    PUSH DE
    PUSH HL
    LD HL,LC32_NEW
    LD DE,H32_VALUE
    LD BC,4
    LDIR
    POP HL
    POP DE
    CALL hints40_local_element_set
    JP C,local32_failed
    CALL hv32_set
    JP C,local32_failed
    LD HL,LC32_NEW
    CALL sv32_clear_owner
    RET C
    XOR A
    RET
