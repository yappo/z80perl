; Static OPs borrow the GV selected during compilation. The unit's symbol
; pool owns it until function code roots take over. Dynamic names still go
; through the current stash. No stored pointer is a CPU-window address.
GS42_BOUND EQU 0xEEF0
GS42_TARGET EQU 0xEEF4

code42_compile_binding:
    LD A,(B32_CACHE+12)
    AND 8
    RET NZ
    LD HL,B32_CACHE
    LD DE,H32_KEY
    LD BC,4
    LDIR
    CALL code42_compile_gv
    RET C
    JP warning56_once_use
code42_compile_call:
    CALL code42_call_location
    RET C
    LD HL,(CC32_FN_ID)
    LD DE,(CC32_FN_ID+2)
    CALL function32_view
    RET C
    LD DE,4
    ADD HL,DE
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD A,7
    CALL global32_access
    RET C
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD A,(HL)
    CP V32_RV
    POP HL
    POP DE
    JP NZ,code42_compile_pool_value
    ; Perl can bind a CV directly without expanding the stash RV into a GV.
    CALL sv32_clone_readonly
    RET C
    PUSH DE
    PUSH HL
    CALL code42_compile_pool_value
    POP HL
    POP DE
    PUSH AF
    CALL sv32_release
    POP AF
    RET
code42_compile_gv:
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD A,6
    CALL global32_access
    RET C
code42_compile_pool_value:
    LD (CC32_NODE+24),HL
    LD (CC32_NODE+26),DE
    PUSH DE
    PUSH HL
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_view
    LD DE,68
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,code42_compile_pool
    CALL av32_new
    JR C,code42_compile_failed
    PUSH DE
    PUSH HL
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_view
    LD DE,68
    ADD HL,DE
    EX DE,HL
    LD HL,0
    ADD HL,SP
    LD BC,4
    LDIR
    POP HL
    POP DE
code42_compile_pool:
    POP BC
    LD (ST32_VALUE),BC
    POP BC
    LD (ST32_VALUE+2),BC
    JP stack32_push
code42_compile_failed:
    POP HL
    POP DE
    RET

global42_bound:
    LD (GS42_TARGET),HL
    LD (GS42_TARGET+2),DE
    LD B,A
    LD A,1
    LD (GS42_BOUND),A
    LD A,B
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    JP global42_access_start
global42_bound_found:
    XOR A
    LD (GS42_BOUND),A
    LD HL,(GS42_TARGET)
    LD DE,(GS42_TARGET+2)
    JP global32_gv_found
run42_binding_slot:
    LD A,(X32_BIND_MODE)
    ADD A,A
    LD B,A
    LD HL,(X32_OP+24)
    LD DE,(X32_OP+26)
    LD A,H
    OR L
    OR D
    OR E
    LD A,B
    JP NZ,global42_bound
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    JP global32_access

named42_bound:
    LD HL,(X32_OP+24)
    LD DE,(X32_OP+26)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,named42_dynamic
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD A,(HL)
    CP V32_RV
    POP HL
    POP DE
    JR Z,named42_direct_code
    XOR A
    JP global42_bound
named42_direct_code:
    XOR A
    RET
named42_dynamic:
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    JP hv32_get

; Save-stack target +8 can own either an element container or a compiled GV.
; Localizing a static name must not consult a replacement stash entry.
local42_bound_get:
    LD HL,(X32_OP+24)
    LD DE,(X32_OP+26)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,local42_dynamic_get
    CALL sv32_retain
    RET C
    LD (LC32_HASH),HL
    LD (LC32_HASH+2),DE
    XOR A
    JP global42_bound
