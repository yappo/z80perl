; Execution core; the including program supplies the reset vector and ENTRY.
ORG 0x0100
boot:
    DI
    LD SP,CPU_STACK_TOP
    LD HL,VALUE_BASE
    LD (VALUE_SP),HL
    LD (VALUE_HIGH_WATER),HL
    LD HL,0
    LD (CURRENT_OP),HL
    XOR A
    LD (ERROR_CODE),A
    LD HL,SCOPE_BASE
    LD (SCOPE_SP),HL
    LD (SCOPE_HIGH_WATER),HL
    LD A,1
    OUT (PORT_PHASE),A
    LD HL,(IMAGE_MAGIC)
    LD DE,0x505A
    OR A
    SBC HL,DE
    JP NZ,error_image
    LD HL,(IMAGE_VERSION)
    LD DE,ABI_VERSION
    OR A
    SBC HL,DE
    JP NZ,error_image
    LD HL,(IMAGE_OP_COUNT)
    LD DE,OP_CAPACITY+1
    OR A
    SBC HL,DE
    JP NC,error_image
    LD HL,(IMAGE_SV_COUNT)
    LD DE,SV_CAPACITY+1
    OR A
    SBC HL,DE
    JP NC,error_image
    CALL sv_pool_slots_init
    CALL pv_storage_init
    CALL m16_loop_init
    CALL m12_prepare_named
    LD A,2
    OUT (PORT_PHASE),A
    LD HL,(IMAGE_ENTRY)

; HL is the next OP ID returned by its handler. 0 ends the run.
runops:
    LD A,H
    OR L
    JR Z,runops_done
    LD (CURRENT_OP),HL
    ; Reserve 128 bytes for the bounded M3 helper call chains.
    LD HL,0
    ADD HL,SP
    LD DE,CPU_STACK_MIN+128
    OR A
    SBC HL,DE
    JP C,error_cpu_stack
    LD HL,(CURRENT_OP)
    CALL resolve_op
    PUSH HL
    POP IX
    LD HL,(CURRENT_OP)
    LD A,L
    OUT (PORT_TRACE_LOW),A
    LD A,H
    OUT (PORT_TRACE_HIGH),A
    LD L,(IX+12)
    LD H,(IX+13)
    LD (ERROR_LINE),HL
    LD A,(IX+0)
    OR A
    JP Z,error_op
    CP OP_KIND_COUNT+1
    JP NC,error_op
    DEC A
    LD L,A
    LD H,0
    ADD HL,HL
    LD DE,m3_handlers
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
dispatch_checked:
    LD L,(IX+2)
    LD H,(IX+3)
    PUSH HL
    OR A
    SBC HL,DE
    JP NZ,error_op
    POP HL
    CALL call_handler
    JR runops
call_handler:
    JP (HL)

runops_done:
    LD A,(MARK_COUNT)
    OR A
    JP NZ,m14_error_mark
    LD HL,(SCOPE_SP)
    LD DE,SCOPE_BASE
    OR A
    SBC HL,DE
    JP NZ,m3_error_scope
    LD HL,(VALUE_SP)
    LD DE,VALUE_BASE
    OR A
    SBC HL,DE
    JP NZ,error_stack_remains
    XOR A
    JP machine_exit

; Resolve IDs within the current resident layout.
; Input HL=id; output HL=resident address; clobber AF,DE.
resolve_op:
    LD A,H
    OR L
    JP Z,error_op
    PUSH HL
    LD DE,(IMAGE_OP_COUNT)
    OR A
    SBC HL,DE
    JR C,resolve_op_valid
    JP NZ,error_op
resolve_op_valid:
    POP HL
    DEC HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD DE,OP_BASE
    ADD HL,DE
    RET
resolve_sv:
    CALL resolve_sv_raw
    LD A,(HL)
    OR A
    JR NZ,m16_resolve_nonundef
    ; Readonly belongs to the source slot, not to a copied undef value.
    INC HL
    BIT 7,(HL)
    DEC HL
    RET Z
    LD HL,SHARED_UNDEF
    RET
m16_resolve_nonundef:
    CP SV_SUBSTR
    JP Z,m19_read_alias
    CP SV_HALIAS
    JP Z,m17_read_alias
    CP SV_ALIAS
    RET NZ
    JP m15_read_alias
resolve_sv_raw:
    LD A,H
    OR L
    JR Z,sv_resolve_undef
    LD A,H
    CP 1
    JR C,m3_resolve_constant
    JR NZ,sv_resolve_dynamic
    LD A,L
    OR A
    JR Z,m3_resolve_constant
sv_resolve_dynamic:
    CALL sv_pool_address
    LD A,(HL)
    CP 255
    JP Z,error_sv
    PUSH HL
    LD DE,6
    ADD HL,DE
    LD A,(HL)
    INC HL
    OR (HL)
    POP HL
    JP Z,error_sv
    RET
sv_resolve_undef:
    LD HL,SHARED_UNDEF
    RET
m3_resolve_constant:
    PUSH HL
    LD DE,(IMAGE_SV_COUNT)
    OR A
    SBC HL,DE
    JR C,m3_constant_valid
    JP NZ,error_sv
m3_constant_valid:
    POP HL
    DEC HL
    LD DE,SV_BASE
m3_sv_address:
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,DE
    RET

; Push an SV ID; the CPU's call stack is not the expression value stack.
push_sv:
    CALL sv_retain
