; pp_pack.c's c/C overflow diagnostics. A warning hook may itself call
; pack, overwrite its arguments, or throw. Save the pending builder as a
; managed AV: template, current string, result PV, and 176 raw state bytes.
; Raw bytes contain borrowed BUF IDs only; their three SVs stay owned by
; this AV. The value stack retains unconsumed arguments across the hook.
PW56_FRAME EQU 0xCDD0
PW56_BUFFER EQU 0xCDD4
PW56_VALUE EQU 0xCDD8
PW56_RESUME EQU 0xCDDC
PW56_KIND EQU 0xCDDD
pack56_warning:
    LD A,(PB32_KIND)
    CP 67
    JR Z,pack56_unsigned
    CP 99
    JR Z,pack56_signed
    XOR A
    RET
pack56_unsigned:
    LD C,0
    JR pack56_range
pack56_signed:
    LD A,(N39_R)
    RLCA
    SBC A,A
    LD C,A
pack56_range:
    LD HL,N39_R+1
    LD B,7
pack56_range_byte:
    LD A,(HL)
    CP C
    JR NZ,pack56_overflow
    INC HL
    DJNZ pack56_range_byte
    XOR A
    RET
pack56_overflow:
    LD A,32
    CALL warning41_enabled
    RET C
    OR A
    RET Z
    LD B,A
    LD A,(X56_FOLDING)
    OR A
    JR Z,pack56_runtime_warning
    LD A,MM_E_UNSUPPORTED
    SCF
    RET
pack56_runtime_warning:
    LD A,B
    DEC A
    LD (X32_DIAG_FATAL),A
    LD A,(PB32_KIND)
    LD (PW56_KIND),A
    CALL pack56_save
    RET C
    CALL io46_message_begin
    RET C
    LD HL,pack56_prefix
    CALL pack56_text
    LD A,(PW56_KIND)
    CALL exception32_emit_byte
    LD HL,pack56_suffix
    CALL pack56_text
    CALL diagnostic32_suffix_only
    RET C
    LD A,(EX32_CAPTURE)
    OR A
    CALL NZ,exception32_end_message
    RET C
    ; Source owners are transferred before any user hook is scheduled.
    CALL pack56_clear_builder
    RET C
    CALL hook32_start
    RET C
    OR A
    JR NZ,pack56_suspend
    CALL pack56_restore
    RET C
    LD A,(X32_DIAG_FATAL)
    OR A
    RET Z
    CALL exception32_uncaught_die
    RET C
    LD A,MM_E_DIE
    SCF
    RET
pack56_suspend:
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
    LD A,11
    LD (VC_ITEM+11),A
    LD HL,PW56_FRAME
    LD DE,VC_ITEM+20
    LD BC,4
    LDIR
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_write
    RET C
    LD HL,0
    LD (PW56_FRAME),HL
    LD (PW56_FRAME+2),HL
    LD A,1
    OR A
    RET
pack56_save:
    CALL av32_new
    RET C
    LD (PW56_FRAME),HL
    LD (PW56_FRAME+2),DE
    LD HL,X32_LEFT
    CALL pack56_save_owner
    RET C
    LD HL,X32_RIGHT
    CALL pack56_save_owner
    RET C
    LD HL,X32_EXTRA
    CALL pack56_save_owner
    RET C
    LD HL,176
    LD DE,0
    CALL buf_new
    RET C
    LD (PW56_BUFFER),HL
    LD (PW56_BUFFER+2),DE
    CALL pack56_buffer_view
    RET C
    EX DE,HL
    LD HL,PB32_MODE
    LD BC,24
    LDIR
    LD HL,BY32_LEFT
    LD BC,60
    LDIR
    LD HL,FM32_FORMAT
    LD BC,92
    LDIR
    LD HL,(PW56_BUFFER)
    LD DE,(PW56_BUFFER+2)
    CALL sv32_make_pv
    RET C
    LD (PW56_VALUE),HL
    LD (PW56_VALUE+2),DE
    CALL pack56_drop_buffer
    RET C
    LD HL,PW56_VALUE
    CALL pack56_save_owner
    RET C
    LD HL,PW56_VALUE
    JP sv32_clear_owner
pack56_save_owner:
    LD DE,ST32_VALUE
    LD BC,4
    LDIR
    LD HL,(PW56_FRAME)
    LD DE,(PW56_FRAME+2)
    JP stack32_push
; BUF 176 is not a short pooled BUF: its first 176 bytes fit in one page.
pack56_buffer_view:
    LD BC,0
    LD (BF_POS),BC
    LD (BF_POS+2),BC
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    XOR A
    RET
pack56_clear_builder:
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    RET C
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    RET C
    LD HL,X32_EXTRA
    JP sv32_clear_owner
pack56_restore:
    CALL pack56_clear_builder
    RET C
    LD A,0
    LD BC,X32_LEFT
    CALL pack56_restore_owner
    RET C
    LD A,1
    LD BC,X32_RIGHT
    CALL pack56_restore_owner
    RET C
    LD A,2
    LD BC,X32_EXTRA
    CALL pack56_restore_owner
    RET C
    LD A,3
    CALL pack56_get
    RET C
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    CALL named32_read_id
    CALL pack56_buffer_view
    RET C
    LD DE,PB32_MODE
    LD BC,24
    LDIR
    LD DE,BY32_LEFT
    LD BC,60
    LDIR
    LD DE,FM32_FORMAT
    LD BC,92
    LDIR
    LD HL,PW56_FRAME
    JP sv32_clear_owner
pack56_restore_owner:
    PUSH BC
    CALL pack56_get
    CALL NC,sv32_retain
    POP BC
    RET C
    PUSH DE
    PUSH HL
    LD H,B
    LD L,C
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    XOR A
    RET
pack56_get:
    LD L,A
    LD H,0
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    LD HL,(PW56_FRAME)
    LD DE,(PW56_FRAME+2)
    JP av32_get
pack56_restore_hook:
    LD A,(HK32_ROW+11)
    CP 11
    JR NZ,pack56_no_hook
    LD HL,HK32_ROW+20
    LD DE,PW56_FRAME
    LD BC,4
    LDIR
    LD A,(HK32_RETURNING)
    OR A
    JP Z,pack56_drop
    LD A,(HK32_RESUME_KIND)
    CP 1
    JP NZ,pack56_drop
pack56_no_hook:
    XOR A
    RET
pack56_hook_resume:
    LD HL,HK32_VALUE
    CALL sv32_clear_owner
    RET C
    ; The resumed CALL handler still performs its ordinary operand cleanup.
    ; Leave the builder in this owner until PACK itself runs again.
    LD HL,HK32_RESUME_OP
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    LD A,1
    LD (PW56_RESUME),A
    OR A
    RET
pack56_drop:
    XOR A
    LD (PW56_RESUME),A
    LD HL,PW56_FRAME
    CALL sv32_clear_owner
    RET C
    LD HL,PW56_VALUE
    CALL sv32_clear_owner
    RET C
pack56_drop_buffer:
    LD HL,(PW56_BUFFER)
    LD DE,(PW56_BUFFER+2)
    LD BC,0
    LD (PW56_BUFFER),BC
    LD (PW56_BUFFER+2),BC
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP buf_release
pack56_prefix:
    DB "Character in '",0
pack56_suffix:
    DB "' format wrapped in pack",0

pack56_text:
    LD A,(HL)
    OR A
    RET Z
    CALL exception32_emit_byte
    INC HL
    JR pack56_text
