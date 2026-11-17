; PerlIO::get_layers describes actual virtual buffering/character layers.
; The unix layer is absent: the host does not expose OS descriptors.
io58_layers:
    LD A,D
    OR E
    OR H
    JP NZ,io58_layers_usage
    LD A,L
    CP 1
    JP NZ,io58_layers_usage
    LD HL,0
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),HL
    LD HL,(UN34_ARGS)
    LD DE,(UN34_ARGS+2)
    CALL av32_get
    CALL io58_layer_info
    JP C,universal34_failed
    OR A
    JR Z,io58_layers_empty
    CALL av32_new
    JP C,universal34_failed
    LD (UN34_RESULT),HL
    LD (UN34_RESULT+2),DE
    LD HL,io58_perlio
    LD BC,6
    CALL io58_add_layer
    JP C,universal34_failed
    LD A,(I58_DUP)
    CP 2
    JR NZ,io58_layers_utf8
    LD HL,io58_encoding
    LD BC,22
    CALL io58_add_layer
    JP C,universal34_failed
io58_layers_utf8:
    LD A,(I58_DUP)
    OR A
    JR Z,io58_layers_result
    LD HL,io58_utf8
    LD BC,4
    CALL io58_add_layer
    JP C,universal34_failed
io58_layers_result:
    LD HL,(UN34_RESULT)
    LD DE,(UN34_RESULT+2)
    JP universal34_result
io58_layers_empty:
    CALL av32_new
    JP C,universal34_failed
    JP universal34_result
io58_add_layer:
    LD (S32_LOCAL_LENGTH),BC
    LD DE,S32_BYTES
    LDIR
    CALL scalar32_local_pv
    RET C
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,(UN34_RESULT)
    LD DE,(UN34_RESULT+2)
    CALL av32_length
    RET C
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    LD HL,(UN34_RESULT)
    LD DE,(UN34_RESULT+2)
    CALL av32_set
    RET C
    LD HL,MR34_PART
    JP sv32_clear_owner
io58_perlio:
    DB "perlio"
io58_encoding:
    DB "encoding(utf-8-strict)"
io58_utf8:
    DB "utf8"
; Called after normal native argument cleanup, with an AV owned by RESULT.
io58_layers_push:
    LD A,(UN34_WANT)
    OR A
    JR Z,io58_layers_void
    CP 2
    JR Z,io58_layers_list
    LD HL,(UN34_RESULT)
    LD DE,(UN34_RESULT+2)
    CALL av32_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,io58_layers_scalar_empty
    DEC HL
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    LD HL,(UN34_RESULT)
    LD DE,(UN34_RESULT+2)
    CALL av32_get
    CALL NC,sv32_retain
    RET C
    PUSH DE
    PUSH HL
    LD HL,UN34_RESULT
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    JP run32_push_owned
io58_layers_scalar_empty:
    LD HL,UN34_RESULT
    CALL sv32_clear_owner
    RET C
    CALL sv32_new
    RET C
    JP run32_push_owned
io58_layers_void:
    LD HL,UN34_RESULT
    CALL sv32_clear_owner
    RET C
    LD HL,0
    LD DE,0
    JP run32_push_borrowed
io58_layers_list:
    LD HL,(UN34_RESULT)
    LD DE,(UN34_RESULT+2)
    LD (X32_CONTAINER),HL
    LD (X32_CONTAINER+2),DE
    CALL av32_length
    RET C
    LD (X32_ARRAY_LENGTH),HL
    LD (X32_ARRAY_LENGTH+2),DE
    LD HL,X32_VALUES
    LD DE,X32_ENUM_STACK
    LD BC,4
    LDIR
    CALL run32_array_enumerate
    RET C
    LD HL,UN34_RESULT
    JP sv32_clear_owner

; IO and method dispatch deliberately reuse CF00..CF5F. Borrowed IO scratch
; must not be interpreted as owned MRO scratch by native-call cleanup.
io58_layer_info:
    EXX
    LD HL,MR34_ORDER
    LD B,48
io58_layer_save:
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH DE
    DJNZ io58_layer_save
    EXX
    CALL io58_layer_borrow
    PUSH AF
    POP DE
    LD (I58_MODELEN),DE
    LD HL,MR34_ORDER+95
    LD B,48
io58_layer_restore:
    POP DE
    LD (HL),D
    DEC HL
    LD (HL),E
    DEC HL
    DJNZ io58_layer_restore
    LD DE,(I58_MODELEN)
    PUSH DE
    POP AF
    RET
io58_layer_borrow:
    XOR A
    CALL io46_handle
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL io47_pointer
    RET C
    LD DE,8
    ADD HL,DE
    LD A,(HL)
    OR A
    RET Z
    LD DE,25
    ADD HL,DE
    LD A,(HL)
    LD (I58_DUP),A
    LD A,1
    OR A
    RET

io58_layers_usage:
    LD HL,io58_usage_text
    LD DE,U51_DIAG_BUFFER
    LD BC,io58_usage_end-io58_usage_text
    LDIR
    LD HL,0
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    JP C,universal34_failed
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    LD HL,U51_DIAG_BUFFER
    LD BC,io58_usage_end-io58_usage_text
    CALL universal34_message_append
    JP C,universal34_failed
    JP universal34_message_error
io58_usage_text:
    DB "Usage: PerlIO::get_layers(fh, ...)"
io58_usage_end:
