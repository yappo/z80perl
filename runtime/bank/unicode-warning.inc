; M56: LENGTH has already published its result before a warning callback.
; Kind 12 resumes at the following OP without adding WARN's return value.
UL56_SOURCE EQU 0xCDF0
UL56_SNAPSHOT EQU 0xCDF4
UL56_COUNT EQU 0xCDF8
UL56_CACHE_HIT EQU 0xCDFC
UL56_NATIVE EQU 0xCDFD
UL56_BAD EQU 0xCDFE
unicode56_length_begin:
    XOR A
    LD (UL56_CACHE_HIT),A
    LD (UL56_BAD),A
    LD A,(S32_CACHE)
    CP V32_PV
    JR Z,unicode56_length_source
    XOR A
    RET
unicode56_length_source:
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL sv32_retain
    RET C
    LD (UL56_SOURCE),HL
    LD (UL56_SOURCE+2),DE
    XOR A
    RET
unicode56_length_cached:
    LD HL,(UL56_SOURCE)
    LD DE,(UL56_SOURCE+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE+3)
    AND 2
    RET Z
    CALL nc56_length_get
    RET C
    OR A
    RET Z
    LD (UL56_CACHE_HIT),A
    RET
unicode56_length_warning:
    LD A,(UL56_BAD)
    OR A
    JP Z,unicode56_length_finish
    LD A,88
    CALL warning41_enabled_d
    RET C
    OR A
    JP Z,unicode56_length_finish
    DEC A
    LD (X32_DIAG_FATAL),A
    CALL io46_message_begin
    RET C
    LD HL,unicode56_length_text
    CALL unicode56_warning_text
    CALL diagnostic32_suffix_only
    RET C
    LD A,(EX32_CAPTURE)
    OR A
    CALL NZ,exception32_end_message
    RET C
    CALL hook32_start
    RET C
    OR A
    JR NZ,unicode56_length_suspend
    LD A,(X32_DIAG_FATAL)
    OR A
    JP Z,unicode56_length_finish
    CALL unicode56_length_drop
    RET C
    CALL exception32_uncaught_die
    RET C
    LD A,MM_E_DIE
    SCF
    RET
unicode56_length_suspend:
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
    LD A,12
    LD (VC_ITEM+11),A
    LD HL,UL56_SOURCE
    LD DE,VC_ITEM+12
    LD BC,12
    LDIR
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_write
    RET C
    LD HL,0
    LD (UL56_SOURCE),HL
    LD (UL56_SOURCE+2),HL
    LD (UL56_SNAPSHOT),HL
    LD (UL56_SNAPSHOT+2),HL
    LD A,1
    OR A
    RET
unicode56_length_resume:
    LD HL,HK32_VALUE
    CALL sv32_clear_owner
    RET C
    CALL unicode56_length_finish
    RET C
    LD HL,X32_OP+4
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    LD A,1
    OR A
    RET
unicode56_length_restore:
    LD A,(HK32_ROW+11)
    CP 12
    JR NZ,unicode56_length_restore_none
    LD HL,HK32_ROW+12
    LD DE,UL56_SOURCE
    LD BC,12
    LDIR
    XOR A
    LD (UL56_CACHE_HIT),A
    LD A,(HK32_RETURNING)
    OR A
    JP Z,unicode56_length_drop
    LD A,(HK32_RESUME_KIND)
    CP 1
    JP NZ,unicode56_length_drop
unicode56_length_restore_none:
    XOR A
    RET
