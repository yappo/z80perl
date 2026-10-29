; String eval requests share the module scheduler, but not %INC semantics.
; Module frame +32=1, +40 environment PAD (borrowed via caller unit),
; +44 caller pad, +48 caller args (borrowed via suspended execution),
; +52 result want, +53 last-single. All IDs remain 32 bit.
EV38_COUNTER EQU 0xC400
EV38_ENV EQU 0xCA20
EV38_VECTOR EQU 0xCA24
EV38_INDEX EQU 0xCA28
EV38_COUNT EQU 0xCA2C
EV38_PARENT EQU 0xCA30
EV38_BINDING EQU 0xCA34
EV38_NEW EQU 0xCA38
EV38_VALUE EQU 0xCA3C
EV38_PAD EQU 0xCA40
EV38_ARGS EQU 0xCA44
EV38_FLAGS EQU 0xCA48
EV38_GLOBAL EQU 0xCA4C
EV38_EXEC EQU 0xCA50
EV38_CALLS EQU 0xCA54
EV38_SCAN EQU 0xCA58

; Read an ID at HL without applying a record-specific offset.
eval38_id:
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD H,B
    LD L,C
    RET
run38_eval:
    CALL run32_pop_left
    RET C
    XOR A
    CALL alias32_resolve
    RET C
    CALL scalar32_key
    RET C
    LD (X32_REQUEST),HL
    LD (X32_REQUEST+2),DE
    CALL run32_cleanup
    RET C
    JP exception32_enter

; Called with the execution page selected, after request capture and before
; switching to the control page. VC_ITEM contains the ordinary frame fields.
eval38_capture:
    LD A,(X32_OP)
    CP 140
    RET NZ
    LD A,1
    LD (VC_ITEM+16),A
    LD HL,X32_OP+16
    LD DE,VC_ITEM+20
    LD BC,4
    LDIR
    LD HL,X32_PAD_ID
    LD BC,4
    LDIR
    LD HL,X32_ARGS
    LD BC,4
    LDIR
    LD A,(X32_WANT)
    LD (VC_ITEM+32),A
    RET

; Called on the module page before entering the child. No extra SV owners.
eval38_kind:
    CALL module32_map
    CALL module32_frame_read
    RET C
    LD A,(ML32_FRAME+32)
    OR A
    RET

; The source buffer is shared immutably with the request PV. The generated
; unit owns both its source and its name independently of the parent frame.
eval38_open:
    CALL module32_map
    LD HL,(ML32_FRAME)
    LD DE,(ML32_FRAME+2)
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    PUSH DE
    PUSH HL
    CALL buf_retain
    POP HL
    POP DE
    RET C
    LD (ML32_SOURCE),HL
    LD (ML32_SOURCE+2),DE
    CALL eval38_name_buffer
    JR C,eval38_open_fail
    CALL unit32_new
    JR C,eval38_open_fail
    LD (M32_UNIT),HL
    LD (M32_UNIT+2),DE
    CALL unit32_view
    JR C,eval38_open_fail
    LD DE,24
    ADD HL,DE
    EX DE,HL
    LD HL,ML32_SOURCE
    LD BC,8
    LDIR
    LD HL,0
    LD (ML32_SOURCE),HL
    LD (ML32_SOURCE+2),HL
    LD (ML32_NAME),HL
    LD (ML32_NAME+2),HL
    XOR A
    RET
eval38_open_fail:
    JP module32_open_done
eval38_name:
    DB "(eval "
; Decimal conversion uses unsigned metadata, not signed language IVs.
EV38_DECIMAL EQU 0xC404
EV38_CURSOR EQU 0xC408
EV38_DIGITS EQU 0xC410
eval38_name_buffer:
    LD HL,EV38_COUNTER
    CALL source32_increment
    RET C
    LD HL,EV38_COUNTER
    LD DE,EV38_DECIMAL
    LD BC,4
    LDIR
    LD HL,EV38_DIGITS+10
    LD (HL),41
    LD (EV38_CURSOR),HL
