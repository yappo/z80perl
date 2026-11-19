; Logical source names borrow BUF IDs from constants owned by the unit.
; They never replace the physical source name used to load/display the file.
CC59_LINE_NAME EQU 0xC9C8
CC59_LINE_NUMBER EQU 0xC9CC
CC59_LINE_ACTIVE EQU 0xC15F

; Called only at '#'. A=1: consumed a valid directive including its newline;
; A=0: ordinary comment, caller skips the remainder. Carry is a real error.
line59_directive:
    LD HL,(CC32_COLUMN+2)
    LD A,H
    OR L
    JR NZ,line59_ignore
    LD HL,(CC32_COLUMN)
    DEC HL
    LD A,H
    OR L
    JR NZ,line59_ignore
    CALL source32_take
    CALL line59_space
    CP 108
    JR NZ,line59_ignore
    CALL source32_take
    CALL source32_peek
    CP 105
    JR NZ,line59_ignore
    CALL source32_take
    CALL source32_peek
    CP 110
    JR NZ,line59_ignore
    CALL source32_take
    CALL source32_peek
    CP 101
    JR NZ,line59_ignore
    CALL source32_take
    CALL source32_peek
    CP 32
    JR Z,line59_number_start
    CP 9
    JR NZ,line59_ignore
line59_number_start:
    CALL line59_space
    CP 48
    JR C,line59_ignore
    CP 58
    JR NC,line59_ignore
    LD HL,0
    LD (CC59_LINE_NUMBER),HL
    LD (CC59_LINE_NUMBER+2),HL
line59_digit:
    CALL source32_take
    SUB 48
    PUSH AF
    LD HL,(CC59_LINE_NUMBER)
    LD DE,(CC59_LINE_NUMBER+2)
    ADD HL,HL
    RL E
    RL D
    PUSH DE
    PUSH HL
    ADD HL,HL
    RL E
    RL D
    ADD HL,HL
    RL E
    RL D
    POP BC
    ADD HL,BC
    EX DE,HL
    POP BC
    ADC HL,BC
    EX DE,HL
    POP BC
    LD C,B
    LD B,0
    ADD HL,BC
    JR NC,line59_digit_ready
    INC DE
line59_digit_ready:
    LD (CC59_LINE_NUMBER),HL
    LD (CC59_LINE_NUMBER+2),DE
    CALL source32_peek
    JR C,line59_number_end
    CP 48
    JR C,line59_number_end
    CP 58
    JR C,line59_digit
line59_number_end:
    CP 32
    JR Z,line59_filename
    CP 9
    JR Z,line59_filename
    CP 13
    JR Z,line59_filename
    CP 10
    JR Z,line59_filename
    OR A
    JR Z,line59_filename
line59_ignore:
    LD A,(CC32_ERRNO)
    OR A
    RET Z
    SCF
    RET
line59_filename:
    CALL lexer32_clear
    RET C
    CALL line59_space
    LD B,0
    CP 34
    JR NZ,line59_filename_mode
    LD B,34
line59_filename_mode:
    LD A,B
    LD (CC32_LEX_SIGIL),A
    OR A
    CALL NZ,source32_take
line59_filename_byte:
    CALL source32_peek
    JR C,line59_filename_end
    CP 10
    JR Z,line59_filename_end
    LD B,A
    LD A,(CC32_LEX_SIGIL)
    OR A
    LD A,B
    JR Z,line59_filename_unquoted
    CP 34
    JR Z,line59_filename_close
    JR line59_filename_append
line59_filename_unquoted:
    CP 33
    JR C,line59_filename_end
line59_filename_append:
    CALL source32_take
    CALL lexer32_append
    RET C
    JR line59_filename_byte
line59_filename_close:
    CALL source32_take
    XOR A
    LD (CC32_LEX_SIGIL),A
line59_filename_end:
    LD A,(CC32_LEX_SIGIL)
    OR A
    JR NZ,line59_ignore
line59_trailing:
    CALL line59_space
    CP 13
    JR Z,line59_trailing_take
    CP 12
    JR NZ,line59_trailing_end
line59_trailing_take:
    CALL source32_take
    JR line59_trailing
line59_trailing_end:
    CP 10
    JR Z,line59_accept
    OR A
    JR NZ,line59_ignore
line59_accept:
    LD HL,(CC32_LEX_LENGTH)
    LD DE,(CC32_LEX_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,line59_apply
    CALL lexer32_pv
    RET C
    ; A long lexer PV may cover only part of a reserved buffer. Filenames
    ; are byte strings here; the key helper gives an exact-length payload.
    CALL scalar32_key
    PUSH AF
    PUSH DE
    PUSH HL
    LD HL,(CC32_LEX_VALUE)
    LD DE,(CC32_LEX_VALUE+2)
    CALL sv32_release
    POP HL
    POP DE
    POP AF
    RET C
    CALL lexer32_constant
    RET C
    ; This constant is reachable through source locations rather than CONST
    ; OPs. Keep it during the compiler's one-time literal-pool sweep.
    CALL collect32_constant
    RET C
    ; make_pv may share an existing short BUF; borrow the published SV's
    ; payload, not the temporary buffer that lexer32_pv has released.
    LD HL,(CC32_TOKEN_VALUE)
    LD DE,(CC32_TOKEN_VALUE+2)
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    CALL named32_read_id
    LD (CC59_LINE_NAME),HL
    LD (CC59_LINE_NAME+2),DE
line59_apply:
    CALL source32_peek
    JR C,line59_apply_line
    CALL source32_take
    RET C
line59_apply_line:
    LD HL,CC59_LINE_NUMBER
    LD DE,CC32_LINE
    LD BC,4
    LDIR
    LD HL,0
    LD (CC32_TOKEN_VALUE),HL
    LD (CC32_TOKEN_VALUE+2),HL
    LD A,1
    LD (CC59_LINE_ACTIVE),A
    OR A
    RET
line59_space:
    CALL source32_peek
    RET C
    CP 32
    JR Z,line59_space_take
    CP 9
    RET NZ
line59_space_take:
    CALL source32_take
    RET C
    JR line59_space

line59_current_name:
    LD HL,(CC59_LINE_NAME)
    LD DE,(CC59_LINE_NAME+2)
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_view
    RET C
    LD DE,28
    ADD HL,DE
    JP named32_read_id
