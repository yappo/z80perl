; The warning frame owns the original print IO (+24) and a frozen PV (+28).
; Restarting PRINT skips the already emitted separator and resumes this value.
WP52_PV EQU 0xCDC4
WP52_PHASE EQU 0xCDC8
io52_wide_warning:
    LD A,(X32_OP)
    CP 25                         ; WARN
    JP Z,warn60_wide
    LD A,88
    CALL warning41_enabled_d
    RET C
    OR A
    RET Z
    DEC A
    LD (X32_DIAG_FATAL),A
    LD HL,(I52_RESULT)
    LD DE,(I52_RESULT+2)
    CALL sv32_retain
    RET C
    LD (WP52_PV),HL
    LD (WP52_PV+2),DE
    CALL io46_message_begin
    RET C
    LD HL,io52_wide_text
    CALL io52_warning_text
    CALL diagnostic32_suffix_only
    RET C
    LD A,(EX32_CAPTURE)
    OR A
    CALL NZ,exception32_end_message
    RET C
    CALL hook32_start
    RET C
    OR A
    JR NZ,io52_warning_suspended
    CALL io52_warning_drop
    RET C
    LD A,(X32_DIAG_FATAL)
    OR A
    RET Z
    CALL exception32_uncaught_die
    RET C
    LD A,MM_E_DIE
    SCF
    RET
io52_warning_suspended:
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_length
    RET C
    CALL caller32_depth_decrement
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_read
    RET C
    LD A,10
    LD (VC_ITEM+11),A
    LD A,(WP52_PHASE)
    LD (VC_ITEM+10),A
    LD HL,X32_INDEX
    LD DE,VC_ITEM+12
    LD BC,4
    LDIR
    LD HL,X32_START
    LD DE,VC_ITEM+16
    LD BC,4
    LDIR
    LD HL,X32_END
    LD DE,VC_ITEM+20
    LD BC,4
    LDIR
    LD HL,WP52_PV
    LD DE,VC_ITEM+28
    LD BC,4
    LDIR
    CALL io47_print_save
    RET C
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_write
    RET C
    LD HL,0
    LD (WP52_PV),HL
    LD (WP52_PV+2),HL
    LD (WP47_IO),HL
    LD (WP47_IO+2),HL
    LD A,1
    OR A
    RET
io52_warning_restore:
    LD A,(HK32_ROW+11)
    CP 10
    JR NZ,io52_warning_no_restore
    LD A,(HK32_ROW+10)
    LD (WP52_PHASE),A
    LD HL,HK32_ROW+28
    LD DE,WP52_PV
    LD BC,4
    LDIR
    LD A,(HK32_RETURNING)
    OR A
    JP Z,io56_warning_abandon
    LD A,(HK32_RESUME_KIND)
    CP 1
    JP NZ,io56_warning_abandon
io52_warning_no_restore:
    XOR A
    RET
io56_warning_abandon:
    XOR A
    LD (WP52_PHASE),A
io52_warning_drop:
    LD HL,WP52_PV
    JP sv32_clear_owner
io52_warning_text:
    LD A,(HL)
    OR A
    RET Z
    CALL exception32_emit_byte
    INC HL
    JR io52_warning_text
io52_wide_text:
    DB "Wide character in print",0
; After the resumed IO has been restored, consume the owned snapshot once.
io52_print_resume_value:
    LD A,(WP52_PHASE)
    BIT 7,A
    JR Z,io56_resume_raw
    CALL unicode56_print_resume
    JP C,io46_boolean_result
    OR A
    RET NZ
    JR io56_resume_advance
io56_resume_raw:
    LD HL,(WP52_PV)
    LD DE,(WP52_PV+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    LD BC,0
    LD (WP52_PV),BC
    LD (WP52_PV+2),BC
    CALL io47_print_pv_bytes
    JP C,io46_boolean_result
io56_resume_advance:
    LD A,(WP52_PHASE)
    CP 1
    JP Z,io52_after_separator
    CP 2
    JP Z,io46_true
    JP io46_print_advance
