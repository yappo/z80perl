; Evaluated arguments are streamed in source order. The value stack owns
; them until output completes. No joined string or host formatting is used.
; DIE returns a sticky language status through every resident bank gate.
; It leaves call/pad/scope owners in the context for observation and deletion.
X32_DIAG_FATAL EQU 0xC288
X32_DIAG_LINE EQU 0xC28C
X32_DIAG_NAME EQU 0xC290
X32_DIAG_DECIMAL EQU 0xC294
X32_DIAG_DIGITS EQU 0xC298
X32_DIAG_CURSOR EQU 0xC2A2
MM_E_DIE EQU 35

run32_warn:
    XOR A
    JR diagnostic32_start
run32_die:
    LD A,1
diagnostic32_start:
    LD (X32_DIAG_FATAL),A
    CALL diagnostic32_location
    RET C
    LD A,(X32_OP+2)
    AND 16
    JR NZ,diagnostic32_marked
    LD HL,(X32_OP+16)
    LD DE,(X32_OP+18)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,diagnostic32_fixed
    LD A,MM_E_ARGUMENTS
    SCF
    RET
diagnostic32_fixed:
    CALL run32_fixed_range
    RET C
    JR diagnostic32_output
diagnostic32_marked:
    CALL run32_mark_pop
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_START
    LD BC,4
    LDIR
    LD HL,X32_LIST_BEGIN
    LD DE,X32_INDEX
    LD BC,4
    LDIR
    LD HL,X32_LIST_END
    LD DE,X32_END
    LD BC,4
    LDIR
