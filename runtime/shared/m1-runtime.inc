; M1 execution core. The including program owns the reset vector and ENTRY.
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
    LD A,2
    OUT (PORT_PHASE),A
    LD HL,(IMAGE_ENTRY)

; HL is the next OP ID returned by its handler. 0 ends the run.
runops:
    LD A,H
    OR L
    JP Z,runops_done
    LD (CURRENT_OP),HL
    ; Keep enough room for M1's bounded, nonrecursive helper calls.
    LD HL,0
    ADD HL,SP
    LD DE,CPU_STACK_MIN+32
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
    ; A hand-built image must not dispatch arbitrary addresses.
    LD A,(IX+0)
    CP OP_CONST
    JP Z,dispatch_const
    CP OP_PRINT
    JP NZ,error_op
    LD DE,pp_print
    JP dispatch_checked
dispatch_const:
    LD DE,pp_const
dispatch_checked:
    LD L,(IX+2)
    LD H,(IX+3)
    PUSH HL
    OR A
    SBC HL,DE
    JP NZ,error_op
    POP HL
    CALL call_handler
    JP runops
call_handler:
    JP (HL)

runops_done:
    LD HL,(VALUE_SP)
    LD DE,VALUE_BASE
    OR A
    SBC HL,DE
    JP NZ,error_stack_remains
    XOR A
    JP machine_exit

; Resolve stable IDs in one place. Banked storage may replace these later.
; Input HL=id; output HL=resident address; clobber AF,DE.
resolve_op:
    LD A,H
    OR L
    JP Z,error_op
    PUSH HL
    LD DE,(IMAGE_OP_COUNT)
    OR A
    SBC HL,DE
    JP C,resolve_op_valid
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
    LD A,H
    OR L
    JP Z,error_sv
    PUSH HL
    LD DE,(IMAGE_SV_COUNT)
    OR A
    SBC HL,DE
    JP C,resolve_sv_valid
    JP NZ,error_sv
resolve_sv_valid:
    POP HL
    DEC HL
    ADD HL,HL
    ADD HL,HL
    ADD HL,HL
    LD DE,SV_BASE
    ADD HL,DE
    RET

; Push an SV ID; the CPU's call stack is not the expression value stack.
push_sv:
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

pp_const:
    LD L,(IX+10)
    LD H,(IX+11)
    PUSH HL
    CALL resolve_sv
    POP HL
    CALL push_sv
    JP op_next

; PRINT is a statement in the minimal language. operand is argument count.
; Consume that many IDs from the stack in original left-to-right order.
pp_print:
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
    LD DE,VALUE_BASE
    OR A
    SBC HL,DE
    JP C,error_underflow
    POP HL
    LD (PRINT_CURSOR),HL
    LD (VALUE_SP),HL
print_argument:
    LD HL,(PRINT_CURSOR)
    LD DE,(PRINT_END)
    OR A
    SBC HL,DE
    JP Z,op_next
    LD HL,(PRINT_CURSOR)
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD (PRINT_CURSOR),HL
    EX DE,HL
    CALL resolve_sv
    LD A,(HL)
    CP SV_UNDEF
    JP Z,print_argument
    CP SV_PV
    JP NZ,error_type
    INC HL
    LD A,(HL)
    OR A
    JP NZ,error_bank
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
    JP Z,print_argument
    LD A,(HL)
    OUT (PORT_STDOUT),A
    INC HL
    DEC BC
    JP print_bytes

; HL=start, BC=length. Reject wraparound and reads outside constant storage.
check_string:
    PUSH HL
    LD DE,CONST_BASE
    OR A
    SBC HL,DE
    JP C,error_string
    POP HL
    PUSH HL
    ADD HL,BC
    JP C,error_string
    LD DE,CONST_END
    OR A
    SBC HL,DE
    JP C,string_valid
    JP NZ,error_string
string_valid:
    POP HL
    RET
op_next:
    LD L,(IX+4)
    LD H,(IX+5)
    RET

error_underflow:
    LD A,E_UNDERFLOW
    JP runtime_error
error_overflow:
    LD A,E_OVERFLOW
    JP runtime_error
error_op:
    LD A,E_OP
    JP runtime_error
error_sv:
    LD A,E_SV
    JP runtime_error
error_type:
    LD A,E_TYPE
    JP runtime_error
error_bank:
    LD A,E_BANK
    JP runtime_error
error_string:
    LD A,E_STRING
    JP runtime_error
error_cpu_stack:
    LD A,E_CPU_STACK
    JP runtime_error
error_stack_remains:
    LD A,E_STACK_REMAINS
    JP runtime_error
error_arguments:
    LD A,E_ARGUMENTS
    JP runtime_error
error_image:
    LD A,E_IMAGE
runtime_error:
    ; Terminal internal failure, not the Perl source-level die operation.
    LD (ERROR_CODE),A
    LD SP,CPU_STACK_TOP
    LD HL,error_message
    LD B,error_message_end-error_message
error_bytes:
    LD A,(HL)
    OUT (PORT_STDERR),A
    INC HL
    DJNZ error_bytes
    LD A,(ERROR_CODE)
machine_exit:
    LD (ERROR_CODE),A
    LD A,3
    OUT (PORT_PHASE),A
    LD A,(ERROR_CODE)
    OUT (PORT_EXIT),A
stopped:
    HALT
    JP stopped
error_message:
    DB "M1 runtime error",10
error_message_end:
runtime_end:
