; One synchronous Z80 step; callers may switch compiler/execution contexts
; between steps. Source positions are initialized before the first request. No user code
; or callback can enter this context during a step.
compiler32_step:
    PUSH IX
    PUSH IY
    LD A,(CC32_BUSY)
    OR A
    JR NZ,compiler32_busy
    LD A,1
    LD (CC32_BUSY),A
    CALL compiler32_step_inner
    PUSH AF
    XOR A
    LD (CC32_BUSY),A
    POP AF
    JR NC,compiler32_step_return
    CALL parser32_failed
compiler32_step_return:
    POP IY
    POP IX
    RET
compiler32_busy:
    LD A,MM_E_BUSY
    SCF
    JR compiler32_step_return
compiler32_step_inner:
    LD A,(CC32_STARTED)
    OR A
    JR NZ,compiler32_next_event
    CALL source32_prepare
    RET C
    LD A,1
    LD (CC32_STARTED),A
compiler32_next_event:
    CALL parser32_next
    RET C
    CP 3
    JR NZ,compiler32_event
    LD A,(CC42_FIRST_ERROR)
    OR A
    SCF
    RET NZ
    CALL collect32_finish
    RET C
    JP phase32_compile_done
compiler32_event:
    CP 2
    JR Z,compiler32_reduce
    CALL lexer32_next
    RET C
    JP parser32_feed
compiler32_reduce:
    CALL semantic32_dispatch
    RET C
    CALL parser32_reduce_done
    RET C
    LD HL,(CC32_REQUEST)
    LD DE,(CC32_REQUEST+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD A,5
    OR A
    RET
compiler32_parse:
    CALL compiler32_step
    RET C
    CP 5
    RET Z
    CP 3
    JR NZ,compiler32_parse
    XOR A
    RET
