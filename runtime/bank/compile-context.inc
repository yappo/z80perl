; Compiler state lives in its own RAM page. Parser frames are managed 32-byte
; vector entries: state:u16, reserved:u16, then seven u32 semantic fields
; (first, last, tree, count, location, binding hint, spare). IDs borrow from
; the retained unit; the parser stack does not itself own SV/OP records.
; The compiler engine runs lexer/parser steps against this retained state.
CC32_NAMESPACE EQU 0xE760
CC32_ID EQU 0xE770
CC32_UNIT EQU 0xE774
CC32_PAGE EQU 0xE778
CC32_ERROR EQU 0xE77A
CC32_STACK EQU 0xE77C
CC32_SCOPE_VECTOR EQU 0xE780
CC32_SOURCE_OWNER EQU 0xE784
CC32_SOURCE_LENGTH EQU 0xE788
CC32_UNIT_ID EQU 0xC000
CC32_PARSER EQU 0xC004
CC32_SCOPES EQU 0xC008
CC32_STATUS EQU 0xC00C
CC32_ERRNO EQU 0xC00D
CC32_BUSY EQU 0xC00E
CC32_SOURCE EQU 0xC010
CC32_POSITION EQU 0xC014
CC32_LINE EQU 0xC018
CC32_COLUMN EQU 0xC01C
CC32_LENGTH EQU 0xC020
CC32_TOKEN EQU 0xC024
CC32_TOKEN_VALUE EQU 0xC028
CC32_TOKEN_LOCATION EQU 0xC02C
CC32_HAVE_TOKEN EQU 0xC030
CC32_STATE EQU 0xC032
CC32_RULE EQU 0xC034
CC32_RULE_LENGTH EQU 0xC036
CC32_RHS EQU 0xC038
CC32_NEW_STATE EQU 0xC03C
CC32_DIAGNOSTIC_KIND EQU 0xC44C
CC32_SEM EQU 0xC040
CC32_LEFT EQU 0xC060
CC32_RIGHT EQU 0xC080
CC32_FRAME EQU 0xC0A0
MM_E_PARSE_STACK EQU 28

compile32_init:
    LD HL,0
    LD (R36_ACTIVE_PAGE),HL
    PUSH IX
    LD IX,CC32_NAMESPACE
    LD HL,32
    CALL record_init
    POP IX
    RET
compile32_view:
    PUSH IX
    LD IX,CC32_NAMESPACE
    LD A,11
    CALL record_view
    POP IX
    RET C
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL exec32_map
    LD HL,0xC000
    XOR A
    RET