; Transfer an already-owned reference; allocation and pop do not add owners.
push_owned_sv:
    PUSH HL
    LD HL,(VALUE_SP)
    LD DE,VALUE_END
    OR A
    SBC HL,DE
    JP NC,error_overflow
    LD HL,(VALUE_SP)
    POP DE
    LD (HL),E
    INC HL
    LD (HL),D
    INC HL
    LD (VALUE_SP),HL
    PUSH HL
    LD DE,(VALUE_HIGH_WATER)
    OR A
    SBC HL,DE
    POP HL
    RET C
    LD (VALUE_HIGH_WATER),HL
    RET

pp_padsv:
pp_gvsv:
    LD L,(IX+10)
    LD H,(IX+11)
    CALL binding_slot
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL push_sv
    JP op_next
pp_const:
    LD L,(IX+10)
    LD H,(IX+11)
    PUSH HL
    CALL resolve_sv
    POP HL
    CALL push_sv
    JP op_next

; PRINT consumes argument count values and returns a true IV.
; Consume that many IDs from the stack in original left-to-right order.
pp_print:
    BIT 4,(IX+1)
    JR Z,m14_print_static
    CALL m14_output_range
    JR print_argument
m14_print_static:
    LD L,(IX+10)
    LD H,(IX+11)
    LD A,H
    OR L
    JP Z,error_arguments
    PUSH HL
    LD DE,VALUE_CAPACITY+1
    OR A
    SBC HL,DE
    JP NC,error_arguments
    POP HL
    ADD HL,HL
    EX DE,HL
    LD HL,(VALUE_SP)
    LD (PRINT_END),HL
    OR A
    SBC HL,DE
    JP C,error_underflow
    PUSH HL
    LD DE,(VALUE_FLOOR)
    OR A
    SBC HL,DE
    JP C,error_underflow
    POP HL
    LD (PRINT_CURSOR),HL
    LD (VALUE_SP),HL
    LD HL,0
    LD (OUTPUT_OWNER),HL
print_argument:
    ; PRINT owns the argument range after it leaves the value stack.
    LD HL,(OUTPUT_OWNER)
    CALL sv_release
    LD HL,0
    LD (OUTPUT_OWNER),HL
    LD HL,(PRINT_CURSOR)
    LD DE,(PRINT_END)
    OR A
    SBC HL,DE
    JP Z,m10_print_result
    LD HL,(PRINT_CURSOR)
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD (PRINT_CURSOR),HL
    EX DE,HL
    LD (OUTPUT_OWNER),HL
    CALL resolve_sv
    LD A,(HL)
    CP SV_UNDEF
    JR Z,print_argument
    CP SV_IV
    JP Z,m3_print_iv
    CP SV_RV
    JP Z,m18_print_rv
    CP SV_CODE
    JP Z,m12_print_code
    CP SV_PV
    JR NZ,error_type
    INC HL
    LD A,(HL)
    OR A
    JR NZ,error_bank
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    EX DE,HL
    CALL check_string
print_bytes:
    LD A,B
    OR C
    JR Z,print_argument
    LD A,(HL)
    OUT (PORT_STDOUT),A
    INC HL
    DEC BC
    JR print_bytes

; HL=start, BC=length. Reject wraparound and reads outside constant storage.
check_string:
    PUSH BC
    PUSH HL
    CALL pv_is_dynamic
    POP HL
    POP BC
    JR C,m10_check_heap_string
    PUSH HL
    LD DE,CONST_BASE
    OR A
    SBC HL,DE
    JR C,error_string
    POP HL
    PUSH HL
    ADD HL,BC
    JR C,error_string
    LD DE,CONST_END
    OR A
    SBC HL,DE
    JR C,string_valid
    JR NZ,error_string
string_valid:
    POP HL
    RET
m10_check_heap_string:
    PUSH HL
    PUSH BC
    CALL pv_header
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    LD DE,4
    OR A
    SBC HL,DE
    POP BC
    JR C,error_string
    OR A
    SBC HL,BC
    JR C,error_string
    POP HL
    RET
op_next:
    LD L,(IX+4)
    LD H,(IX+5)
    RET

error_underflow:
    LD A,E_UNDERFLOW
    JR runtime_error
error_overflow:
    LD A,E_OVERFLOW
    JR runtime_error
error_op:
    LD A,E_OP
    JR runtime_error
error_sv:
    LD A,E_SV
    JR runtime_error
error_type:
    LD A,E_TYPE
    JR runtime_error
error_bank:
    LD A,E_BANK
    JR runtime_error
error_string:
    LD A,E_STRING
    JR runtime_error
error_cpu_stack:
    LD A,E_CPU_STACK
    JR runtime_error
error_stack_remains:
    LD A,E_STACK_REMAINS
    JR runtime_error
error_arguments:
    LD A,E_ARGUMENTS
    JR runtime_error
error_image:
    LD A,E_IMAGE
runtime_error:
    LD HL,m3_msg_runtime
    CP E_TYPE
    JP NZ,m2_fail
    LD HL,m3_msg_type
    JP m2_fail
machine_exit:
    LD (ERROR_CODE),A
    LD A,3
    OUT (PORT_PHASE),A
    LD A,(ERROR_CODE)
    OUT (PORT_EXIT),A
stopped:
    HALT
    JR stopped
error_message:
    DB "M1 runtime error",10
error_message_end:
