; Ordinary call frames reserve byte 35 for a return-value conversion.
; Bit 7: return from DOES' scalar isa call; bits 0..1: original context.
; This is frame state, so nested calls, eval and tail forwarding retain it.
DS35_DEPTH EQU 0xCE90
DS35_WANT EQU 0xCE94
DS35_OP EQU 0xCE98
UN35_RETURN EQU 0xCE89
FW35_RETURN EQU 0xCEDA

does35_start:
    LD HL,(UN34_INVOCANT)
    LD DE,(UN34_INVOCANT+2)
    CALL scalar32_capture
    JP C,universal34_failed
    LD A,(S32_CACHE)
    OR A
    JP Z,universal34_false
    CP V32_IV
    JP Z,universal34_false
    CP V32_PV
    JR NZ,does35_nonempty
    LD HL,(S32_CACHE+16)
    LD DE,(S32_CACHE+18)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,universal34_false

does35_nonempty:
    CALL universal34_class
    JP C,universal34_failed
    LD HL,(UN34_ARG)
    LD DE,(UN34_ARG+2)
    CALL scalar32_key
    JP C,universal34_failed
    LD (MR34_METHOD),HL
    LD (MR34_METHOD+2),DE
    LD HL,(MR34_CLASS)
    LD DE,(MR34_CLASS+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,does35_unblessed
    CALL universal34_equal
    JP C,universal34_failed
    OR A
    JP NZ,universal34_true
    LD HL,MR34_CLASS
    LD DE,OB32_NAME
    LD BC,4
    LDIR
    LD HL,0
    LD (MR34_CLASS),HL
    LD (MR34_CLASS+2),HL
    JR does35_prepare

does35_unblessed:
    CALL mro34_clear
    RET C
    LD HL,does35_name
    LD DE,S32_BYTES
    LD BC,4
    LDIR
    LD HL,4
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (OB32_TEXT),HL
    LD (OB32_TEXT+2),DE
    JP autoload35_bad_reference

does35_prepare:
    CALL mro34_clear
    RET C
    LD HL,does35_isa
    LD DE,S32_BYTES
    LD BC,3
    LDIR
    LD HL,3
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (OB32_TEXT),HL
    LD (OB32_TEXT+2),DE
    LD A,(UN34_WANT)
    LD (DS35_WANT),A
    ; Keep argument owners while removing the original input range.
    LD A,(UN34_GOTO)
    OR A
    JR NZ,does35_arguments
    LD HL,X32_CALL_BEGIN
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
    LD HL,X32_CALL_MARK_COUNT
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(X32_MARKS)
    LD DE,(X32_MARKS+2)
    CALL vec_resize
    RET C

does35_arguments:
    CALL run32_mark
    RET C
    LD HL,(UN34_INVOCANT)
    LD DE,(UN34_INVOCANT+2)
    CALL run32_push_borrowed
    RET C
    LD HL,(UN34_ARG)
    LD DE,(UN34_ARG+2)
    CALL run32_push_borrowed
    RET C
    CALL run32_mark_top
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_CALL_BEGIN
    LD BC,4
    LDIR
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    RET C
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    RET C
    LD HL,X32_OP
    LD DE,DS35_OP
    LD BC,4
    LDIR
    LD HL,30
    LD (X32_OP),HL
    LD HL,0
    LD (X32_OP+2),HL
    CALL does35_depth
    RET C
    LD (DS35_DEPTH),HL
    LD (DS35_DEPTH+2),DE
    CALL autoload35_method
    PUSH AF
    LD HL,DS35_OP
    LD DE,X32_OP
    LD BC,4
    LDIR
    POP AF
    RET C
    CALL does35_depth
    RET C
    LD BC,(DS35_DEPTH)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(DS35_DEPTH+2)
    SBC HL,BC
    OR E
    OR D
    OR H
    OR L
    JR Z,does35_inline
    CALL call32_top
    RET C
    LD A,(DS35_WANT)
    OR 128
    LD (VC_ITEM+35),A
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    JP vec_write

does35_inline:
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    RET C
    CALL run32_pop_left
    RET C
    LD A,(DS35_WANT)
    OR A
    JR Z,does35_inline_void
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    CALL does35_boolean
    RET C
    JP run32_push_owned

does35_inline_void:
    LD HL,0
    LD DE,0
    JP run32_push_borrowed

does35_depth:
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP vec_length

does35_boolean:
    CALL scalar32_truth
    RET C
    PUSH AF
    LD C,A
    LD B,0
    CALL sv32_make_iv
    POP BC
    RET C
    PUSH DE
    PUSH HL
    PUSH BC
    CALL sv32_view
    POP BC
    INC HL
    LD A,B
    XOR 1
    OR 128
    LD (HL),A
    POP HL
    POP DE
    XOR A
    RET

; Called only on normal return, after restore loaded the outgoing frame.
does35_resume:
    LD A,(X32_CALL_CACHE+35)
    BIT 7,A
    RET Z
    AND 3
    LD (DS35_WANT),A
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    CALL does35_boolean
    RET C
    PUSH DE
    PUSH HL
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD A,1
    LD (X32_CALL_WANT),A
    LD A,(DS35_WANT)
    OR A
    RET NZ
    LD HL,X32_RESULT
    JP sv32_clear_owner

; Native goto &sub has already removed the ordinary frame. Apply the same
; conversion to its owned return value before returning to the caller.
does35_native_result:
    LD (UN34_RESULT),HL
    LD (UN34_RESULT+2),DE
    LD A,(UN35_RETURN)
    BIT 7,A
    RET Z
    AND 3
    LD (UN34_WANT),A
    XOR A
    LD (UN35_RETURN),A
    CALL does35_boolean
    RET C
    PUSH DE
    PUSH HL
    LD HL,UN34_RESULT
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (UN34_RESULT),HL
    LD (UN34_RESULT+2),DE
    RET

does35_isa:
    DB "isa"

does35_name:
    DB "DOES"
