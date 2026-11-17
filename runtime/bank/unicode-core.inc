; CORE code references reuse the existing OP implementations. The argument
; AV keeps aliases alive while the ordinary operand stack is prepared.
C51_SAVED_OP EQU 0xEAA0
C51_CORE_INDEX EQU 0xEAC0
C51_CORE_ERROR EQU 0xEAC4

core51_native:
    LD A,D
    OR E
    OR H
    JP NZ,universal34_arguments
    LD A,(UN34_NATIVE)
    CP 22
    JR NC,core51_multi
    LD A,L
    CP 2
    JP NC,universal34_arguments
    JR core51_prepare
core51_multi:
    LD A,L
    CP 2
    JP C,universal34_arguments
    LD A,(UN34_NATIVE)
    CP 24
    LD A,L
    JR Z,core51_substr_count
    CP 4
    JP NC,universal34_arguments
    JR core51_prepare
core51_substr_count:
    CP 5
    JP NC,universal34_arguments
core51_prepare:
    LD HL,X32_OP
    LD DE,C51_SAVED_OP
    LD BC,32
    LDIR
    LD HL,X32_RIGHT
    LD DE,MR34_PART
    LD BC,4
    LDIR
    LD HL,0
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),HL
    LD (C51_CORE_INDEX),HL
    LD (C51_CORE_INDEX+2),HL
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    JP C,core51_failed
    LD HL,X32_CALL_BEGIN
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    JP C,core51_failed
    LD HL,(UN34_COUNT)
    LD A,H
    OR L
    JR NZ,core51_push_args
    LD A,95
    CALL io47_output_global
    JP C,core51_failed
    CALL run32_push_borrowed
    JP C,core51_failed
    LD HL,1
    LD (UN34_COUNT),HL
    JR core51_execute
core51_push_args:
    LD HL,(C51_CORE_INDEX)
    LD DE,(UN34_COUNT)
    OR A
    SBC HL,DE
    JR Z,core51_execute
    LD HL,C51_CORE_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(MR34_PART)
    LD DE,(MR34_PART+2)
    CALL av32_get
    JP C,core51_failed
    CALL run32_push_borrowed
    JP C,core51_failed
    LD HL,C51_CORE_INDEX
    CALL unicode51_increment
    JP C,core51_failed
    JR core51_push_args
core51_execute:
    XOR A
    LD (UL56_NATIVE),A
    LD A,(UN34_NATIVE)
    CP 21
    JR NZ,core56_execute_ready
    LD A,1
    LD (UL56_NATIVE),A
core56_execute_ready:
    LD HL,UN34_COUNT
    LD DE,X32_OP+16
    LD BC,4
    LDIR
    XOR A
    LD (X32_OP+2),A
    LD (X32_OP+3),A
    CALL core51_dispatch
    JP C,core51_failed
    CALL run32_pop
    JP C,core51_failed
    LD (UN34_RESULT),HL
    LD (UN34_RESULT+2),DE
    CALL core51_restore
    LD HL,(UN34_RESULT)
    LD DE,(UN34_RESULT+2)
    LD A,(UL56_NATIVE)
    OR A
    JP Z,universal34_result
    XOR A
    LD (UL56_NATIVE),A
    CALL universal34_result
    RET C
    JP unicode56_length_warning
core51_dispatch:
    LD A,(UN34_NATIVE)
    CP 19
    JP Z,unicode51_chr
    CP 20
    JP Z,unicode51_ord
    CP 21
    JP Z,run32_length
    CP 24
    JP Z,run32_substr
    CP 23
    JR NZ,core51_index
    LD A,1
    LD (X32_OP+2),A
core51_index:
    JP run32_index
core51_restore:
    LD HL,C51_SAVED_OP
    LD DE,X32_OP
    LD BC,32
    LDIR
    RET
core51_failed:
    LD (C51_CORE_ERROR),A
    XOR A
    LD (UL56_NATIVE),A
    CALL core51_restore
    LD A,(C51_CORE_ERROR)
    JP universal34_failed

