; Perl 5.37+ feature bundles make a required module return true. Keep the
; final compilation setting on the unit; an explicit return uses its own COP.
X51_MODULE_RETURN EQU 0xC145
module51_bundle:
    AND 60
    CP 28
    JR C,module51_bundle_false
    CP 40
    JR NC,module51_bundle_false
    LD A,1
    OR A
    RET
module51_bundle_false:
    XOR A
    RET
module51_compile:
    LD A,(CC32_HINTS+3)
    CALL module51_bundle
    PUSH AF
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_view
    LD DE,72
    ADD HL,DE
    POP AF
    LD (HL),A
    XOR A
    RET
module51_return:
    LD HL,(X32_OP+20)
    LD DE,(X32_OP+22)
    CALL location32_view
    RET C
    LD DE,19
    ADD HL,DE
    LD A,(HL)
    CALL module51_bundle
    OR 2
    LD (X51_MODULE_RETURN),A
    XOR A
    RET
module51_result:
    LD A,(X51_MODULE_RETURN)
    BIT 1,A
    JR NZ,module51_result_flag
    LD HL,(X32_UNIT_ID)
    LD DE,(X32_UNIT_ID+2)
    CALL unit32_view
    RET C
    LD DE,72
    ADD HL,DE
    LD A,(HL)
module51_result_flag:
    AND 1
    JR Z,module51_original_result
    LD BC,1
    JP sv32_make_iv
module51_original_result:
    LD HL,(X32_LAST)
    LD DE,(X32_LAST+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,module51_retain_result
    LD A,MM_E_MODULE_FALSE
    SCF
    RET
module51_retain_result:
    JP sv32_retain