diagnostic32_output:
    CALL hook32_lookup
    RET C
    LD A,(X32_DIAG_FATAL)
    OR A
    JR Z,diagnostic32_hook_capture
    CALL exception32_reference
    RET C
    OR A
    JP NZ,diagnostic32_finish
    LD HL,(EX32_DEPTH)
    LD DE,(EX32_DEPTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,diagnostic32_protected_capture
    CALL exception32_implicit_capture
    JR Z,diagnostic32_hook_capture
diagnostic32_protected_capture:
    CALL exception32_begin_message
    RET C
    JR diagnostic32_stream
diagnostic32_hook_capture:
    CALL hook32_capture
    RET C
diagnostic32_stream:
    LD A,0xF1
    LD (S32_PORT),A
    LD A,(EX32_CAPTURE)
    OR A
    JR Z,diagnostic32_stream_ready
    XOR A
    LD (S32_PORT),A
diagnostic32_stream_ready:
    XOR A
    LD (S32_LAST),A
    LD (S32_WRITTEN),A
diagnostic32_next:
    LD HL,(X32_INDEX)
    LD DE,(X32_END)
    OR A
    SBC HL,DE
    JR NZ,diagnostic32_value
    LD HL,(X32_INDEX+2)
    LD DE,(X32_END+2)
    OR A
    SBC HL,DE
    JR Z,diagnostic32_message_end
diagnostic32_value:
    LD HL,X32_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    CALL scalar32_print
    RET C
    LD HL,(X32_INDEX)
    INC HL
    LD (X32_INDEX),HL
    LD A,H
    OR L
    JR NZ,diagnostic32_next
    LD HL,(X32_INDEX+2)
    INC HL
    LD (X32_INDEX+2),HL
    JR diagnostic32_next
diagnostic32_message_end:
    LD A,(S32_LAST)
    CP 10
    JR Z,diagnostic32_finish
    LD A,(S32_WRITTEN)
    OR A
    JR NZ,diagnostic32_suffix
    LD A,(X32_DIAG_FATAL)
    OR A
    LD HL,diagnostic32_warning
    JR Z,diagnostic32_default
    CALL exception32_default
    RET C
    CP 2
    JP Z,diagnostic32_finish
    OR A
    LD HL,diagnostic32_died
    JR Z,diagnostic32_default
    LD HL,diagnostic32_propagated
diagnostic32_default:
    CALL diagnostic32_text
diagnostic32_suffix:
    CALL diagnostic32_suffix_only
    RET C
    JP diagnostic32_finish
diagnostic32_suffix_only:
    CALL diagnostic48_source_suffix
    RET C
    CALL io49_input_suffix
    RET C
    JP diagnostic32_period
diagnostic48_source_suffix:
    LD HL,(X32_DIAG_LINE)
    LD DE,(X32_DIAG_LINE+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,diagnostic32_at
    CALL diagnostic32_text
    LD HL,(X32_DIAG_NAME)
    LD DE,(X32_DIAG_NAME+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,diagnostic32_default_name
    CALL scalar32_print_buffer
    RET C
    JR diagnostic32_line
diagnostic32_default_name:
    LD HL,diagnostic32_case
    CALL diagnostic32_text
diagnostic32_line:
    LD HL,diagnostic32_line_text
    CALL diagnostic32_text
    CALL diagnostic32_decimal
    RET
diagnostic32_period:
    LD HL,diagnostic32_end
    CALL diagnostic32_text
    XOR A
    RET
diagnostic32_finish:
    LD A,(EX32_CAPTURE)
    OR A
    CALL NZ,exception32_end_message
    RET C
    LD HL,X32_START
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
    CALL hook32_propagate_lookup
    RET C
    CALL hook32_start
    RET C
    OR A
    RET NZ
    LD A,(X32_DIAG_FATAL)
    OR A
    JR Z,diagnostic32_continue
    CALL exception32_uncaught_die
    RET C
    LD A,MM_E_DIE
    SCF
    RET
diagnostic32_continue:
    LD BC,1
    CALL sv32_make_iv
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    CALL call32_record
    RET C
    LD A,(X32_OP+2)
    AND 4
    JR Z,diagnostic41_legacy_statement
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    JP run32_push_borrowed
diagnostic41_legacy_statement:
    LD A,(X32_OP+2)
    AND 32
    JR Z,diagnostic32_statement
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL list32_capture_one
    RET C
diagnostic32_statement:
    JP run32_statement

; Capture the unit-owned filename and position before other helpers remap
; records. A missing location is allowed for prepared OPs (case.pl, line 1).
; A present location must belong to this OP's currently executing unit.
diagnostic32_location:
    LD HL,1
    LD (X32_DIAG_LINE),HL
    DEC HL
    LD (X32_DIAG_LINE+2),HL
    LD HL,(X32_OP+20)
    LD DE,(X32_OP+22)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,diagnostic32_filename
    CALL location32_view
    RET C
    LD DE,X32_UNIT_ID
    LD B,4
diagnostic32_owner:
    LD A,(DE)
    CP (HL)
    JP NZ,diagnostic32_bad_owner
    INC HL
    INC DE
    DJNZ diagnostic32_owner
    LD DE,X32_DIAG_LINE
    LD BC,4
    LDIR
    LD DE,28
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR Z,diagnostic32_filename
    LD (X32_DIAG_NAME),HL
    LD (X32_DIAG_NAME+2),DE
    XOR A
    RET
diagnostic32_filename:
    LD HL,(X32_UNIT_ID)
    LD DE,(X32_UNIT_ID+2)
    CALL unit32_view
    RET C
    LD DE,28
    ADD HL,DE
    LD DE,X32_DIAG_NAME
    LD BC,4
    LDIR
    XOR A
    RET
diagnostic32_bad_owner:
    LD A,MM_E_CORRUPT
    SCF
    RET

; Convert an unsigned metadata line number by 32 rounds of binary long
; division per digit. Language IV arithmetic remains signed 16-bit.
diagnostic32_decimal:
    LD HL,X32_DIAG_LINE
    LD DE,X32_DIAG_DECIMAL
    LD BC,4
    LDIR
    LD HL,X32_DIAG_DIGITS+10
    LD (X32_DIAG_CURSOR),HL
diagnostic32_digit:
    LD HL,(X32_DIAG_DECIMAL)
    LD DE,(X32_DIAG_DECIMAL+2)
    XOR A
    LD B,32
diagnostic32_divide:
    ADD HL,HL
    RL E
    RL D
    RLA
    CP 10
    JR C,diagnostic32_divide_next
    SUB 10
    INC L
diagnostic32_divide_next:
    DJNZ diagnostic32_divide
    LD (X32_DIAG_DECIMAL),HL
    LD (X32_DIAG_DECIMAL+2),DE
    ADD A,48
    LD HL,(X32_DIAG_CURSOR)
    DEC HL
    LD (HL),A
    LD (X32_DIAG_CURSOR),HL
    LD HL,(X32_DIAG_DECIMAL)
    LD DE,(X32_DIAG_DECIMAL+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,diagnostic32_digit
    LD HL,(X32_DIAG_CURSOR)
diagnostic32_digit_output:
    LD A,(HL)
    CALL exception32_emit_byte
    INC HL
    LD DE,X32_DIAG_DIGITS+10
    OR A
    SBC HL,DE
    ADD HL,DE
    JR NZ,diagnostic32_digit_output
    RET
diagnostic32_text:
    LD A,(HL)
    OR A
    RET Z
    CALL exception32_emit_byte
    INC HL
    JR diagnostic32_text
diagnostic32_warning:
    DB "Warning: something's wrong",0
diagnostic32_died:
    DB "Died",0
diagnostic32_at:
    DB " at ",0
diagnostic32_case:
    DB "case.pl",0
diagnostic32_line_text:
    DB " line ",0
diagnostic32_end:
    DB 46,10,0

diagnostic32_propagated:
    DB 9,"...propagated",0