eval38_digit:
    LD HL,(EV38_DECIMAL)
    LD DE,(EV38_DECIMAL+2)
    XOR A
    LD B,32
eval38_divide:
    ADD HL,HL
    RL E
    RL D
    RLA
    CP 10
    JR C,eval38_divide_next
    SUB 10
    INC L
eval38_divide_next:
    DJNZ eval38_divide
    LD (EV38_DECIMAL),HL
    LD (EV38_DECIMAL+2),DE
    ADD A,48
    LD HL,(EV38_CURSOR)
    DEC HL
    LD (HL),A
    LD (EV38_CURSOR),HL
    LD HL,(EV38_DECIMAL)
    LD DE,(EV38_DECIMAL+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,eval38_digit
    LD HL,EV38_DIGITS+17
    LD DE,(EV38_CURSOR)
    OR A
    SBC HL,DE
    LD DE,0
    CALL buf_new
    RET C
    LD (ML32_NAME),HL
    LD (ML32_NAME+2),DE
    PUSH DE
    PUSH HL
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    POP HL
    POP DE
    CALL buf_page
    RET C
    CALL byte32_map
    EX DE,HL
    LD HL,eval38_name
    LD BC,6
    LDIR
    PUSH DE
    LD HL,EV38_DIGITS+11
    LD DE,(EV38_CURSOR)
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,(EV38_CURSOR)
    POP DE
    LDIR
    XOR A
    RET

; Compiler page remains selected on return. Clone binding metadata into the
; child unit, then share actual SVs with the parent pad. A child CV never
; borrows a binding record from a potentially destroyed parent unit.
eval38_seed:
    CALL exec32_mapping
    PUSH HL
    CALL module32_map
    LD HL,ML32_FRAME+36
    LD DE,VC_ITEM
    LD BC,16
    LDIR
    POP HL
    CALL exec32_map
    LD HL,VC_ITEM
    LD DE,EV38_EXEC
    LD BC,4
    LDIR
    LD DE,EV38_ENV
    LD BC,4
    LDIR
    LD DE,EV38_PARENT
    LD BC,4
    LDIR
    LD DE,EV38_ARGS
    LD BC,4
    LDIR
    CALL hints40_eval_seed
    RET C
    CALL machine32_execution_new
    RET C
    CALL exec32_mapping
    PUSH HL
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    JR C,eval38_seed_map_return
    LD HL,X32_PAD_ID
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    POP HL
    CALL exec32_map
    LD HL,VC_ITEM
    LD DE,EV38_PAD
    LD BC,4
    LDIR
    LD HL,(EV38_ENV)
    LD DE,(EV38_ENV+2)
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    LD (EV38_VECTOR),HL
    LD (EV38_VECTOR+2),DE
    CALL vec_length
    RET C
    LD (EV38_COUNT),HL
    LD (EV38_COUNT+2),DE
    LD HL,0
    LD (EV38_INDEX),HL
    LD (EV38_INDEX+2),HL
    LD (EV38_VALUE),HL
    LD (EV38_VALUE+2),HL
    LD (EV38_GLOBAL),HL
    LD (EV38_GLOBAL+2),HL
eval38_seed_next:
    LD HL,(EV38_INDEX)
    LD DE,(EV38_COUNT)
    OR A
    SBC HL,DE
    LD HL,(EV38_INDEX+2)
    LD DE,(EV38_COUNT+2)
    SBC HL,DE
    JP NC,eval38_seed_args
    LD HL,EV38_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(EV38_VECTOR)
    LD DE,(EV38_VECTOR+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,EV38_BINDING
    LD BC,4
    LDIR
    LD HL,(EV38_BINDING)
    LD DE,(EV38_BINDING+2)
    CALL binding32_read
    RET C
    LD A,(B32_CACHE+12)
    LD (EV38_FLAGS),A
    AND 16
    JR NZ,eval38_seed_our
    LD HL,EV38_BINDING
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    CALL eval38_find_value
    RET C
    LD (EV38_VALUE),HL
    LD (EV38_VALUE+2),DE
    JR eval38_seed_local
eval38_seed_our:
    LD HL,(B32_CACHE+28)
    LD DE,(B32_CACHE+30)
    CALL binding32_read
    RET C
    CALL eval38_clone_binding
    RET C
    LD (EV38_GLOBAL),HL
    LD (EV38_GLOBAL+2),DE
eval38_seed_local:
    LD HL,(EV38_BINDING)
    LD DE,(EV38_BINDING+2)
    CALL binding32_read
    RET C
    CALL eval38_clone_binding
    RET C
    LD (EV38_NEW),HL
    LD (EV38_NEW+2),DE
    CALL warning41_seed_unavailable
    RET C
    LD HL,(EV38_NEW)
    LD DE,(EV38_NEW+2)
    CALL binding32_view
    RET C
    LD DE,24
    ADD HL,DE
    LD (HL),1
    LD A,(EV38_FLAGS)
    AND 16
    JR Z,eval38_seed_pad
    LD DE,4
    ADD HL,DE
    EX DE,HL
    LD HL,EV38_GLOBAL
    LD BC,4
    LDIR
    JR eval38_seed_advance
eval38_seed_pad:
    ; Layout order must be installed before the compiler emits slot numbers.
    LD HL,EV38_NEW
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    CALL compiler32_pad_slot
    RET C
    LD HL,EV38_NEW
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    LD HL,EV38_VALUE
    LD DE,C32_VALUE
    LD BC,4
    LDIR
    LD HL,(EV38_PAD)
    LD DE,(EV38_PAD+2)
    CALL pad32_set
    RET C
eval38_seed_advance:
    LD HL,EV38_INDEX
    CALL call32_increment
    JP eval38_seed_next
eval38_clone_binding:
    LD HL,B32_CACHE
    LD DE,B32_NAME
    LD BC,4
    LDIR
    LD HL,0
    LD (B32_SCOPE),HL
    LD (B32_SCOPE+2),HL
    LD (B32_FUNCTION),HL
    LD (B32_FUNCTION+2),HL
    LD A,(B32_CACHE+12)
    LD (B32_FLAGS),A
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    JP binding32_new
eval38_seed_args:
    LD HL,(EV38_ARGS)
    LD DE,(EV38_ARGS+2)
    CALL sv32_retain
    RET C
    LD (VC_ITEM),HL
    LD (VC_ITEM+2),DE
    CALL exec32_mapping
    PUSH HL
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    JR C,eval38_seed_map_return
    LD HL,VC_ITEM
    LD DE,X32_ARGS
    LD BC,4
    LDIR
    XOR A
eval38_seed_map_return:
    PUSH AF
    POP BC
    POP HL
    CALL exec32_map
    PUSH BC
    POP AF
    RET

; Transfer the child's last result to the suspended eval frame, then use
; ordinary Perl-frame return handling (context, locals and exception depth).
eval38_return:
    CALL module32_map
    LD A,(ML32_FRAME+53)
    PUSH AF
    LD HL,(ML32_RESULT)
    LD DE,(ML32_RESULT+2)
    PUSH DE
    PUSH HL
    LD HL,0
    LD (ML32_RESULT),HL
    LD (ML32_RESULT+2),HL
    CALL module32_frame_pop
    POP BC
    POP DE
    JR C,eval38_pop_failed
    POP AF
    PUSH AF
    PUSH DE
    PUSH BC
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    POP HL
    POP DE
    LD (X32_LAST),HL
    LD (X32_LAST+2),DE
    POP AF
    LD (X32_LAST_SINGLE),A
    XOR A
    LD (X32_UNSPECIFIED),A
    CALL run32_leavesub
    RET C
    JP run32_cleanup

eval38_pop_failed:
    POP HL
    SCF
    RET

; On the control page; restore the parent on success even for false/undef.
eval38_complete:
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    RET C
    LD A,(X32_LAST_SINGLE)
    PUSH AF
    LD HL,(X32_LAST)
    LD DE,(X32_LAST+2)
    CALL sv32_retain
    POP BC
    RET C
    PUSH BC
    PUSH DE
    PUSH HL
    CALL module32_map
    POP HL
    POP DE
    POP BC
    LD (ML32_RESULT),HL
    LD (ML32_RESULT+2),DE
    LD A,B
    LD (ML32_FRAME+53),A
    CALL module32_frame_write
    RET C
    CALL machine32_restore
    RET C
    JP eval38_return

; Called after a unit's flags have been fetched, with execution page mapped.
eval38_execution_mode:
    AND 3
    LD (X32_MODULE),A
    CP 3
    JR Z,eval38_mode_eval
    LD (X32_WANT),A
    XOR A
    RET
eval38_mode_eval:
    CALL exec32_mapping
    PUSH HL
    CALL module32_map
    CALL module32_frame_read
    JR C,eval38_mode_restore
    LD A,(ML32_FRAME+52)
eval38_mode_restore:
    POP HL
    PUSH AF
    CALL exec32_map
    POP AF
    RET C
    LD (X32_WANT),A
    XOR A
    RET

; Search only live pads and explicit captures. A name visible at compile
; time can be unavailable after its declaring scope has left (Perl pad.c).
eval38_find_value:
    LD HL,(EV38_PARENT)
    LD DE,(EV38_PARENT+2)
    CALL pad32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    CALL exec32_mapping
    PUSH HL
    LD HL,(EV38_EXEC)
    LD DE,(EV38_EXEC+2)
    CALL exec32_view
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    POP BC
    PUSH DE
    PUSH HL
    LD H,B
    LD L,C
    CALL exec32_map
    POP HL
    POP DE
    LD (EV38_CALLS),HL
    LD (EV38_CALLS+2),DE
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL vec_length
    RET C
    LD (EV38_SCAN),HL
    LD (EV38_SCAN+2),DE
eval38_find_frame:
    LD HL,(EV38_SCAN)
    LD DE,(EV38_SCAN+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL caller32_depth_decrement
    LD (EV38_SCAN),HL
    LD (EV38_SCAN+2),DE
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(EV38_CALLS)
    LD DE,(EV38_CALLS+2)
    CALL vec_read
    RET C
    LD HL,(VC_ITEM+8)
    LD DE,(VC_ITEM+10)
    PUSH DE
    PUSH HL
    LD HL,EV38_BINDING
    LD DE,C32_BINDING
    LD BC,4
    LDIR
    POP HL
    POP DE
    CALL pad32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    JR eval38_find_frame

; Generated source remains owned by its live unit for debugger display.
; Ordinary registered input is already retained by the host/catalogue.
eval38_drop_source:
    PUSH DE
    PUSH HL
    CALL unit32_view
    LD DE,40
    ADD HL,DE
    LD A,(HL)
    AND 6
    POP HL
    POP DE
    RET NZ
    JP unit32_drop_source

; The request owner is held by the active module frame until this call frame
; is returned/unwound. +44 borrows it for caller's evaltext field.
; +35 bit 6 marks string eval; +63 belongs to diagnostic hooks.
eval38_caller_frame:
    LD A,64
    LD (VC_ITEM+35),A
    LD HL,X32_REQUEST
    LD DE,VC_ITEM+44
    LD BC,4
    LDIR
    RET

warning41_seed_unavailable:
    LD A,(EV38_FLAGS)
    AND 16
    RET NZ
    LD HL,(EV38_VALUE)
    LD DE,(EV38_VALUE+2)
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    LD HL,(EV38_NEW)
    LD DE,(EV38_NEW+2)
    CALL binding32_view
    RET C
    LD DE,12
    ADD HL,DE
    SET 5,(HL)
    XOR A
    RET
