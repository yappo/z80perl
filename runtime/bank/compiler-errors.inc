; Recoverable semantic errors are accumulated per compiler. Each row borrows
; the function-name BUF and source positions from the retained compilation.
; No invalid program is executed; acceptance returns the first error code.
CC42_ERRORS EQU 0xC9BC
CC42_PREVIOUS_TOKEN EQU 0xC9C0
CC42_FIRST_ERROR EQU 0xC9C4

prototype42_record_error:
    PUSH AF
    LD A,(CC42_FIRST_ERROR)
    OR A
    JR NZ,prototype42_error_vector
    POP AF
    PUSH AF
    LD (CC42_FIRST_ERROR),A
prototype42_error_vector:
    LD HL,(CC42_ERRORS)
    LD DE,(CC42_ERRORS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,prototype42_error_row
    LD BC,32
    CALL vec_new
    JR C,prototype42_record_failed
    LD (CC42_ERRORS),HL
    LD (CC42_ERRORS+2),DE
prototype42_error_row:
    POP AF
    LD (VC_ITEM),A
    LD A,(P59_BADOP)
    LD (VC_ITEM+3),A
    LD HL,CC32_FN_NAME
    LD DE,VC_ITEM+4
    LD BC,4
    LDIR
    LD HL,CC32_LINE
    LD DE,VC_ITEM+8
    LD BC,4
    LDIR
    LD HL,CC42_PREVIOUS_TOKEN
    LD DE,VC_ITEM+12
    LD BC,4
    LDIR
    LD HL,CC32_POSITION
    LD DE,VC_ITEM+16
    LD BC,4
    LDIR
    LD HL,CC32_LEX_START
    LD DE,VC_ITEM+20
    LD BC,4
    LDIR
    LD A,(VC_ITEM)
    CP MM_E_STRICT_VARS
    JR NZ,compiler56_error_append
    ; Strict rows borrow the token PV, not a function-name BUF. Both are
    ; retained by the compilation unit until all diagnostics are rendered.
    LD HL,CC40_ERROR_NAME
    LD DE,VC_ITEM+4
    LD BC,4
    LDIR
    LD A,(CC40_ERROR_SIGIL)
    LD (VC_ITEM+1),A
    LD A,(CC40_PRESENT)
    LD (VC_ITEM+2),A
    LD HL,(CC32_SEM+16)
    LD DE,(CC32_SEM+18)
    CALL location32_view
    RET C
    LD DE,4
    ADD HL,DE
    LD DE,VC_ITEM+8
    LD BC,4
    LDIR
compiler56_error_append:
    LD HL,(CC42_ERRORS)
    LD DE,(CC42_ERRORS+2)
    JP vec_append
prototype42_record_failed:
    POP BC
    RET

; Compiler mapped on entry. IY frame24 owns no allocations:
; vector0, index4, count8, source12, module flag16, first error17, original18.
prototype42_list_diagnostics:
    PUSH IY
    LD BC,0
    LD A,10
prototype42_diagnostic_frame:
    PUSH BC
    DEC A
    JR NZ,prototype42_diagnostic_frame
    PUSH DE
    PUSH HL
    LD IY,0
    ADD IY,SP
    LD A,(CC32_MODULE)
    LD (IY+16),A
    LD A,(CC42_FIRST_ERROR)
    LD (IY+17),A
    LD A,(M32_ERROR)
    LD (IY+18),A
    LD HL,CC32_SOURCE
    PUSH IY
    POP DE
    LD BC,12
    EX DE,HL
    ADD HL,BC
    EX DE,HL
    LD HL,CC32_SOURCE
    LD BC,4
    LDIR
    LD HL,(M32_OWNER)
    LD DE,(M32_OWNER+2)
    CALL unit32_view
    LD DE,28
    ADD HL,DE
    LD DE,M32_FILE
    LD BC,4
    LDIR
    LD HL,12
    CALL exec32_map
    LD A,0xF1
    LD (S32_PORT),A
    LD A,(EX32_CAPTURE)
    OR A
    JR Z,prototype42_list_sink
    XOR A
    LD (S32_PORT),A
prototype42_list_sink:
    LD L,(IY+0)
    LD H,(IY+1)
    LD E,(IY+2)
    LD D,(IY+3)
    CALL vec_length
    LD (IY+8),L
    LD (IY+9),H
    LD (IY+10),E
    LD (IY+11),D
prototype42_list_next:
    LD L,(IY+4)
    LD H,(IY+5)
    LD E,(IY+8)
    LD D,(IY+9)
    OR A
    SBC HL,DE
    LD L,(IY+6)
    LD H,(IY+7)
    LD E,(IY+10)
    LD D,(IY+11)
    SBC HL,DE
    JP NC,prototype42_list_done
    LD L,(IY+4)
    LD H,(IY+5)
    LD (VC_INDEX),HL
    LD L,(IY+6)
    LD H,(IY+7)
    LD (VC_INDEX+2),HL
    LD L,(IY+0)
    LD H,(IY+1)
    LD E,(IY+2)
    LD D,(IY+3)
    CALL vec_read
    JP C,prototype42_list_return
    ; Formatting helpers reuse VC_ITEM. Keep the row on the CPU stack.
    PUSH IY
    LD HL,VC_ITEM+22
    LD B,12
prototype42_save_row:
    LD E,(HL)
    INC HL
    LD D,(HL)
    PUSH DE
    DEC HL
    DEC HL
    DEC HL
    DJNZ prototype42_save_row
    LD IY,0
    ADD IY,SP
    LD A,(IY+0)
    CP MM_E_STRICT_VARS
    JP Z,compiler56_strict_row
    CP 60
    LD HL,prototype59_type_prefix
    JR Z,prototype42_list_prefix
    LD HL,prototype42_few_text
    CP 57
    JR Z,prototype42_list_prefix
    LD HL,prototype42_many_text
prototype42_list_prefix:
    CALL machine32_text
    LD L,(IY+4)
    LD H,(IY+5)
    LD E,(IY+6)
    LD D,(IY+7)
    CALL caller32_named_name
    JP C,prototype42_row_return
    PUSH DE
    PUSH HL
    CALL scalar32_print
    POP HL
    POP DE
    CALL sv32_release
    JP C,prototype42_row_return
    LD A,(IY+0)
    CP 60
    CALL Z,prototype59_type_suffix
    LD HL,machine32_at_text
    CALL machine32_text
    LD HL,(M32_FILE)
    LD DE,(M32_FILE+2)
    CALL scalar32_print_buffer
    LD HL,machine32_line_text
    CALL machine32_text
    PUSH IY
    POP HL
    LD DE,8
    ADD HL,DE
    LD DE,X32_DIAG_LINE
    LD BC,4
    LDIR
    CALL diagnostic32_decimal
    LD HL,prototype42_near_text
    CALL machine32_text
    LD L,(IY+12)
    LD H,(IY+13)
    LD E,(IY+14)
    LD D,(IY+15)
    LD (S32_POSITION),HL
    LD (S32_POSITION+2),DE
    LD L,(IY+16)
    LD H,(IY+17)
    LD C,(IY+12)
    LD B,(IY+13)
    OR A
    SBC HL,BC
    LD (S32_LENGTH),HL
    LD L,(IY+18)
    LD H,(IY+19)
    LD C,(IY+14)
    LD B,(IY+15)
    SBC HL,BC
    LD (S32_LENGTH+2),HL
    LD A,H
    OR L
    JR NZ,prototype42_short_context
    LD HL,(S32_LENGTH)
    LD A,H
    OR A
    JR NZ,prototype42_short_context
    LD A,L
    CP 200
    JR C,prototype42_context_ready
prototype42_short_context:
    LD L,(IY+20)
    LD H,(IY+21)
    LD E,(IY+22)
    LD D,(IY+23)
    LD (S32_POSITION),HL
    LD (S32_POSITION+2),DE
    LD L,(IY+16)
    LD H,(IY+17)
    LD BC,(S32_POSITION)
    OR A
    SBC HL,BC
    LD (S32_LENGTH),HL
    LD L,(IY+18)
    LD H,(IY+19)
    LD BC,(S32_POSITION+2)
    SBC HL,BC
    LD (S32_LENGTH+2),HL
prototype42_context_ready:
    ; Parent frame follows this row and its saved IY.
    LD L,(IY+38)
    LD H,(IY+39)
    LD E,(IY+40)
    LD D,(IY+41)
    LD (S32_BUFFER),HL
    LD (S32_BUFFER+2),DE
    CALL scalar32_print_buffer_range
    LD HL,prototype42_near_end
    CALL machine32_text
    XOR A
prototype42_row_return:
    PUSH AF
    POP BC
    LD HL,24
    ADD HL,SP
    LD SP,HL
    POP IY
    PUSH BC
    POP AF
    JR C,prototype42_list_return
    PUSH IY
    POP HL
    LD DE,4
    ADD HL,DE
    CALL source32_increment
    JP NC,prototype42_list_next
    JR prototype42_list_return
prototype42_list_done:
    LD A,(IY+18)
    CP (IY+17)
    JR NZ,prototype42_other_error
    LD A,(IY+16)
    LD (M32_FLAGS),A
    LD A,(IY+17)
    LD (M32_ERROR),A
    CALL hints40_error_footer
    LD A,(IY+18)
    LD (M32_ERROR),A
    XOR A
    JR prototype42_list_return
prototype42_other_error:
    LD A,1
    OR A
prototype42_list_return:
    PUSH AF
    POP BC
    LD HL,24
    ADD HL,SP
    LD SP,HL
    POP IY
    PUSH BC
    POP AF
    RET
prototype42_near_text:
    DB ', near "',0
prototype42_near_end:
    DB '"',10,0

compiler56_strict_row:
    LD (M32_ERROR),A
    ; The complete list emits the compilation footer once, after all rows.
    LD A,1
    LD (M32_FLAGS),A
    LD A,(IY+1)
    LD (M32_FUNCTION_QUALIFIED),A
    LD A,(IY+2)
    LD (HH40_COPY_WATCH),A
    LD L,(IY+4)
    LD H,(IY+5)
    LD E,(IY+6)
    LD D,(IY+7)
    LD (M32_FUNCTION_NAME),HL
    LD (M32_FUNCTION_NAME+2),DE
    LD L,(IY+8)
    LD H,(IY+9)
    LD E,(IY+10)
    LD D,(IY+11)
    LD (M32_LINE),HL
    LD (M32_LINE+2),DE
    CALL hints40_diagnostic
    JP prototype42_row_return

prototype59_type_prefix:
    DB "Type of arg 1 to ",0
prototype59_type_suffix:
    LD HL,prototype59_type_text
    CALL machine32_text
    LD A,(IY+3)
    LD HL,prototype59_private
    CP 3
    JR Z,prototype59_type_kind
    LD HL,prototype59_global
    CP 4
    JR Z,prototype59_type_kind
    LD HL,prototype59_constant
    CP 1
    JR Z,prototype59_type_kind
    CP 95
    JR Z,prototype59_type_kind
    LD HL,prototype59_expression
prototype59_type_kind:
    CALL machine32_text
    LD HL,prototype59_close
    JP machine32_text
prototype59_close:
    DB ")",0
prototype59_type_text:
    DB " must be block or sub {} (not ",0
prototype59_private:
    DB "private variable",0
prototype59_global:
    DB "scalar dereference",0
prototype59_constant:
    DB "constant item",0
prototype59_expression:
    DB "expression",0
