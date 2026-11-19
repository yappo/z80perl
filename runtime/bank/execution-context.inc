; An execution owns its unit and private value stack. Its active state occupies
; one allocated page mapped at C000. A context ID is a managed 32-byte record:
; page:u16,reserved:u16,unit:u32,values AV:u32,pad:u32,globals HV:u32,
; scope-vector:u32,mark-vector:u32,reserved4. The globals input is borrowed (0 creates one).
; The page mirrors the two borrowed owner IDs and holds the current/next OP,
; stack floor and helper state. Only this software selects/restores window C.
; new(DE:HL unit) -> owned context ID; delete(DE:HL context) destroys it.
X32_NAMESPACE EQU 0xE520
X32_ID EQU 0xE530
X32_UNIT EQU 0xE534
X32_STACK EQU 0xE538
X32_PAGE EQU 0xE53C
X32_ERROR EQU 0xE53E
X32_PAD EQU 0xE540
X32_GLOBAL EQU 0xE544
X32_SCOPE_VECTOR EQU 0xE548
X32_GLOBAL_INPUT EQU 0xE54C
X32_MARK_VECTOR EQU 0xE550
X32_UNIT_ID EQU 0xC000
X32_VALUES EQU 0xC004
X32_CURRENT EQU 0xC008
X32_NEXT EQU 0xC00C
X32_FLOOR EQU 0xC010
X32_BUSY EQU 0xC014
X32_ERRNO EQU 0xC016
X32_OP EQU 0xC020
X32_LEFT EQU 0xC040
X32_RIGHT EQU 0xC044
X32_RESULT EQU 0xC048
X32_EXTRA EQU 0xC04C
X32_NUMBER EQU 0xC050
X32_SIGN EQU 0xC052
X32_ORDER EQU 0xC053
X32_START EQU 0xC058
X32_INDEX EQU 0xC05C
X32_END EQU 0xC060
X32_STRING_LEFT EQU 0xC064
X32_STRING_RIGHT EQU 0xC070
X32_PAD_ID EQU 0xC080
X32_GLOBAL_ID EQU 0xC084
X32_SCOPES EQU 0xC088
X32_BINDING_ID EQU 0xC08C
X32_TARGET EQU 0xC090
X32_SCOPE_ID EQU 0xC094
X32_SCOPE_INDEX EQU 0xC098
MM_E_BUSY EQU 12
MM_E_OP EQU 13
MM_E_DIVZERO EQU 14
MM_E_STACK_REMAINS EQU 15
MM_E_ARGUMENTS EQU 16
MM_E_SCOPE EQU 17

exec32_init:
    LD HL,0
    LD (RG36_STATE),HL
    LD (RG36_STATE+2),HL
    CALL exception32_init
    XOR A
    LD (0xE4B9),A
    PUSH IX
    LD IX,X32_NAMESPACE
    LD HL,32
    CALL record_init
    POP IX
    RET C
    LD HL,0
    LD (X32_GLOBAL_INPUT),HL
    LD (X32_GLOBAL_INPUT+2),HL
    XOR A
    RET
exec32_map:
    ; Context caches belong to their physical page. Do not modify the page
    ; being suspended. The next parser operation refreshes on reactivation.
    XOR A
    LD (0xE4BA),A
    LD A,L
    OUT (0x98),A
    LD A,H
    OUT (0x99),A
    RET
exec32_mapping:
    IN A,(0x99)
    LD H,A
    IN A,(0x98)
    LD L,A
    RET
exec32_view:
    PUSH IX
    LD IX,X32_NAMESPACE
    CALL record_view11
    POP IX
    RET C
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL exec32_map
    LD HL,0xC000
    XOR A
    ; Re-selecting an execution does not select its value-stack window 8.
    ; Invalidate physical stack views before any out-of-runops pop/push,
    ; including constant folding and require inside synchronous callbacks.
    ; ST32_ACTIVE is the caller's state and must remain unchanged.
    LD (ST32_VALID),A
    LD (ST32_DATA_VALID),A
    RET
