; '&f' shares the active argument AV. '&f()' takes the ordinary pack path.
forward32_share_arguments:
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    RET C
    LD A,1
    LD (X32_BIND_MODE),A
    CALL call32_arguments
    RET C
    CALL sv32_retain
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    XOR A
    RET
; GOTO receives an already evaluated CODE reference. Validate the nearest
; real call before destroying any frame. A DO frame is transparent; eval is
; an error in Perl and must not silently disappear.
MM_E_GOTO_OUTSIDE EQU 42
MM_E_GOTO_EVAL EQU 43
FW32_INDEX EQU 0xCED0
FW32_SAVED_OP EQU 0xCED4
FW32_HASARGS EQU 0xCED8
FW32_WANT EQU 0xCED9
forward32_run:
    CALL forward32_validate
    RET C
    CALL run32_pop_right
    RET C
    LD HL,X32_FLOOR
    LD DE,X32_CALL_BEGIN
    LD BC,4
    LDIR
    LD HL,(X32_RIGHT)
    LD DE,(X32_RIGHT+2)
    JP run32_call_value
forward32_validate:
    CALL call32_top
    JR NC,forward32_has_frame
    CP MM_E_RETURN
    SCF
    RET NZ
    JP forward32_outside
forward32_has_frame:
    LD HL,X32_CALL_INDEX
    LD DE,FW32_INDEX
    LD BC,4
    LDIR
forward32_validate_frame:
    LD A,(VC_ITEM+60)
    OR A
    RET Z
    CP 6
    JP NZ,forward32_eval_error
    LD HL,(FW32_INDEX)
    LD DE,(FW32_INDEX+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,forward32_outside
    LD A,H
    OR L
    DEC HL
    JR NZ,forward32_previous
    DEC DE
forward32_previous:
    LD (FW32_INDEX),HL
    LD (FW32_INDEX+2),DE
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    CALL vec_read
    RET C
    JR forward32_validate_frame

; Target CV, new pad and outgoing @_ are now owned by LEFT/EXTRA/RIGHT.
; Release DO frames, then replace the sub frame while keeping its caller.
; No nested Perl call remains on the Z80 hardware stack.
forward32_replace:
    CALL call32_top
    RET C
    LD A,(VC_ITEM+60)
    CP 6
    JR NZ,forward32_real_sub
    CALL call32_restore
    RET C
    JR forward32_replace
forward32_real_sub:
    CALL loop32_return_loops
    RET C
    CALL call32_top
    RET C
    LD A,(VC_ITEM+61)
    LD (X32_CALL_WANT),A
    LD A,(VC_ITEM+62)
    LD (FW32_HASARGS),A
    LD A,(VC_ITEM+35)
    LD (FW35_RETURN),A
    LD HL,X32_FLOOR
    LD DE,X32_CALL_BEGIN
    LD BC,4
    LDIR
    CALL call32_restore
    RET C
    ; The suspended caller owns the original source OP and source unit.
    ; Reusing that OP preserves caller file/line and pragma hints.
    LD HL,X32_CURRENT
    LD DE,FW32_SAVED_OP
    LD BC,4
    LDIR
    LD HL,X32_CALL_CACHE+52
    LD DE,X32_CURRENT
    LD BC,4
    LDIR
    LD HL,(X32_SCOPES)
    LD DE,(X32_SCOPES+2)
    CALL vec_length
    RET C
    LD (X32_CALL_SCOPE_COUNT),HL
    LD (X32_CALL_SCOPE_COUNT+2),DE
    LD HL,(X32_MARKS)
    LD DE,(X32_MARKS+2)
    CALL vec_length
    RET C
    LD (X32_CALL_MARK_COUNT),HL
    LD (X32_CALL_MARK_COUNT+2),DE
    CALL call32_save
    RET C
    CALL call32_top
    RET C
    LD A,(FW32_HASARGS)
    LD (VC_ITEM+62),A
    LD A,(FW35_RETURN)
    LD (VC_ITEM+35),A
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    CALL vec_write
    RET C
    LD HL,FW32_SAVED_OP
    LD DE,X32_CURRENT
    LD BC,4
    LDIR
    JP call32_activate

forward32_outside:
    LD A,MM_E_GOTO_OUTSIDE
    SCF
    RET
forward32_eval_error:
    LD A,MM_E_GOTO_EVAL
    SCF
    RET