local42_dynamic_get:
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    JP hv32_get
local42_bound_install:
    LD HL,(LC32_HASH)
    LD DE,(LC32_HASH+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    ; The appended local record has taken ownership of this GV.
    LD BC,0
    LD (LC32_HASH),BC
    LD (LC32_HASH+2),BC
    LD A,1
    CALL global42_bound
    RET C
    PUSH DE
    PUSH HL
    LD HL,LC32_NEW
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD A,1
    OR A
    RET
local42_restore_set:
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD A,(HL)
    CP V32_GV
    POP HL
    POP DE
    JP NZ,hv32_set
    LD A,1
    JP global42_bound
local42_restore_delete:
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD A,(HL)
    CP V32_GV
    POP HL
    POP DE
    JP NZ,hv32_delete
    LD A,3
    JP global42_bound

; A literal glob has a constant-name child. Keep the selected GV in aux24.
code42_compile_glob:
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    LD DE,8
    ADD HL,DE
    CALL named32_read_id
    CALL op32_view
    LD DE,16
    ADD HL,DE
    CALL named32_read_id
    LD A,128
    CALL namespace32_name
    RET C
    PUSH DE
    PUSH HL
    CALL sv32_view
    CALL sv32_payload_id
    CALL code42_glob_key
    JR C,code42_glob_name_cleanup
    PUSH DE
    PUSH HL
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    CALL code42_compile_gv
    POP HL
    POP DE
    PUSH AF
    CALL buf_release
    POP AF
code42_glob_name_cleanup:
    POP HL
    POP DE
    PUSH AF
    CALL sv32_release
    POP AF
    RET C
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    LD DE,24
    ADD HL,DE
    EX DE,HL
    LD HL,CC32_NODE+24
    LD BC,4
    LDIR
    XOR A
    RET

code42_ensure_bound_code:
    LD HL,(X32_OP+24)
    LD DE,(X32_OP+26)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,code42_ensure_dynamic_code
    LD A,2
    CALL global42_bound
    JP symbolref42_code_slot
code42_ensure_dynamic_code:
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    JP symbolref32_ensure_code

; An undefined CV's GP is its internal owner. An additional CV owner keeps
; the original GV alive, even if its stash entry is deleted/replaced.
code42_stub_retain:
    INC HL
    BIT 5,(HL)
    DEC HL
    RET Z
    PUSH HL
    LD DE,4
    ADD HL,DE
    LD A,(HL)
    DEC A
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    JR NZ,code42_stub_retained
    LD DE,13
    ADD HL,DE
    CALL named32_read_id
    IN A,(0x94)
    LD C,A
    IN A,(0x95)
    LD B,A
    PUSH BC
    CALL sv32_retain
    POP BC
    PUSH AF
    LD A,C
    OUT (0x94),A
    LD A,B
    OUT (0x95),A
    POP AF
code42_stub_retained:
    POP HL
    RET
code42_stub_unpin:
    PUSH HL
    LD DE,3
    ADD HL,DE
    LD A,(HL)
    DEC A
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    INC HL
    OR (HL)
    POP HL
    RET NZ
code42_stub_release:
    LD DE,19
    ADD HL,DE
    CALL named32_read_id
    JP sv32_release

; Named call aux24 now holds its GV. Its location owns the original package
; value separately, so caller (including goto &sub) still reports the caller.
code42_call_location:
    LD A,(CC32_NODE)
    CP 30
    RET NZ
    LD HL,(CC32_NODE+20)
    LD DE,(CC32_NODE+22)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL location32_view
    RET C
    LD DE,32
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    LD HL,(CC32_NODE+24)
    LD DE,(CC32_NODE+26)
    CALL sv32_retain
    RET C
    PUSH DE
    PUSH HL
    LD HL,(CC32_NODE+20)
    LD DE,(CC32_NODE+22)
    CALL location32_view
    LD DE,32
    ADD HL,DE
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    XOR A
    RET
code42_drop_location:
    PUSH DE
    PUSH HL
    CALL location32_view
    JR C,code42_drop_location_done
    LD DE,32
    ADD HL,DE
    CALL sv32_clear_owner
code42_drop_location_done:
    POP HL
    POP DE
    RET
caller42_static_package:
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JP Z,object42_caller_package_value
    CALL location32_view
    RET C
    LD DE,32
    ADD HL,DE
    CALL named32_read_id
    JP object42_caller_package_value

; Arrow syntax passes its expression directly to ck_rvconst; braced
; dereference has a list wrapper at that stage. Only the direct arrow child
; can turn a mutable folded reference into a symbolic name.
; flags bit13 marks this case, rather than changing ordinary RV dereference.
code42_constant_deref:
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    CALL op32_view
    RET C
    LD A,(HL)
    CP 1
    JR NZ,code42_not_constant_ref
    INC HL
    INC HL
    INC HL
    BIT 5,(HL)
    JR Z,code42_not_constant_ref
    LD DE,13
    ADD HL,DE
    CALL named32_read_id
    CALL scalar32_string
    RET C
    PUSH DE
    PUSH HL
    LD A,128
    CALL namespace32_name
    JR C,code42_constant_deref_cleanup
    PUSH DE
    PUSH HL
    CALL sv32_view
    CALL sv32_payload_id
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    CALL code42_compile_gv
    POP HL
    POP DE
    PUSH AF
    CALL sv32_release
    POP AF
code42_constant_deref_cleanup:
    POP HL
    POP DE
    PUSH AF
    CALL sv32_release
    POP AF
    RET C
    LD HL,CC32_NODE+3
    SET 5,(HL)
    LD A,1
    OR A
    RET
code42_not_constant_ref:
    XOR A
    RET
code42_deref_bound:
    LD HL,(X32_OP+24)
    LD DE,(X32_OP+26)
    CALL sv32_view
    RET C
    JP glob32_deref

; gv_const_sv returns the existing scalar, including its mutability. A unit
; owns this value through its pool without cloning or freezing the scalar.
code42_shared_literal:
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_view
    RET C
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    PUSH DE
    PUSH HL
    LD HL,FN32_CACHE+32
    LD DE,ST32_VALUE
    LD BC,4
    LDIR
    POP HL
    POP DE
    JP stack32_push

; Prefix a canonical name with '*' before global32_access. In particular,
; main:: normalizes to an empty name and must still have a sigil byte.
code42_glob_key:
    PUSH DE
    PUSH HL
    CALL buf_length
    PUSH DE
    PUSH HL
    INC HL
    LD A,H
    OR L
    JR NZ,code42_glob_key_size
    INC DE
code42_glob_key_size:
    CALL buf_new
    JR C,code42_glob_key_fail
    PUSH DE
    PUSH HL
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    LD BC,1
    LD (BF_COUNT),BC
    LD BC,0
    LD (BF_COUNT+2),BC
    LD (BF_DST_POS),BC
    LD (BF_DST_POS+2),BC
    LD A,42
    LD (BF_FILL),A
    CALL buf_fill
    JR C,code42_glob_key_drop
    POP HL
    POP DE
    POP BC
    LD (BF_COUNT),BC
    POP BC
    LD (BF_COUNT+2),BC
    POP BC
    LD (BF_SRC_ID),BC
    POP BC
    LD (BF_SRC_ID+2),BC
    PUSH DE
    PUSH HL
    LD BC,0
    LD (BF_SRC_POS),BC
    LD (BF_SRC_POS+2),BC
    LD BC,1
    LD (BF_DST_POS),BC
    CALL buf_copy
    POP HL
    POP DE
    RET NC
    PUSH AF
    CALL buf_release
    POP AF
    RET
code42_glob_key_drop:
    POP HL
    POP DE
    PUSH AF
    CALL buf_release
    POP AF
code42_glob_key_fail:
    POP BC
    POP BC
    POP BC
    POP BC
    RET
