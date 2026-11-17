; A is the even bit offset from warnings.pm. Return 0 disabled, 1 warning,
; 2 fatal. The current location owns the PV; this helper borrows it only.
; STD consults $^W, then the category's default bit from warnings.h.
WC41_BIT EQU 0xEFCE
WC41_BYTE EQU 0xEFCF
WC41_POLICY EQU 0xEFD0
warning41_enabled:
    LD (WC41_BIT),A
    ; op.c:fold_constants evaluates with effective $^W=1. An explicit
    ; lexical warning mask still takes precedence over this default.
    LD A,(X56_FOLDING)
    LD (WC41_POLICY),A
    JR warning41_location_mask
warning41_enabled_d:
    LD (WC41_BIT),A
    LD A,1
    LD (WC41_POLICY),A
warning41_location_mask:
    LD HL,(X32_OP+20)
    LD DE,(X32_OP+22)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,warning41_default
    CALL location32_view
    RET C
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
warning41_enabled_mask:
    LD A,H
    OR L
    OR D
    OR E
    JR Z,warning41_default
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,S32_CACHE+8
    LD BC,12
    LDIR
    LD A,(WC41_BIT)
    SRL A
    SRL A
    SRL A
    LD L,A
    LD H,0
    LD DE,(S32_CACHE+16)
    OR A
    SBC HL,DE
    LD HL,0
    LD DE,(S32_CACHE+18)
    SBC HL,DE
    JR NC,warning41_disabled
    LD A,(WC41_BIT)
    SRL A
    SRL A
    SRL A
    LD E,A
    LD D,0
    LD HL,(S32_CACHE+12)
    ADD HL,DE
    LD (BF_POS),HL
    LD HL,(S32_CACHE+14)
    LD DE,0
    ADC HL,DE
    LD (BF_POS+2),HL
    LD HL,(S32_CACHE+8)
    LD DE,(S32_CACHE+10)
    CALL buf_page
    RET C
    CALL byte32_map
    LD B,(HL)
    LD A,(WC41_BIT)
    AND 7
    JR Z,warning41_pair
    LD C,A
warning41_shift_pair:
    SRL B
    DEC C
    JR NZ,warning41_shift_pair
warning41_pair:
    LD A,B
    AND 1
    RET Z
    LD A,B
    AND 2
    RET NZ
    LD A,1
    OR A
    RET
warning41_disabled:
    XOR A
    RET
warning41_default:
    LD A,(WC41_POLICY)
    OR A
    RET NZ
    LD A,(W41_GLOBAL)
    OR A
    RET NZ
    LD A,(WC41_BIT)
    SRL A
    SRL A
    SRL A
    LD E,A
    LD D,0
    LD HL,warning41_default_bits
    ADD HL,DE
    LD B,(HL)
    LD A,(WC41_BIT)
    AND 7
    JR Z,warning41_pair
    LD C,A
    JR warning41_shift_pair
warning41_default_bits:
    DB 0x10,0x01,0,0,0,0x50,0x04,0,0,0,0,0,0x01,0x40,0x05,0x45,0x55,0x15,0x55,0x55,0x01
