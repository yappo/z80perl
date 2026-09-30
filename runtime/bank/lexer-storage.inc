; Lexer scratch and all token locations live in the compiler page. Token
; values borrow readonly scalars from the unit's literal pool; names are PV
; bytes, not pointers into source. Name resolution is a compiler operation.
; Scratch is an owned width-1 vector, lazily created and released at delete.
CC32_LEX_SCRATCH EQU 0xC0E0
CC32_LEX_LENGTH EQU 0xC0E4
CC32_LEX_BUFFER EQU 0xC0E8
CC32_LEX_VALUE EQU 0xC0EC
CC32_LEX_ERROR EQU 0xC0F0
CC32_LEX_CHAR EQU 0xC0F1
CC32_LEX_PREVIOUS EQU 0xC0F2
CC32_LEX_KIND EQU 0xC0F4
CC32_LEX_EXPECT_NAME EQU 0xC0F6
CC32_LEX_SIGIL EQU 0xC0F7
CC32_LEX_NUMBER EQU 0xC0F8
CC32_LEX_LEADING_ZERO EQU 0xC0FA
CC32_LEX_DIGITS EQU 0xC0FB
CC32_LEX_START EQU 0xC100
CC32_LEX_MARK EQU 0xC110
CC32_LEX_PREFIX EQU 0xC120
CC32_LEX_PREFIX_LENGTH EQU 0xC130
CC32_LEX_QUOTE EQU 0xC132
CC32_LEX_CLOSE EQU 0xC133
CC32_LEX_BRACED EQU 0xC134
CC32_LEX_PENDING EQU 0xC135
CC32_LEX_DEPTH EQU 0xC138
CC32_LEX_INTERP EQU 0xC13C
CC32_LEX_QW EQU 0xC13D
CC32_LEX_QW_COMMA EQU 0xC13E
CC32_LEX_OPEN EQU 0xC13F
CC32_LEX_WRITE_PAGE EQU 0xC144
CC32_LEX_WRITE_OFFSET EQU 0xC146
CC32_LEX_WRITE_LEFT EQU 0xC148
CC32_LEX_WRITE_BUFFER EQU 0xC14C
MM_E_UNSUPPORTED EQU 32