exec32_new:
    LD (X32_UNIT),HL
    LD (X32_UNIT+2),DE
    CALL unit32_retain
    RET C
    CALL stack32_new
    JP C,exec32_new_unit_rollback
    LD (X32_STACK),HL
    LD (X32_STACK+2),DE
    CALL pad32_new
    JP C,exec32_new_stack_rollback
    LD (X32_PAD),HL
    LD (X32_PAD+2),DE
    LD HL,(X32_UNIT)
    LD DE,(X32_UNIT+2)
    CALL unit32_view
    JP C,exec32_new_pad_rollback
    LD DE,48
    ADD HL,DE
    LD DE,PD32_LAYOUT
    LD BC,4
    LDIR
    LD HL,(X32_PAD)
    LD DE,(X32_PAD+2)
    CALL pad32_prepare
    JP C,exec32_new_pad_rollback
    LD HL,(X32_GLOBAL_INPUT)
    LD DE,(X32_GLOBAL_INPUT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,exec32_shared_global
    CALL global32_new
    JR exec32_global_ready
exec32_shared_global:
    CALL hv32_load
    JP C,exec32_new_pad_rollback
    LD HL,(X32_GLOBAL_INPUT)
    LD DE,(X32_GLOBAL_INPUT+2)
    CALL sv32_retain
exec32_global_ready:
    JP C,exec32_new_pad_rollback
    LD (X32_GLOBAL),HL
    LD (X32_GLOBAL+2),DE
    LD BC,8
    CALL vec_new
    JP C,exec32_new_global_rollback
    LD (X32_SCOPE_VECTOR),HL
    LD (X32_SCOPE_VECTOR+2),DE
    LD BC,4
    CALL vec_new
    JP C,exec32_new_scope_rollback
    LD (X32_MARK_VECTOR),HL
    LD (X32_MARK_VECTOR+2),DE
    CALL mm_page_alloc
    JP C,exec32_new_mark_rollback
    LD (X32_PAGE),HL
    PUSH IX
    LD IX,X32_NAMESPACE
    CALL record_new
    POP IX
    JP C,exec32_new_page_rollback
    LD (X32_ID),HL
    LD (X32_ID+2),DE
    PUSH IX
    LD IX,X32_NAMESPACE
    CALL record_view11
    POP IX
    LD DE,(X32_PAGE)
    LD (HL),E
    INC HL
    LD (HL),D
    LD DE,3
    ADD HL,DE
    EX DE,HL
    LD HL,X32_UNIT
    LD BC,8
    LDIR
    LD HL,X32_PAD
    LD BC,12
    LDIR
    LD HL,X32_MARK_VECTOR
    LD BC,4
    LDIR
    CALL exec32_mapping
    PUSH HL
    LD HL,(X32_PAGE)
    CALL exec32_map
    CALL context32_clear_page
    LD HL,X32_UNIT
    LD DE,X32_UNIT_ID
    LD BC,8
    LDIR
    LD HL,X32_PAD
    LD DE,X32_PAD_ID
    LD BC,12
    LDIR
    LD HL,X32_MARK_VECTOR
    LD DE,X32_MARKS
    LD BC,4
    LDIR
    LD HL,(X32_UNIT)
    LD DE,(X32_UNIT+2)
    CALL unit32_view
    LD DE,32
    ADD HL,DE
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    POP HL
    CALL exec32_map
    LD HL,(X32_ID)
    LD DE,(X32_ID+2)
    XOR A
    RET
exec32_new_page_rollback:
    LD (X32_ERROR),A
    LD HL,(X32_PAGE)
    CALL mm_page_free
    LD A,(X32_ERROR)
exec32_new_mark_rollback:
    LD (X32_ERROR),A
    LD HL,(X32_MARK_VECTOR)
    LD DE,(X32_MARK_VECTOR+2)
    CALL vec_delete
    LD A,(X32_ERROR)
exec32_new_scope_rollback:
    LD (X32_ERROR),A
    LD HL,(X32_SCOPE_VECTOR)
    LD DE,(X32_SCOPE_VECTOR+2)
    CALL vec_delete
    LD A,(X32_ERROR)
exec32_new_global_rollback:
    LD (X32_ERROR),A
    LD HL,(X32_GLOBAL)
    LD DE,(X32_GLOBAL+2)
    CALL sv32_release
    LD A,(X32_ERROR)
exec32_new_pad_rollback:
    LD (X32_ERROR),A
    LD HL,(X32_PAD)
    LD DE,(X32_PAD+2)
    CALL sv32_release
    LD A,(X32_ERROR)
exec32_new_stack_rollback:
    LD (X32_ERROR),A
    LD HL,(X32_STACK)
    LD DE,(X32_STACK+2)
    CALL sv32_release
    LD A,(X32_ERROR)
exec32_new_unit_rollback:
    LD (X32_ERROR),A
    LD HL,(X32_UNIT)
    LD DE,(X32_UNIT+2)
    CALL unit32_release
    LD A,(X32_ERROR)
    SCF
    RET
exec32_delete:
    LD (X32_ID),HL
    LD (X32_ID+2),DE
    PUSH DE
    PUSH HL
    CALL exec32_mapping
    EX (SP),HL
    POP BC
    POP DE
    PUSH BC
    CALL exec32_view
    JP C,exec32_delete_return
    LD A,(X32_BUSY)
    OR A
    JP NZ,exec32_delete_busy
    CALL exec32_mapping
    LD (X32_PAGE),HL
    CALL run32_cleanup
    JP C,exec32_delete_return
    LD HL,X32_CODE_ERROR_NAME
    CALL sv32_clear_owner
    JP C,exec32_delete_return
    LD HL,X32_IV_TEMP
    CALL sv32_clear_owner
    JP C,exec32_delete_return
    LD HL,X32_PHASE_SEEDS
    CALL sv32_clear_owner
    JP C,exec32_delete_return
    LD HL,X32_PHASE_VALUE
    CALL sv32_clear_owner
    JP C,exec32_delete_return
    LD HL,X32_USE_ROOT_PAD
    CALL sv32_clear_owner
    JP C,exec32_delete_return
    LD HL,X32_REQUEST
    CALL sv32_clear_owner
    JP C,exec32_delete_return
    CALL call32_destroy
    JP C,exec32_delete_return
    LD HL,X32_UNIT_ID
    LD DE,X32_UNIT
    LD BC,8
    LDIR
    LD HL,X32_PAD_ID
    LD DE,X32_PAD
    LD BC,12
    LDIR
    LD HL,X32_MARKS
    LD DE,X32_MARK_VECTOR
    LD BC,4
    LDIR
    LD HL,X32_VALUES
    LD A,8
    CALL exec32_clear_value_slot
    JP C,exec32_delete_return
    LD HL,X32_PAD_ID
    LD A,12
    CALL exec32_clear_value_slot
    JP C,exec32_delete_return
    LD HL,X32_GLOBAL_ID
    LD A,16
    CALL exec32_clear_value_slot
    JP C,exec32_delete_return
    LD HL,(X32_SCOPE_VECTOR)
    LD DE,(X32_SCOPE_VECTOR+2)
    CALL vec_delete
    JP C,exec32_delete_return
    LD HL,(X32_MARK_VECTOR)
    LD DE,(X32_MARK_VECTOR+2)
    CALL vec_delete
    JP C,exec32_delete_return
    LD HL,(X32_UNIT)
    LD DE,(X32_UNIT+2)
    CALL unit32_release
    JP C,exec32_delete_return
    LD HL,(X32_PAGE)
    CALL mm_page_free
    JP C,exec32_delete_return
    LD HL,(X32_ID)
    LD DE,(X32_ID+2)
    PUSH IX
    LD IX,X32_NAMESPACE
    CALL record_delete
    POP IX
exec32_delete_return:
    PUSH AF
    POP BC
    POP HL
    CALL exec32_map
    PUSH BC
    POP AF
    RET
exec32_delete_busy:
    LD A,MM_E_BUSY
    SCF
    JR exec32_delete_return

; A destructor can fail after its container has already been consumed.
; Clear both copies of that owner before release, so a retained context
; remains valid and a later close can continue with its remaining owners.
exec32_clear_value_slot:
    PUSH HL
    PUSH AF
    PUSH IX
    LD IX,X32_NAMESPACE
    LD HL,(X32_ID)
    LD DE,(X32_ID+2)
    CALL record_view11
    POP IX
    POP BC
    JR C,exec32_clear_slot_failed
    LD E,B
    LD D,0
    ADD HL,DE
    XOR A
    LD B,4
exec32_clear_slot_bytes:
    LD (HL),A
    INC HL
    DJNZ exec32_clear_slot_bytes
    POP HL
    JP sv32_clear_owner
exec32_clear_slot_failed:
    POP HL
    RET

; Both parser and execution pages start completely zeroed. Write sixteen
; bytes per inner iteration, using INC L only within a 256-byte row. The
; carry to the next row is explicit after all 256 bytes have been written.
; No stack-pointer borrowing, data reads, window changes or CPU-stack growth.
; IX/IY preserved; AF/BC/DE/HL scratch. C000 must be the owned new page.
context32_clear_page:
    LD HL,0xC000
    LD D,0
    LD C,16
context32_clear_row:
    LD B,16
context32_clear_chunk:
    LD (HL),D
    INC L
    LD (HL),D
    INC L
    LD (HL),D
    INC L
    LD (HL),D
    INC L
    LD (HL),D
    INC L
    LD (HL),D
    INC L
    LD (HL),D
    INC L
    LD (HL),D
    INC L
    LD (HL),D
    INC L
    LD (HL),D
    INC L
    LD (HL),D
    INC L
    LD (HL),D
    INC L
    LD (HL),D
    INC L
    LD (HL),D
    INC L
    LD (HL),D
    INC L
    LD (HL),D
    INC L
    DJNZ context32_clear_chunk
    INC H
    DEC C
    JR NZ,context32_clear_row
    RET
