m2_set_op_line:
    LD DE,(SEM_LINE)
    LD (IX+12),E
    LD (IX+13),D
    RET
m2_new_op:
    LD HL,(IMAGE_OP_COUNT)
    INC HL
    LD DE,OP_CAPACITY+1
    OR A
    SBC HL,DE
    JP NC,m2_error_op_capacity
    ADD HL,DE
    LD (IMAGE_OP_COUNT),HL
    PUSH HL
    CALL resolve_op
    PUSH HL
    POP IX
    LD B,OP_SIZE
    XOR A
m2_zero_op:
    LD (HL),A
    INC HL
    DJNZ m2_zero_op
    POP HL
    RET
m2_link_next:
    LD BC,4
    JP m2_link
m2_link_sibling:
    LD BC,8
m2_link:
    PUSH DE
    PUSH BC
    CALL resolve_op
    POP BC
    ADD HL,BC
    POP DE
    LD (HL),E
    INC HL
    LD (HL),D
    RET

m2_error_source:
    LD A,E_SOURCE
    LD HL,m2_msg_source
    JP m2_fail
m2_error_lexical:
    LD A,E_LEXICAL
    LD HL,m2_msg_lexical
    JP m2_fail
m2_error_syntax:
    LD A,E_SYNTAX
    LD HL,m2_msg_syntax
    JP m2_fail
m2_error_unsupported:
    LD A,E_UNSUPPORTED
    LD HL,m2_msg_unsupported
    JP m2_fail
m2_error_constants:
    LD A,E_CONSTANTS
    LD HL,m2_msg_constants
    JP m2_fail
m2_error_sv_capacity:
    LD A,E_SV_CAPACITY
    LD HL,m2_msg_sv
    JP m2_fail
m2_error_op_capacity:
    LD A,E_OP_CAPACITY
    LD HL,m2_msg_op
    JP m2_fail
m2_error_parser_capacity:
    LD A,E_PARSER_CAPACITY
    LD HL,m2_msg_parser
m2_fail:
    LD (ERROR_CODE),A
    LD SP,CPU_STACK_TOP
    CALL m2_write_message
    LD HL,m2_msg_location
    CALL m2_write_message
    LD HL,(ERROR_LINE)
    XOR A
    LD (DECIMAL_STARTED),A
    LD DE,10000
    CALL m2_decimal_digit
    LD DE,1000
    CALL m2_decimal_digit
    LD DE,100
    CALL m2_decimal_digit
    LD DE,10
    CALL m2_decimal_digit
    LD A,1
    LD (DECIMAL_STARTED),A
    LD DE,1
    CALL m2_decimal_digit
    LD HL,m2_msg_end
    CALL m2_write_message
    LD A,(ERROR_CODE)
    JP machine_exit
m2_write_message:
    LD A,(HL)
    OR A
    RET Z
    OUT (PORT_STDERR),A
    INC HL
    JP m2_write_message
m2_decimal_digit:
    LD C,48
m2_decimal_loop:
    OR A
    SBC HL,DE
    JP C,m2_decimal_ready
    INC C
    JP m2_decimal_loop
m2_decimal_ready:
    ADD HL,DE
    LD A,C
    CP 48
    JP NZ,m2_decimal_emit
    LD A,(DECIMAL_STARTED)
    OR A
    RET Z
m2_decimal_emit:
    LD A,1
    LD (DECIMAL_STARTED),A
    LD A,C
    OUT (PORT_STDERR),A
    RET
m2_msg_source: DB "Z80 source capacity error",0
m2_msg_lexical: DB "Z80 lexical error",0
m2_msg_syntax: DB "Z80 syntax error",0
m2_msg_unsupported: DB "Z80 unsupported syntax",0
m2_msg_constants: DB "Z80 constant capacity error",0
m2_msg_sv: DB "Z80 SV capacity error",0
m2_msg_op: DB "Z80 OP capacity error",0
m2_msg_parser: DB "Z80 parser stack capacity error",0
m2_msg_location: DB " at case.pl line ",0
m2_msg_end: DB ".",10,0
INCLUDE "../m3-compiler.inc"
m2_code_end:
