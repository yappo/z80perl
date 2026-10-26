; A PV's failed numeric conversion writes its NV payload before reporting
; the warning, then finishes numeric flags after the hook. Keep the original
; scalar identity live and finish on that identity after the managed call.
WN42_TARGET EQU 0xCDB0
WN42_NUMBER EQU 0xCDB4
WN42_MODE EQU 0xCDBC
warning42_prepare:
    XOR A
    LD (WN42_MODE),A
    LD A,(X32_DIAG_FATAL)
    OR A
    JP NZ,warning41_freeze_legacy
    CALL warning41_is_string
    JP NZ,warning41_freeze_legacy
    LD A,(WN41_CATEGORY)
    CP 26
    JP NZ,warning41_freeze_legacy
    LD HL,(WN41_VALUE)
    LD DE,(WN41_VALUE+2)
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_PV
    JP NZ,warning41_freeze_legacy
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL sv32_retain
    RET C
    LD (WN42_TARGET),HL
    LD (WN42_TARGET+2),DE
    LD HL,S32_CACHE+8
    LD DE,N39_ORIGINAL_A
    LD BC,12
    LDIR
    XOR A
    LD (N39_PARSE_MODE),A
    CALL n39_parse
    RET C
    PUSH IX
    LD IX,N39_R
    CALL f64_unpack
    POP IX
    CALL f64_pack
    LD HL,N39_R
    LD DE,WN42_NUMBER
    LD BC,8
    LDIR
    LD A,1
    LD (WN42_MODE),A
    XOR A
    RET
warning42_finish:
    LD A,(WN42_MODE)
    OR A
    RET Z
    XOR A
    LD (WN42_MODE),A
    LD HL,(WN42_TARGET)
    LD DE,(WN42_TARGET+2)
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_RV
    JP Z,warning42_clear
    CP V32_NV
    JR NZ,warning42_current_kind
    LD HL,S32_CACHE+8
    LD DE,WN42_NUMBER
    LD BC,8
    LDIR
warning42_current_kind:
    CP V32_PV
    JR Z,warning42_cache
    LD HL,0
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD (V32_SOURCE_ID),HL
    LD (V32_SOURCE_ID+2),DE
    LD HL,(WN42_TARGET)
    LD DE,(WN42_TARGET+2)
    CALL sv32_assign
    RET C
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
    LD HL,(WN42_TARGET)
    LD DE,(WN42_TARGET+2)
    CALL sv32_view
    RET C
    INC HL
    SET 3,(HL)
warning42_cache:
    LD HL,(WN42_TARGET)
    LD DE,(WN42_TARGET+2)
    CALL scalar32_capture
    RET C
    LD HL,WN42_NUMBER
    LD DE,N39_R
    LD BC,8
    LDIR
    LD A,2
    LD (N39_R+8),A
    LD A,1
    LD (N39_PARSE_VALID),A
    CALL nc39_put
    RET C
    LD HL,(S32_CACHE+20)
    LD DE,(S32_CACHE+22)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,mm_capacity
warning42_clear:
    XOR A
    LD (WN42_MODE),A
    LD HL,WN42_TARGET
    JP sv32_clear_owner
; Only mode-2 numeric diagnostic rows use +20 as an owned SV. PRINT has
; integer indices in the same bytes, so check the row kind before transfer.
warning42_save:
    LD A,(WN42_MODE)
    LD (VC_ITEM+17),A
    OR A
    RET Z
    LD HL,WN42_TARGET
    LD DE,VC_ITEM+20
    LD BC,4
    LDIR
    LD HL,WN42_NUMBER
    LD DE,VC_ITEM+24
    LD BC,8
    LDIR
    XOR A
    RET
warning42_transferred:
    XOR A
    LD (WN42_MODE),A
    LD HL,0
    LD (WN42_TARGET),HL
    LD (WN42_TARGET+2),HL
    RET
warning42_restore:
    LD A,(HK32_ROW+11)
    CP 2
    JR Z,warning42_restore_numeric
    XOR A
    RET
warning42_restore_numeric:
    LD A,(HK32_ROW+17)
    LD (WN42_MODE),A
    OR A
    RET Z
    LD HL,HK32_ROW+20
    LD DE,WN42_TARGET
    LD BC,4
    LDIR
    LD HL,HK32_ROW+24
    LD DE,WN42_NUMBER
    LD BC,8
    LDIR
    XOR A
    LD (HK32_ROW+17),A
    LD HL,0
    LD (HK32_ROW+20),HL
    LD (HK32_ROW+22),HL
    LD A,(HK32_RETURNING)
    OR A
    JP Z,warning42_clear
    XOR A
    RET
; A private numeric cache without public string/numeric flags is defined,
; but stringification still reports uninitialized and produces empty text.
warning42_string_undef:
    LD A,(S32_CACHE)
    OR A
    RET Z
    CP V32_PV
    JR NZ,warning42_string_defined
    LD A,(S32_CACHE+1)
    AND 8
    JR Z,warning42_string_defined
    XOR A
    RET
warning42_string_defined:
    LD A,1
    OR A
    RET