lexer32_destroy:
    LD HL,(CC32_LEX_SCRATCH)
    LD DE,(CC32_LEX_SCRATCH+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP vec_delete
lexer32_clear:
    XOR A
    LD (CC32_LEX_PREFIX_LENGTH),A
    LD HL,0
    LD (CC32_LEX_LENGTH),HL
    LD (CC32_LEX_LENGTH+2),HL
    LD (CC32_LEX_WRITE_LEFT),HL
    LD HL,(CC32_LEX_SCRATCH)
    LD DE,(CC32_LEX_SCRATCH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,lexer32_clear_done
    LD BC,1
    CALL vec_new
    RET C
    LD (CC32_LEX_SCRATCH),HL
    LD (CC32_LEX_SCRATCH+2),DE
lexer32_clear_done:
    XOR A
    RET
; The vector reserves chunks; the compiler keeps the logical token length.
; A cached physical range survives remapping, never a live CPU pointer.
lexer32_append:
    LD (CC32_LEX_CHAR),A
    LD HL,(CC32_LEX_WRITE_LEFT)
    LD A,H
    OR L
    JR NZ,lexer32_append_write
    LD HL,(CC32_LEX_LENGTH)
    LD DE,256
    ADD HL,DE
    LD (VC_COUNT),HL
    LD HL,(CC32_LEX_LENGTH+2)
    LD DE,0
    ADC HL,DE
    LD (VC_COUNT+2),HL
    JR NC,lexer32_append_reserve
    LD HL,65535
    LD (VC_COUNT),HL
    LD (VC_COUNT+2),HL
lexer32_append_reserve:
    LD HL,(CC32_LEX_SCRATCH)
    LD DE,(CC32_LEX_SCRATCH+2)
    CALL vec_resize
    RET C
    LD HL,(CC32_LEX_SCRATCH)
    LD DE,(CC32_LEX_SCRATCH+2)
    CALL vec_length
    RET C
    LD HL,VC_CACHE+8
    LD DE,CC32_LEX_WRITE_BUFFER
    LD BC,4
    LDIR
    LD HL,CC32_LEX_LENGTH
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(CC32_LEX_WRITE_BUFFER)
    LD DE,(CC32_LEX_WRITE_BUFFER+2)
    CALL buf_page
    RET C
    LD (CC32_LEX_WRITE_PAGE),HL
    LD (CC32_LEX_WRITE_OFFSET),DE
    LD HL,4096
    OR A
    SBC HL,DE
    LD DE,256
    OR A
    SBC HL,DE
    JR NC,lexer32_append_full_chunk
    ADD HL,DE
    EX DE,HL
lexer32_append_full_chunk:
    LD (CC32_LEX_WRITE_LEFT),DE
lexer32_append_write:
    ; Increment is checked before writing and cannot wrap the logical length.
    LD HL,CC32_LEX_LENGTH
    CALL source32_increment
    RET C
    IN A,(0x91)
    LD H,A
    IN A,(0x90)
    LD L,A
    PUSH HL
    LD HL,(CC32_LEX_WRITE_PAGE)
    LD A,L
    OUT (0x90),A
    LD A,H
    OUT (0x91),A
    LD HL,(CC32_LEX_WRITE_OFFSET)
    LD DE,0x8000
    ADD HL,DE
    LD A,(CC32_LEX_CHAR)
    LD (HL),A
    POP HL
    LD A,L
    OUT (0x90),A
    LD A,H
    OUT (0x91),A
    LD HL,(CC32_LEX_WRITE_OFFSET)
    INC HL
    LD (CC32_LEX_WRITE_OFFSET),HL
    LD HL,(CC32_LEX_WRITE_LEFT)
    DEC HL
    LD (CC32_LEX_WRITE_LEFT),HL
    LD A,(CC32_LEX_PREFIX_LENGTH)
    CP 16
    JR NC,lexer32_append_done
    LD E,A
    LD D,0
    LD HL,CC32_LEX_PREFIX
    ADD HL,DE
    LD A,(CC32_LEX_CHAR)
    LD (HL),A
    LD A,E
    INC A
    LD (CC32_LEX_PREFIX_LENGTH),A
lexer32_append_done:
    XOR A
    RET
; Snapshot a vector's bytes. It must not share a mutable scratch buffer.
lexer32_pv:
    LD HL,(CC32_LEX_LENGTH)
    LD DE,(CC32_LEX_LENGTH+2)
    CALL buf_new
    RET C
    LD (CC32_LEX_BUFFER),HL
    LD (CC32_LEX_BUFFER+2),DE
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    LD HL,(CC32_LEX_SCRATCH)
    LD DE,(CC32_LEX_SCRATCH+2)
    CALL vec_length
    JR C,lexer32_pv_rollback
    LD HL,(CC32_LEX_LENGTH)
    LD DE,(CC32_LEX_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,lexer32_pv_copied
    LD HL,VC_CACHE+8
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,CC32_LEX_LENGTH
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_SRC_POS),HL
    LD (BF_SRC_POS+2),HL
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    CALL buf_copy
    JR C,lexer32_pv_rollback
lexer32_pv_copied:
    LD HL,(CC32_LEX_BUFFER)
    LD DE,(CC32_LEX_BUFFER+2)
    CALL sv32_make_pv
    JR C,lexer32_pv_rollback
    LD (CC32_LEX_VALUE),HL
    LD (CC32_LEX_VALUE+2),DE
    LD HL,(CC32_LEX_BUFFER)
    LD DE,(CC32_LEX_BUFFER+2)
    CALL buf_release
    RET C
    LD HL,(CC32_LEX_VALUE)
    LD DE,(CC32_LEX_VALUE+2)
    RET
lexer32_pv_rollback:
    LD (CC32_LEX_ERROR),A
    LD HL,(CC32_LEX_BUFFER)
    LD DE,(CC32_LEX_BUFFER+2)
    CALL buf_release
    LD A,(CC32_LEX_ERROR)
    SCF
    RET
; Consume an owned temporary scalar and publish a borrowed unit constant.
lexer32_constant:
    LD (CC32_LEX_VALUE),HL
    LD (CC32_LEX_VALUE+2),DE
    LD (U32_VALUE),HL
    LD (U32_VALUE+2),DE
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_constant
    JR C,lexer32_constant_failed
    LD (CC32_TOKEN_VALUE),HL
    LD (CC32_TOKEN_VALUE+2),DE
    CALL sv32_release
    RET C
    LD HL,(CC32_LEX_VALUE)
    LD DE,(CC32_LEX_VALUE+2)
    JP sv32_release
lexer32_constant_failed:
    LD (CC32_LEX_ERROR),A
    LD HL,(CC32_LEX_VALUE)
    LD DE,(CC32_LEX_VALUE+2)
    CALL sv32_release
    LD A,(CC32_LEX_ERROR)
    SCF
    RET
lexer32_text_value:
    CALL lexer32_pv
    RET C
    JP lexer32_constant
lexer32_location:
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_new_location
    RET C
    LD (CC32_TOKEN_LOCATION),HL
    LD (CC32_TOKEN_LOCATION+2),DE
    CALL location32_view
    LD DE,4
    ADD HL,DE
    EX DE,HL
    LD HL,CC32_LEX_START+4
    LD BC,4
    LDIR
    LD HL,CC32_LEX_START
    LD BC,4
    LDIR
    LD HL,CC32_LEX_START+8
    LD BC,4
    LDIR
    XOR A
    RET
lexer32_mark:
    LD HL,CC32_POSITION
    LD DE,CC32_LEX_MARK
    LD BC,12
    LDIR
    RET
lexer32_restore:
    LD HL,CC32_LEX_MARK
    LD DE,CC32_POSITION
    LD BC,12
    LDIR
    XOR A
    LD (CC32_CACHE_VALID),A
    RET
; Look at the immediately following byte, retaining position/line/column.
lexer32_ahead:
    CALL lexer32_mark
    CALL source32_take
    JR C,lexer32_ahead_restore
    CALL source32_peek
lexer32_ahead_restore:
    PUSH AF
    CALL lexer32_restore
    POP AF
    RET
lexer32_unsupported:
    LD A,MM_E_UNSUPPORTED
    JP parser32_failed
lexer32_syntax:
    LD A,MM_E_SYNTAX
    JP parser32_failed