unicode56_length_finish:
    LD A,(UL56_CACHE_HIT)
    OR A
    JR NZ,unicode56_length_drop
    LD HL,(UL56_SOURCE)
    LD DE,(UL56_SOURCE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,unicode56_length_drop
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_PV
    JR NZ,unicode56_length_drop
    LD A,(S32_CACHE+3)
    AND 2
    JR Z,unicode56_length_drop
    LD HL,(UL56_SNAPSHOT)
    LD DE,(UL56_SNAPSHOT+2)
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,S32_CACHE+8
    LD B,12
unicode56_length_unchanged:
    LD A,(DE)
    CP (HL)
    JR NZ,unicode56_length_drop
    INC DE
    INC HL
    DJNZ unicode56_length_unchanged
    LD HL,UL56_COUNT
    LD DE,NC56_LENGTH
    LD BC,4
    LDIR
    CALL nc56_length_put
    RET C
unicode56_length_drop:
    LD HL,UL56_SNAPSHOT
    CALL sv32_clear_owner
    RET C
    LD HL,UL56_SOURCE
    JP sv32_clear_owner
unicode56_warning_text:
    LD A,(HL)
    OR A
    RET Z
    CALL exception32_emit_byte
    INC HL
    JR unicode56_warning_text
unicode56_length_text:
    DB "Malformed UTF-8 character (unexpected end of string) in length",0

; Character streams check scalar values before the encoding layer. The
; managed continuation is [input PV, next byte offset]; the existing PRINT
; frame owns that AV in +28 and its IO in +24. No codec scratch survives a
; Perl callback. The high phase bit distinguishes this AV from a raw PV.
UP56_OFFSET EQU 0xCDE0
UP56_VALUE EQU 0xCDE4
UP56_CATEGORY EQU 0xCDEC
UP56_DIGIT EQU 0xCDED
UP56_SEEN EQU 0xCDEE
unicode56_print_check:
    LD HL,(I52_RESULT)
    LD DE,(I52_RESULT+2)
    CALL unicode51_capture
    RET C
unicode56_print_next:
    CALL unicode51_next
    RET C
    OR A
    JP Z,io56_print_layer
    CALL unicode56_print_category
    OR A
    JR Z,unicode56_print_next
    LD (UP56_CATEGORY),A
    CALL warning41_enabled_d
    RET C
    OR A
    JR Z,unicode56_print_next
    DEC A
    LD (X32_DIAG_FATAL),A
    LD HL,U50_VALUE
    LD DE,UP56_VALUE
    LD BC,8
    LDIR
    LD HL,U51_POS
    LD DE,UP56_OFFSET
    LD BC,4
    LDIR
    LD A,(X32_OP)
    CP 25
    JR NZ,unicode56_print_prepare
    CALL warn60_begin_secondary
    JR unicode56_print_format
unicode56_print_prepare:
    CALL unicode56_print_save
    RET C
    CALL io46_message_begin
unicode56_print_format:
    RET C
    LD A,(UP56_CATEGORY)
    CP 98
    LD HL,unicode56_super_prefix
    JR Z,unicode56_print_prefix
    CP 102
    LD HL,unicode56_surrogate_prefix
    JR Z,unicode56_print_prefix
    LD HL,unicode56_nonchar_prefix
unicode56_print_prefix:
    CALL unicode56_warning_text
    CALL unicode56_print_hex
    LD A,(UP56_CATEGORY)
    CP 98
    LD HL,unicode56_super_suffix
    JR Z,unicode56_print_op_name
    CP 102
    LD HL,unicode56_surrogate_suffix
    JR Z,unicode56_print_suffix
    LD HL,unicode56_nonchar_suffix
unicode56_print_op_name:
    CALL unicode56_warning_text
    LD A,(X32_OP)
    CP 25
    LD HL,unicode56_warn_name
    JR Z,unicode56_print_suffix
    LD HL,unicode56_print_name
unicode56_print_suffix:
    CALL unicode56_warning_text
    LD A,(X32_OP)
    CP 25
    JR Z,unicode56_warn_resume
    CALL diagnostic32_suffix_only
    RET C
    LD A,(EX32_CAPTURE)
    OR A
    CALL NZ,exception32_end_message
    RET C
    CALL hook32_start
    RET C
    OR A
    JP NZ,io52_warning_suspended
    LD A,(X32_DIAG_FATAL)
    OR A
    JR Z,unicode56_print_resume
    CALL io52_warning_drop
    RET C
    LD A,(WP52_PHASE)
    AND 127
    LD (WP52_PHASE),A
    CALL exception32_uncaught_die
    RET C
    LD A,MM_E_DIE
    SCF
    RET
unicode56_warn_resume:
    CALL warn60_end_secondary
    RET C
    OR A
    RET NZ
    JR unicode56_print_restore_cursor
unicode56_print_resume:
    LD A,1
    CALL unicode56_print_get
    RET C
    CALL n39_magnitude32
    RET C
    LD (UP56_OFFSET),HL
    LD (UP56_OFFSET+2),DE
    XOR A
    CALL unicode56_print_get
    RET C
    CALL sv32_retain
    RET C
    PUSH DE
    PUSH HL
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    LD (I52_RESULT),HL
    LD (I52_RESULT+2),DE
    CALL io52_warning_drop
    RET C
unicode56_print_restore_cursor:
    LD HL,(I52_RESULT)
    LD DE,(I52_RESULT+2)
    CALL unicode51_capture
    RET C
    LD HL,UP56_OFFSET
    LD DE,U51_POS
    LD BC,4
    LDIR
    LD A,(WP52_PHASE)
    AND 127
    LD (WP52_PHASE),A
    LD A,V51_UTF8
    LD (I52_TARGET_CHAR),A
    JP unicode56_print_next
unicode56_print_get:
    LD L,A
    LD H,0
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    LD HL,(WP52_PV)
    LD DE,(WP52_PV+2)
    JP av32_get
unicode56_print_save:
    CALL av32_new
    RET C
    LD (WP52_PV),HL
    LD (WP52_PV+2),DE
    LD HL,I52_RESULT
    LD DE,ST32_VALUE
    LD BC,4
    LDIR
    LD HL,(WP52_PV)
    LD DE,(WP52_PV+2)
    CALL stack32_push
    RET C
    LD HL,(UP56_OFFSET)
    LD DE,(UP56_OFFSET+2)
    CALL n39_from_u32
    CALL n39_make
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD (ST32_VALUE),HL
    LD (ST32_VALUE+2),DE
    LD HL,(WP52_PV)
    LD DE,(WP52_PV+2)
    CALL stack32_push
    RET C
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
    LD A,(WP52_PHASE)
    OR 128
    LD (WP52_PHASE),A
    XOR A
    RET
unicode56_print_category:
    LD HL,U50_VALUE+3
    LD B,5
    XOR A
unicode56_print_high:
    OR (HL)
    INC HL
    DJNZ unicode56_print_high
    JR NZ,unicode56_print_super
    LD A,(U50_VALUE+2)
    CP 17
    JR NC,unicode56_print_super
    OR A
    JR NZ,unicode56_print_nonchar_end
    LD A,(U50_VALUE+1)
    AND 248
    CP 216
    LD A,102
    RET Z
    LD HL,(U50_VALUE)
    LD DE,0xFDD0
    OR A
    SBC HL,DE
    JR C,unicode56_print_nonchar_end
    LD A,H
    OR A
    JR NZ,unicode56_print_nonchar_end
    LD A,L
    CP 32
    JR C,unicode56_print_nonchar
unicode56_print_nonchar_end:
    LD A,(U50_VALUE+1)
    CP 255
    JR NZ,unicode56_print_good
    LD A,(U50_VALUE)
    CP 254
    JR NC,unicode56_print_nonchar
unicode56_print_good:
    XOR A
    RET
unicode56_print_super:
    LD A,98
    RET
unicode56_print_nonchar:
    LD A,100
    RET
unicode56_print_hex:
    LD A,15
    LD (UP56_DIGIT),A
    XOR A
    LD (UP56_SEEN),A
unicode56_hex_next:
    LD A,(UP56_DIGIT)
    SRL A
    LD E,A
    LD D,0
    LD HL,UP56_VALUE
    ADD HL,DE
    LD B,(HL)
    LD A,(UP56_DIGIT)
    AND 1
    LD A,B
    JR Z,unicode56_hex_low
    RRCA
    RRCA
    RRCA
    RRCA
unicode56_hex_low:
    AND 15
    LD B,A
    LD A,(UP56_SEEN)
    OR B
    JR Z,unicode56_hex_skip
    LD A,1
    LD (UP56_SEEN),A
    LD A,B
    CALL io52_hex_digit
    CALL exception32_emit_byte
unicode56_hex_skip:
    LD A,(UP56_DIGIT)
    OR A
    RET Z
    DEC A
    LD (UP56_DIGIT),A
    JR unicode56_hex_next
unicode56_super_prefix:
    DB "Code point 0x",0
unicode56_super_suffix:
    DB " is not Unicode, may not be portable in ",0
unicode56_surrogate_prefix:
    DB "Unicode surrogate U+",0
unicode56_surrogate_suffix:
    DB " is illegal in UTF-8",0
unicode56_nonchar_prefix:
    DB "Unicode non-character U+",0
unicode56_nonchar_suffix:
    DB " is not recommended for open interchange in ",0
unicode56_print_name:
    DB "print",0
unicode56_warn_name:
    DB "warn",0
