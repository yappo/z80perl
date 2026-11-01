; Short ASCII method keys need only one byte buffer and one PV. The general
; normalizer remains responsible for Unicode, qualified method names, unusual
; bytes and names longer than the 24-byte scalar conversion workspace.
; The general namespace normalizer is not running during this fast path.
; Reuse its scratch, never the adjacent AUTOLOAD fields at CF60.
MK53_LENGTH EQU 0xC8D8
MK53_COLON EQU 0xC8A9
MK53_CHUNK EQU 0xC8E0

mro53_short_key:
    LD HL,0
    LD (MK53_LENGTH),HL
    LD HL,(MR34_CURRENT)
    LD DE,(MR34_CURRENT+2)
    LD A,1
    CALL mro53_key_part
    RET C
    OR A
    RET Z
    LD A,(S32_BYTES)
    CP 58
    JR Z,mro53_key_fallback
    LD HL,(MK53_LENGTH)
    LD A,L
    CP 4
    JR C,mro53_key_separator
    LD HL,(S32_BYTES)
    LD DE,0x616D
    OR A
    SBC HL,DE
    JR NZ,mro53_key_separator
    LD HL,(S32_BYTES+2)
    LD DE,0x6E69
    OR A
    SBC HL,DE
    JR NZ,mro53_key_separator
    LD A,(MK53_LENGTH)
    CP 4
    JR Z,mro53_key_main
    CP 6
    JR C,mro53_key_separator
    LD HL,(S32_BYTES+4)
    LD DE,0x3A3A
    OR A
    SBC HL,DE
    JR Z,mro53_key_fallback
    JR mro53_key_separator
mro53_key_main:
    LD HL,0
    LD (MK53_LENGTH),HL
    JR mro53_key_method
mro53_key_separator:
    LD HL,(MK53_LENGTH)
    LD A,L
    CP 22
    JR NC,mro53_key_fallback
    LD DE,S32_BYTES
    ADD HL,DE
    LD (HL),58
    INC HL
    LD (HL),58
    LD HL,(MK53_LENGTH)
    INC HL
    INC HL
    LD (MK53_LENGTH),HL
mro53_key_method:
    LD HL,(MR34_KEY)
    LD DE,(MR34_KEY+2)
    XOR A
    CALL mro53_key_part
    RET C
    OR A
    RET Z
    LD HL,(MK53_LENGTH)
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    PUSH DE
    PUSH HL
    LD HL,MR34_KEY
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (MR34_KEY),HL
    LD (MR34_KEY+2),DE
    LD A,1
    OR A
    RET
mro53_key_fallback:
    XOR A
    RET

; Append a borrowed flat PV to S32_BYTES. A permits ':' only in class names.
; Return A=0 for the ordinary path, A=1 for success, carry for storage errors.
mro53_key_part:
    LD (MK53_COLON),A
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_PV
    JR NZ,mro53_key_fallback
    PUSH HL
    LD DE,3
    ADD HL,DE
    BIT 1,(HL)
    POP HL
    JR NZ,mro53_key_fallback
    LD DE,8
    ADD HL,DE
    LD DE,NS32_RANGE
    LD BC,12
    LDIR
    LD HL,(NS32_RANGE+10)
    LD A,H
    OR L
    JR NZ,mro53_key_fallback
    LD HL,(NS32_RANGE+8)
    LD A,H
    OR L
    JR Z,mro53_key_fallback
    LD DE,(MK53_LENGTH)
    ADD HL,DE
    JR C,mro53_key_fallback
    LD A,H
    OR A
    JR NZ,mro53_key_fallback
    LD A,L
    CP 25
    JR NC,mro53_key_fallback
mro53_key_copy:
    LD HL,NS32_RANGE+4
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(NS32_RANGE)
    LD DE,(NS32_RANGE+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,4096
    OR A
    SBC HL,DE
    LD BC,(NS32_RANGE+8)
    OR A
    SBC HL,BC
    JR NC,mro53_key_chunk
    ADD HL,BC
    LD B,H
    LD C,L
mro53_key_chunk:
    LD (MK53_CHUNK),BC
    LD HL,0xD000
    ADD HL,DE
    PUSH HL
    LD B,C
mro53_key_validate:
    LD A,(HL)
    CP 58
    JR NZ,mro53_key_identifier
    LD A,(MK53_COLON)
    OR A
    JR NZ,mro53_key_byte_ok
    JR mro53_key_invalid
mro53_key_identifier:
    CP 95
    JR Z,mro53_key_byte_ok
    CP 48
    JR C,mro53_key_invalid
    CP 58
    JR C,mro53_key_byte_ok
    AND 0xDF
    CP 65
    JR C,mro53_key_invalid
    CP 91
    JR NC,mro53_key_invalid
mro53_key_byte_ok:
    INC HL
    DJNZ mro53_key_validate
    LD HL,(MK53_LENGTH)
    LD DE,S32_BYTES
    ADD HL,DE
    EX DE,HL
    POP HL
    LD BC,(MK53_CHUNK)
    LDIR
    LD HL,(MK53_LENGTH)
    LD BC,(MK53_CHUNK)
    ADD HL,BC
    LD (MK53_LENGTH),HL
    LD HL,(NS32_RANGE+8)
    OR A
    SBC HL,BC
    LD (NS32_RANGE+8),HL
    LD A,H
    OR L
    JR Z,mro53_key_part_done
    LD HL,(NS32_RANGE+4)
    ADD HL,BC
    LD (NS32_RANGE+4),HL
    LD HL,(NS32_RANGE+6)
    LD BC,0
    ADC HL,BC
    LD (NS32_RANGE+6),HL
    JP mro53_key_copy
mro53_key_invalid:
    POP HL
    XOR A
    RET
mro53_key_part_done:
    LD A,1
    OR A
    RET