compile32_new:
    LD (CC32_UNIT),HL
    LD (CC32_UNIT+2),DE
    CALL unit32_retain
    RET C
    CALL unit32_view
    LD DE,24
    ADD HL,DE
    LD DE,CC32_SOURCE_OWNER
    LD BC,4
    LDIR
    LD HL,0
    LD (CC32_SOURCE_LENGTH),HL
    LD (CC32_SOURCE_LENGTH+2),HL
    LD HL,(CC32_SOURCE_OWNER)
    LD DE,(CC32_SOURCE_OWNER+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,compile32_source_ready
    CALL buf_length
    JP C,compile32_unit_rollback
    LD (CC32_SOURCE_LENGTH),HL
    LD (CC32_SOURCE_LENGTH+2),DE
    LD HL,(CC32_SOURCE_OWNER)
    LD DE,(CC32_SOURCE_OWNER+2)
    CALL buf_retain
    JP C,compile32_unit_rollback
compile32_source_ready:
    LD BC,32
    CALL vec_stack_new
    JP C,compile32_source_rollback
    LD (CC32_STACK),HL
    LD (CC32_STACK+2),DE
    LD BC,32
    CALL vec_new
    JP C,compile32_stack_rollback
    LD (CC32_SCOPE_VECTOR),HL
    LD (CC32_SCOPE_VECTOR+2),DE
    CALL mm_page_alloc
    JP C,compile32_scopes_rollback
    LD (CC32_PAGE),HL
    PUSH IX
    LD IX,CC32_NAMESPACE
    CALL record_new
    POP IX
    JP C,compile32_page_rollback
    LD (CC32_ID),HL
    LD (CC32_ID+2),DE
    PUSH IX
    LD IX,CC32_NAMESPACE
    LD A,11
    CALL record_view
    POP IX
    LD DE,(CC32_PAGE)
    LD (HL),E
    INC HL
    LD (HL),D
    LD DE,3
    ADD HL,DE
    EX DE,HL
    LD HL,CC32_UNIT
    LD BC,4
    LDIR
    LD HL,CC32_STACK
    LD BC,8
    LDIR
    LD HL,CC32_SOURCE_OWNER
    LD BC,4
    LDIR
    CALL exec32_mapping
    PUSH HL
    LD HL,(CC32_PAGE)
    CALL exec32_map
    CALL context32_clear_page
    LD HL,CC32_UNIT
    LD DE,CC32_UNIT_ID
    LD BC,4
    LDIR
    LD HL,CC32_STACK
    LD BC,8
    LDIR
    ; First sixteen parser frames fit in this already-owned compiler page.
    ; Frame 0 is the zero-filled Bison initial state. The overflow vector
    ; remains empty until promotion, so no separate data page is needed yet.
    LD HL,1
    LD (PS32_CACHE),HL
    LD HL,16
    LD (PS32_CACHE+4),HL
    LD HL,1
    LD (CC32_LINE),HL
    LD (CC32_COLUMN),HL
    LD HL,CC32_SOURCE_OWNER
    LD DE,CC32_SOURCE
    LD BC,4
    LDIR
    LD HL,CC32_SOURCE_LENGTH
    LD DE,CC32_LENGTH
    LD BC,4
    LDIR
    POP HL
    CALL exec32_map
    LD HL,(CC32_ID)
    LD DE,(CC32_ID+2)
    XOR A
    RET
compile32_page_rollback:
    LD (CC32_ERROR),A
    LD HL,(CC32_PAGE)
    CALL mm_page_free
    LD A,(CC32_ERROR)
compile32_scopes_rollback:
    LD (CC32_ERROR),A
    LD HL,(CC32_SCOPE_VECTOR)
    LD DE,(CC32_SCOPE_VECTOR+2)
    CALL vec_delete
    LD A,(CC32_ERROR)
compile32_stack_rollback:
    LD (CC32_ERROR),A
    LD HL,(CC32_STACK)
    LD DE,(CC32_STACK+2)
    CALL vec_delete
    LD A,(CC32_ERROR)
compile32_source_rollback:
    LD (CC32_ERROR),A
    CALL compile32_release_source
    LD A,(CC32_ERROR)
compile32_unit_rollback:
    LD (CC32_ERROR),A
    LD HL,(CC32_UNIT)
    LD DE,(CC32_UNIT+2)
    CALL unit32_release
    LD A,(CC32_ERROR)
    SCF
    RET

compile32_delete:
    LD (CC32_ID),HL
    LD (CC32_ID+2),DE
    CALL exec32_mapping
    PUSH HL
    LD HL,(CC32_ID)
    LD DE,(CC32_ID+2)
    CALL compile32_view
    JP C,compile32_delete_return
    LD A,(CC32_BUSY)
    OR A
    JR Z,compile32_delete_ready
    LD A,MM_E_BUSY
    SCF
    JP compile32_delete_return
compile32_delete_ready:
    LD HL,(CC42_ERRORS)
    LD DE,(CC42_ERRORS+2)
    CALL unit32_delete_vector
    JP C,compile32_delete_return
    CALL hints40_destroy
    JP C,compile32_delete_return
    LD HL,CC32_PHASE_VALUE
    CALL sv32_clear_owner
    JP C,compile32_delete_return
    CALL collect32_destroy
    JP C,compile32_delete_return
    CALL fold32_destroy
    JP C,compile32_delete_return
    CALL context32_destroy
    JP C,compile32_delete_return
    CALL tree32_destroy
    JP C,compile32_delete_return
    CALL regex38_destroy
    JP C,compile32_delete_return
    CALL quote42_destroy
    JP C,compile32_delete_return
    CALL lexer32_destroy
    JP C,compile32_delete_return
    CALL exec32_mapping
    LD (CC32_PAGE),HL
    LD HL,CC32_UNIT_ID
    LD DE,CC32_UNIT
    LD BC,4
    LDIR
    LD DE,CC32_STACK
    LD BC,8
    LDIR
    LD HL,CC32_SOURCE
    LD DE,CC32_SOURCE_OWNER
    LD BC,4
    LDIR
    LD HL,(CC32_STACK)
    LD DE,(CC32_STACK+2)
    CALL vec_delete
    JP C,compile32_delete_return
    LD HL,(CC32_SCOPE_VECTOR)
    LD DE,(CC32_SCOPE_VECTOR+2)
    CALL vec_delete
    JP C,compile32_delete_return
    CALL compile32_release_source
    JP C,compile32_delete_return
    LD HL,(CC32_UNIT)
    LD DE,(CC32_UNIT+2)
    CALL unit32_release
    JP C,compile32_delete_return
    LD HL,(CC32_PAGE)
    CALL mm_page_free
    JP C,compile32_delete_return
    LD HL,(CC32_ID)
    LD DE,(CC32_ID+2)
    PUSH IX
    LD IX,CC32_NAMESPACE
    CALL record_delete
    POP IX
compile32_delete_return:
    PUSH AF
    POP BC
    POP HL
    CALL exec32_map
    PUSH BC
    POP AF
    RET

compile32_release_source:
    LD HL,(CC32_SOURCE_OWNER)
    LD DE,(CC32_SOURCE_OWNER+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP buf_release

compile32_clear_sem:
    ; Fixed 28-byte result: word stores avoid 27 repeated LDIR iterations.
    LD HL,0
    LD (CC32_SEM+0),HL
    LD (CC32_SEM+2),HL
    LD (CC32_SEM+4),HL
    LD (CC32_SEM+6),HL
    LD (CC32_SEM+8),HL
    LD (CC32_SEM+10),HL
    LD (CC32_SEM+12),HL
    LD (CC32_SEM+14),HL
    LD (CC32_SEM+16),HL
    LD (CC32_SEM+18),HL
    LD (CC32_SEM+20),HL
    LD (CC32_SEM+22),HL
    LD (CC32_SEM+24),HL
    LD (CC32_SEM+26),HL
    XOR A
    RET
; HL=new Bison state. State changes only after successful frame publication.
compile32_push:
    LD (CC32_NEW_STATE),HL
    CALL parser_stack32_append
    RET C
    LD HL,(CC32_NEW_STATE)
    LD (CC32_STATE),HL
    XOR A
    RET
; HL=number of RHS frames. A reduction may be empty, but not remove state0.
compile32_reduce_begin:
    LD (CC32_RULE_LENGTH),HL
    LD HL,(CC32_PARSER)
    LD DE,(CC32_PARSER+2)
    CALL parser_stack32_length
    RET C
    LD BC,(CC32_RULE_LENGTH)
    OR A
    SBC HL,BC
    JR NC,compile32_reduce_difference
    DEC DE
    LD A,D
    AND E
    CP 255
    JR Z,compile32_stack_error
compile32_reduce_difference:
    LD A,H
    OR L
    OR D
    OR E
    JR Z,compile32_stack_error
    LD (CC32_RHS),HL
    LD (CC32_RHS+2),DE
    XOR A
    RET
; HL=zero-based RHS offset -> copied frame at CC32_FRAME. Never expose a
; pointer into a vector page to a semantic action which calls other helpers.
compile32_rhs:
    LD DE,(CC32_RULE_LENGTH)
    OR A
    SBC HL,DE
    JR NC,compile32_stack_error
    ADD HL,DE
    LD BC,(CC32_RHS)
    ADD HL,BC
    LD DE,(CC32_RHS+2)
    JR NC,compile32_rhs_index
    INC DE
compile32_rhs_index:
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(CC32_PARSER)
    LD DE,(CC32_PARSER+2)
    CALL parser_stack32_view
    RET C
    LD DE,CC32_FRAME
    LD BC,32
    LDIR
    LD HL,CC32_FRAME
    XOR A
    RET
; Empty mid-rule actions inspect an already shifted predecessor. Distance
; must be positive and cannot address the initial parser state frame.
compile32_previous:
    LD A,H
    OR L
    JR Z,compile32_stack_error
    LD B,H
    LD C,L
    LD HL,(CC32_RHS)
    LD DE,(CC32_RHS+2)
    OR A
    SBC HL,BC
    JR NC,compile32_previous_ready
    LD A,D
    OR E
    JR Z,compile32_stack_error
    DEC DE
compile32_previous_ready:
    LD A,H
    OR L
    OR D
    OR E
    JR Z,compile32_stack_error
    JP compile32_rhs_index
; Semantic action has succeeded. Remove its RHS and recover the state for
; Bison's goto lookup; CC32_SEM remains the result to push after that lookup.
compile32_reduce_end:
    LD A,(PS32_SPILLED)
    OR A
    JR NZ,compile32_reduce_paged
    LD HL,(CC32_RHS+2)
    LD A,H
    OR L
    JP NZ,compile32_stack_error
    LD HL,(CC32_RHS)
    LD A,H
    OR L
    JP Z,compile32_stack_error
    LD DE,(PS32_CACHE)
    OR A
    SBC HL,DE
    JR C,compile32_reduce_inline
    JP NZ,compile32_stack_error
compile32_reduce_inline:
    ADD HL,DE
    LD (PS32_CACHE),HL
    DEC HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD DE,PS32_INLINE
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (CC32_STATE),DE
    XOR A
    RET
compile32_reduce_paged:
    LD HL,(CC32_RHS)
    LD DE,(CC32_RHS+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,compile32_stack_error
    LD HL,(CC32_PARSER)
    LD DE,(CC32_PARSER+2)
    CALL parser_stack32_length
    RET C
    LD BC,(CC32_RHS)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(CC32_RHS+2)
    SBC HL,BC
    JP C,compile32_stack_error
    LD HL,CC32_RHS
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(CC32_PARSER)
    LD DE,(CC32_PARSER+2)
    CALL parser_stack32_resize
    RET C
    LD HL,(CC32_RHS)
    LD DE,(CC32_RHS+2)
    LD A,H
    OR L
    DEC HL
    JR NZ,compile32_predecessor
    DEC DE
compile32_predecessor:
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(CC32_PARSER)
    LD DE,(CC32_PARSER+2)
    CALL parser_stack32_view
    RET C
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD (CC32_STATE),DE
    XOR A
    RET
compile32_stack_error:
    LD A,MM_E_PARSE_STACK
    SCF
    RET

; B8 compiler-private frame vector. The unit owns all semantic IDs, so
; removed frames have no SV owners to release. Their bytes are cleared on
; the next append, which always writes all 32 bytes before publishing length.
PS32_ACTIVE EQU 0xE4BA
PS32_VALID EQU 0xc800
PS32_VECTOR EQU 0xc804
PS32_PAGE EQU 0xc808
PS32_OFFSET EQU 0xc80a
PS32_CACHE EQU 0xc810
PS32_INDEX EQU 0xc830
PS32_BYTE_INDEX EQU 0xc834
PS32_DATA_VALID EQU 0xc838
PS32_DATA_KEY EQU 0xc83a
PS32_DATA_PAGE EQU 0xc83e
PS32_DATA_BASE EQU 0xc840
PS32_SPILLED EQU 0xC842
PS32_INLINE EQU 0xCE00
parser_stack32_prepare:
    LD A,(PS32_ACTIVE)
    OR A
    JR NZ,parser_stack32_active
    LD (PS32_VALID),A
parser_stack32_active:
    LD A,1
    LD (PS32_ACTIVE),A
    LD A,(PS32_SPILLED)
    OR A
    RET Z
    LD A,(PS32_VALID)
    OR A
    RET NZ
    LD HL,(CC32_PARSER)
    LD DE,(CC32_PARSER+2)
    LD (PS32_VECTOR),HL
    LD (PS32_VECTOR+2),DE
    LD (VC_ID),HL
    LD (VC_ID+2),DE
    CALL vec_load
    RET C
    LD HL,VC_CACHE
    LD DE,PS32_CACHE
    LD BC,32
    LDIR
    PUSH IX
    LD IX,VC_NAMESPACE
    LD HL,(PS32_VECTOR)
    LD DE,(PS32_VECTOR+2)
    CALL id_get
    POP IX
    RET C
    LD (PS32_PAGE),HL
    LD (PS32_OFFSET),DE
    XOR A
    LD (PS32_DATA_VALID),A
    INC A
    LD (PS32_VALID),A
    XOR A
    RET
parser_stack32_length:
    CALL parser_stack32_prepare
    RET C
    LD HL,(PS32_CACHE)
    LD DE,(PS32_CACHE+2)
    XOR A
    RET
parser_stack32_publish:
    LD A,(PS32_SPILLED)
    OR A
    RET Z
    LD HL,(PS32_PAGE)
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,(PS32_OFFSET)
    LD DE,0xD000
    ADD HL,DE
    EX DE,HL
    LD HL,PS32_CACHE
    LD BC,4
    LDIR
    XOR A
    RET
parser_stack32_append:
    LD A,(PS32_SPILLED)
    OR A
    JR NZ,parser_stack32_append_general
    LD HL,(PS32_CACHE+2)
    LD A,H
    OR L
    JP NZ,compile32_stack_error
    LD HL,(PS32_CACHE)
    LD A,H
    OR A
    JP NZ,compile32_stack_error
    LD A,L
    CP 16
    JR NC,parser_stack32_append_general
    LD (PS32_INDEX),HL
    LD DE,0
    LD (PS32_INDEX+2),DE
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD DE,PS32_INLINE
    ADD HL,DE
    JR parser_stack32_write
parser_stack32_append_general:
    CALL parser_stack32_prepare
    RET C
    LD HL,PS32_CACHE
    LD DE,PS32_INDEX
    LD BC,4
    LDIR
    LD HL,(PS32_CACHE)
    LD DE,(PS32_CACHE+2)
    INC HL
    LD A,H
    OR L
    JR NZ,parser_stack32_count
    INC DE
    LD A,D
    OR E
    JP Z,buf_overflow
parser_stack32_count:
    LD (VC_COUNT),HL
    LD (VC_COUNT+2),DE
    LD BC,(PS32_CACHE+4)
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    EX DE,HL
    LD DE,(PS32_CACHE+6)
    SBC HL,DE
    JR C,parser_stack32_room
    LD A,H
    OR L
    OR B
    OR C
    JR Z,parser_stack32_room
    LD HL,(CC32_PARSER)
    LD DE,(CC32_PARSER+2)
    CALL vec_resize
    RET C
    LD A,(PS32_SPILLED)
    OR A
    JR NZ,parser_stack32_grown
    ; The successful resize now owns a complete page. Copy the live inline
    ; frames before switching representations; no semantic owner is moved.
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    LD HL,(VC_CACHE+8)
    LD DE,(VC_CACHE+10)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    EX DE,HL
    LD HL,PS32_INLINE
    LD BC,512
    LDIR
    LD A,1
    LD (PS32_SPILLED),A
    XOR A
    LD (PS32_VALID),A
parser_stack32_grown:
    CALL parser_stack32_prepare
    RET C
    LD HL,PS32_INDEX
    LD DE,PS32_CACHE
    LD BC,4
    LDIR
    CALL parser_stack32_publish
parser_stack32_room:
    CALL parser_stack32_address
    RET C
parser_stack32_write:
    LD DE,(CC32_NEW_STATE)
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    LD (HL),0
    INC HL
    LD (HL),0
    INC HL
    EX DE,HL
    LD HL,CC32_SEM
    LD BC,28
    ; Fixed frame payload: LDI costs 16 T-states per byte, LDIR repeats in 21.
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LDI
    LD HL,PS32_CACHE
    INC (HL)
    JR NZ,parser_stack32_append_done
    INC HL
    INC (HL)
    JR NZ,parser_stack32_append_done
    INC HL
    INC (HL)
    JR NZ,parser_stack32_append_done
    INC HL
    INC (HL)
parser_stack32_append_done:
    JP parser_stack32_publish
; Return a borrowed window-D view; caller consumes it before any helper.
parser_stack32_view:
    CALL parser_stack32_prepare
    RET C
    LD HL,(VC_INDEX)
    LD DE,(PS32_CACHE)
    OR A
    SBC HL,DE
    LD HL,(VC_INDEX+2)
    LD DE,(PS32_CACHE+2)
    SBC HL,DE
    JP NC,mm_range
    LD HL,VC_INDEX
    LD DE,PS32_INDEX
    LD BC,4
    LDIR
    JP parser_stack32_address
parser_stack32_resize:
    CALL parser_stack32_prepare
    RET C
    ; This internal entry only removes borrowed frames after a reduction.
    LD HL,(PS32_CACHE)
    LD DE,(VC_COUNT)
    OR A
    SBC HL,DE
    LD HL,(PS32_CACHE+2)
    LD DE,(VC_COUNT+2)
    SBC HL,DE
    JP C,mm_range
    LD HL,VC_COUNT
    LD DE,PS32_CACHE
    LD BC,4
    LDIR
    JP parser_stack32_publish
parser_stack32_address:
    LD A,(PS32_SPILLED)
    OR A
    JR NZ,parser_stack32_paged_address
    LD HL,(PS32_INDEX)
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD DE,PS32_INLINE
    ADD HL,DE
    XOR A
    RET
parser_stack32_paged_address:
    LD A,(PS32_INDEX+3)
    AND 0xF8
    JP NZ,buf_overflow
    ; Low seven index bits select one of 128 aligned frames in this page.
    LD A,(PS32_INDEX)
    AND 127
    LD L,A
    LD H,0
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD (PS32_BYTE_INDEX),HL
    ; Full u32 page index = frame index / 128.
    LD HL,(PS32_INDEX+1)
    LD A,(PS32_INDEX+3)
    LD E,A
    LD D,0
    LD A,(PS32_INDEX)
    ADD A,A
    ADC HL,HL
    RL E
    LD A,(PS32_DATA_VALID)
    OR A
    JR Z,parser_stack32_resolve
    LD BC,(PS32_DATA_KEY)
    OR A
    SBC HL,BC
    JR NZ,parser_stack32_resolve
    EX DE,HL
    LD BC,(PS32_DATA_KEY+2)
    OR A
    SBC HL,BC
    JR NZ,parser_stack32_resolve
    JR parser_stack32_map
parser_stack32_resolve:
    LD HL,(PS32_INDEX+1)
    LD A,(PS32_INDEX+3)
    LD E,A
    LD D,0
    LD A,(PS32_INDEX)
    ADD A,A
    ADC HL,HL
    RL E
    LD (PS32_DATA_KEY),HL
    LD (PS32_DATA_KEY+2),DE
    LD HL,(PS32_INDEX)
    LD DE,(PS32_INDEX+2)
    LD B,5
parser_stack32_bytes:
    ADD HL,HL
    RL E
    RL D
    DJNZ parser_stack32_bytes
    LD (BF_POS),HL
    LD (BF_POS+2),DE
    LD HL,(PS32_CACHE+8)
    LD DE,(PS32_CACHE+10)
    CALL buf_page
    RET C
    LD (PS32_DATA_PAGE),HL
    LD HL,(PS32_BYTE_INDEX)
    LD A,H
    AND 15
    LD H,A
    EX DE,HL
    OR A
    SBC HL,DE
    LD (PS32_DATA_BASE),HL
    LD A,1
    LD (PS32_DATA_VALID),A
parser_stack32_map:
    ; Semantic helpers may remap D, so this frame-copy entry must select it.
    ; There are no helper calls while the 32 contiguous bytes are copied.
    LD HL,(PS32_DATA_PAGE)
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,(PS32_BYTE_INDEX)
    LD A,H
    AND 15
    LD H,A
    LD DE,(PS32_DATA_BASE)
    ADD HL,DE
    LD DE,0xD000
    ADD HL,DE
    XOR A
    RET
