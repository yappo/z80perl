; Synchronous Perl method calls from scalar magic, like mg.c magic_methcall.
; Input CB59_ARGS is a borrowed AV [invocant, arguments...], CB59_METHOD a
; borrowed method-name PV. Return one owned scalar. The suspended software
; machine and CPU continuation are both part of normal machine snapshots.
CB59_ARGS EQU 0xEBEC
CB59_METHOD EQU 0xEBF0
CB59_DEFAULT EQU 0xEBF4
DT59_CALLBACK EQU 0xEE3C
DT59_KIND EQU 0xEE3D
DT59_DEFAULT EQU 0xEE70
DT59_DEFAULT_KEY EQU 0xEE74
callback59_method:
    XOR A
    JR callback59_begin
callback59_code:
    LD A,1
    JR callback59_begin
callback59_code_default:
    LD A,2
    JR callback59_begin
callback59_code_default_explicit:
    LD A,3
callback59_begin:
    PUSH AF
    CALL destroy35_save
    POP BC
    RET C
    LD A,B
    LD (DT59_KIND),A
    LD HL,0
    LD (DT35_OBJECT),HL
    LD (DT35_OBJECT+2),HL
    LD A,1
    LD (DT59_CALLBACK),A
    LD HL,(CB59_ARGS)
    LD DE,(CB59_ARGS+2)
    CALL sv32_retain
    JR C,callback59_early_error
    LD (DT35_OBJECT),HL
    LD (DT35_OBJECT+2),DE
    LD HL,(CB59_METHOD)
    LD DE,(CB59_METHOD+2)
    CALL sv32_retain
    JR C,callback59_early_error
    LD (DT35_REFERENCE),HL
    LD (DT35_REFERENCE+2),DE
    CALL destroy35_setup
    JP C,callback59_error
    LD HL,98
    LD A,(DT59_KIND)
    OR A
    JR Z,callback59_op_ready
    LD HL,34
    CP 2
    JR NZ,callback59_op_ready
    LD HL,(DT35_OBJECT)
    LD DE,(DT35_OBJECT+2)
    CALL sv32_retain
    JP C,callback59_error
    LD (X32_ARGS),HL
    LD (X32_ARGS+2),DE
    LD HL,0
    LD (X32_OP+16),HL
    LD (X32_OP+18),HL
    LD HL,128
callback59_op_ready:
    LD (X32_OP),HL
    LD HL,0
    LD (X32_OP+2),HL
    LD A,(DT59_KIND)
    CP 2
    JR C,callback59_default_ready
    CALL callback59_local_default
    JP C,callback59_error
callback59_default_ready:
    CALL callback59_invoke
    JR C,callback59_error
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_view
    JR C,callback59_error
    CALL stack32_enter
    JR C,callback59_error
    CALL run32_pop
    JR C,callback59_error
    LD (DT35_CLASS),HL
    LD (DT35_CLASS+2),DE
    JR callback59_cleanup
callback59_error:
    LD (DT35_ERROR),A
    CALL io49_capture_exception
callback59_cleanup:
    CALL destroy35_drop_machine
    CALL C,callback59_record_error
    CALL exception32_cleanup
    CALL C,callback59_record_error
callback59_drop_inputs:
    LD HL,DT59_DEFAULT
    CALL sv32_clear_owner
    CALL C,callback59_record_error
    LD HL,DT59_DEFAULT_KEY
    CALL sv32_clear_owner
    CALL C,callback59_record_error
    LD HL,DT35_OBJECT
    CALL sv32_clear_owner
    CALL C,callback59_record_error
    LD HL,DT35_REFERENCE
    CALL sv32_clear_owner
    CALL C,callback59_record_error
    LD A,(DT35_ERROR)
    OR A
    JR Z,callback59_success
    LD HL,DT35_CLASS
    CALL sv32_clear_owner
    LD A,(DT35_ERROR)
    SCF
    JP destroy35_restore
callback59_success:
    LD HL,(DT35_CLASS)
    LD DE,(DT35_CLASS+2)
    PUSH DE
    PUSH HL
    LD HL,0
    LD (DT35_CLASS),HL
    LD (DT35_CLASS+2),HL
    XOR A
    CALL destroy35_restore
    POP HL
    POP DE
    RET
callback59_early_error:
    LD (DT35_ERROR),A
    JR callback59_drop_inputs
callback59_record_error:
    LD (DT35_ERROR),A
    RET
callback59_invoke:
    LD A,(DT59_KIND)
    OR A
    JR Z,callback59_method_mark
    LD HL,(DT35_REFERENCE)
    LD DE,(DT35_REFERENCE+2)
    CALL run32_push_borrowed
    RET C
    CALL run32_mark
    RET C
    LD A,(DT59_KIND)
    CP 2
    JP Z,callback59_call
    JR callback59_args
callback59_method_mark:
    CALL run32_mark
    RET C
    LD HL,(DT35_REFERENCE)
    LD DE,(DT35_REFERENCE+2)
    CALL run32_push_borrowed
    RET C
callback59_args:
    LD HL,(DT35_OBJECT)
    LD DE,(DT35_OBJECT+2)
    CALL av32_length
    RET C
    LD (DT35_LIMIT),HL
    LD (DT35_LIMIT+2),DE
    LD HL,0
    LD (DT35_INDEX),HL
    LD (DT35_INDEX+2),HL
callback59_push_args:
    LD HL,(DT35_INDEX)
    LD BC,(DT35_LIMIT)
    OR A
    SBC HL,BC
    LD HL,(DT35_INDEX+2)
    LD BC,(DT35_LIMIT+2)
    SBC HL,BC
    JR NC,callback59_call
    LD HL,DT35_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(DT35_OBJECT)
    LD DE,(DT35_OBJECT+2)
    CALL av32_get
    RET C
    CALL run32_push_borrowed
    RET C
    LD HL,DT35_INDEX
    CALL source32_increment
    RET C
    JR callback59_push_args
callback59_call:
    LD A,(DT59_KIND)
    OR A
    JR NZ,callback59_call_code
    CALL run32_method
    JR callback59_called
callback59_call_code:
    CALL run32_callref
callback59_called:
    RET C
    CALL run32_cleanup
    RET C
    CALL machine32_resume
    RET C
    CP 5
    JP Z,module32_drive
    XOR A
    RET

; Localize the ordinary global $_ slot and alias it to a borrowed argument.
; The private execution's save stack restores the old slot on every exit.
callback59_local_default:
    LD HL,(CB59_DEFAULT)
    LD DE,(CB59_DEFAULT+2)
    CALL sv32_retain
    RET C
    LD (DT59_DEFAULT),HL
    LD (DT59_DEFAULT+2),DE
    LD HL,0x5F24
    LD (S32_BYTES),HL
    LD HL,2
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (DT59_DEFAULT_KEY),HL
    LD (DT59_DEFAULT_KEY+2),DE
    CALL callback59_default_key
    RET C
    XOR A
    LD (B32_CACHE+12),A
    LD HL,0
    LD (LC32_HASH),HL
    LD (LC32_HASH+2),HL
    LD (X32_OP+24),HL
    LD (X32_OP+26),HL
    CALL local32_bind
    RET C
    CALL callback59_default_key
    RET C
    LD HL,DT59_DEFAULT
    LD DE,H32_VALUE
    LD BC,4
    LDIR
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    JP hv32_set
callback59_default_key:
    LD HL,(DT59_DEFAULT_KEY)
    LD DE,(DT59_DEFAULT_KEY+2)
    CALL sv32_view
    CALL NC,sv32_payload_id
    RET C
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    XOR A
    RET
