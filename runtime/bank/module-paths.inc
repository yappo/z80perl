; These scratch slots live in the module control page (or the reserved C
; page during boot). All temporary owners are cleared before returning.
ML32_TEMP EQU 0xC200
ML32_TEMP2 EQU 0xC204
ML32_INC EQU 0xC208
ML32_SEARCH EQU 0xC20C
ML32_ORDINAL EQU 0xC210
ML32_PATH_ERROR EQU 0xC214
MM_E_MODULE_RELOAD EQU 41
module32_text:
    LD (S32_LOCAL_LENGTH),BC
    LD DE,S32_BYTES
    LDIR
    JP scalar32_local_pv
module32_inc_text:
    DB "%INC"
module32_path_text:
    DB "@INC"
module32_lib_text:
    DB "lib"
module32_slash_text:
    DB "/"
module32_path_clear:
    LD HL,ML32_TEMP
    CALL sv32_clear_owner
    RET C
    LD HL,ML32_TEMP2
    JP sv32_clear_owner
module32_path_failed:
    LD (ML32_PATH_ERROR),A
    CALL module32_path_clear
    LD A,(ML32_PATH_ERROR)
    SCF
    RET
; Create the ordinary global @INC and %INC before the first source.
module32_init_globals:
    CALL hv32_new
    RET C
    LD (ML32_TEMP2),HL
    LD (ML32_TEMP2+2),DE
    LD HL,module32_inc_text
    CALL module32_global_publish
    RET C
    CALL av32_new
    RET C
    LD (ML32_TEMP2),HL
    LD (ML32_TEMP2+2),DE
    LD HL,module32_lib_text
    LD BC,3
    CALL module32_text
    JP C,module32_path_failed
    LD (ML32_TEMP),HL
    LD (ML32_TEMP+2),DE
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,0
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),HL
    LD HL,(ML32_TEMP2)
    LD DE,(ML32_TEMP2+2)
    CALL av32_set
    JP C,module32_path_failed
    LD HL,ML32_TEMP
    CALL sv32_clear_owner
    RET C
    LD HL,module32_path_text
module32_global_publish:
    LD BC,4
module59_global_publish_key:
    CALL module32_text
    JP C,module32_path_failed
    LD (ML32_TEMP),HL
    LD (ML32_TEMP+2),DE
    CALL sv32_view
    JP C,module32_path_failed
    CALL sv32_payload_id
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD HL,ML32_TEMP2
    LD DE,H32_VALUE
    LD BC,4
    LDIR
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    CALL hv32_set
    JP C,module32_path_failed
    JP module32_path_clear
; HL points at a four-byte global key. Result is borrowed global value.
module32_global_get:
    LD BC,4
    CALL module32_text
    RET C
    LD (ML32_TEMP),HL
    LD (ML32_TEMP+2),DE
    CALL sv32_view
    JP C,module32_path_failed
    CALL sv32_payload_id
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    CALL hv32_get
    PUSH AF
    PUSH DE
    PUSH HL
    LD HL,ML32_TEMP
    CALL sv32_clear_owner
    POP HL
    POP DE
    POP AF
    RET
module32_inc_key:
    LD HL,(ML32_FRAME)
    LD DE,(ML32_FRAME+2)
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD HL,(ML32_INC)
    LD DE,(ML32_INC+2)
    XOR A
    RET
; A=1 means already loaded; A=0 means caller must locate the file.
module32_inc_check:
    LD HL,module32_inc_text
    CALL module32_global_get
    RET C
    LD (ML32_INC),HL
    LD (ML32_INC+2),DE
    CALL sv32_retain
    RET C
    LD (ML32_FRAME+24),HL
    LD (ML32_FRAME+26),DE
    CALL module32_frame_write
    RET C
    CALL module32_inc_key
    RET C
    CALL hv32_exists
    RET C
    OR A
    RET Z
    CALL module32_inc_key
    RET C
    CALL hv32_get
    RET C
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    OR A
    JR Z,module32_reload_error
    LD BC,1
    CALL sv32_make_iv
    RET C
    LD (ML32_RESULT),HL
    LD (ML32_RESULT+2),DE
    LD A,1
    OR A
    RET
module32_reload_error:
    LD A,MM_E_MODULE_RELOAD
    SCF
    RET
module32_inc_publish:
    ; Reserve failure state before publishing/loading, so an OOM can mark
    ; this key undef without allocating a new SV during stack unwinding.
    CALL sv32_new
    RET C
    LD (ML32_FRAME+20),HL
    LD (ML32_FRAME+22),DE
    CALL module32_frame_write
    RET C
    LD HL,ML32_FRAME+4
    LD DE,H32_VALUE
    LD BC,4
    LDIR
    CALL module32_inc_key
    RET C
    CALL hv32_set
    RET C
    LD A,1
    LD (ML32_FRAME+34),A
    JP module32_frame_write
; ML_ERROR selects false-result deletion or persistent undef on failure.
module32_inc_failed:
    LD A,(ML32_FRAME+34)
    OR A
    RET Z
    LD HL,ML32_FRAME+24
    LD DE,ML32_INC
    LD BC,4
    LDIR
    LD A,(ML32_ERROR)
    CP MM_E_MODULE_FALSE
    JR Z,module32_inc_remove
    LD HL,ML32_FRAME+20
    LD DE,H32_VALUE
    LD BC,4
    LDIR
    CALL module32_inc_key
    RET C
    JP hv32_set
module32_inc_remove:
    CALL module32_inc_key
    RET C
    CALL hv32_delete
    RET C
    JP sv32_release

; Exact source catalogue lookup with the path PV in frame+4.
module32_path_exists:
    LD HL,(ML32_FRAME+4)
    LD DE,(ML32_FRAME+6)
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD HL,(ML32_CATALOG)
    LD DE,(ML32_CATALOG+2)
    CALL hv32_exists
    RET C
    OR A
    RET NZ
    JP module48_exists
; A filename starting '/', './' or '../' bypasses @INC. Other names search
; each string directory in order. No path normalization or host lookup.
module32_find_path:
    LD HL,(ML32_FRAME)
    LD DE,(ML32_FRAME+2)
    CALL scalar32_capture
    RET C
    CALL scalar32_pv_range
    RET C
    LD HL,(S32_LENGTH)
    LD DE,(S32_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,module32_missing
    LD HL,(ML32_FRAME)
    LD DE,(ML32_FRAME+2)
    CALL namespace32_scan
    RET C
    CALL namespace32_head
    RET C
    LD A,(NS32_HEAD)
    CP 47
    JR Z,module32_find_direct
    CP 46
    JR NZ,module32_find_inc
    LD A,(NS32_HEAD+1)
    CP 47
    JR Z,module32_find_direct
    CP 46
    JR NZ,module32_find_inc
    LD A,(NS32_HEAD+2)
    CP 47
    JR NZ,module32_find_inc
module32_find_direct:
    LD HL,(ML32_FRAME)
    LD DE,(ML32_FRAME+2)
    CALL sv32_retain
    RET C
    LD (ML32_FRAME+4),HL
    LD (ML32_FRAME+6),DE
    CALL module32_frame_write
    RET C
    CALL module32_path_exists
    RET C
    OR A
    JP Z,module32_missing
    JP module32_frame_write
module32_find_inc:
    LD A,1
    LD (ML32_FRAME+35),A
    LD HL,module32_path_text
    CALL module32_global_get
    RET C
    LD (ML32_SEARCH),HL
    LD (ML32_SEARCH+2),DE
    LD HL,0
    LD (ML32_ORDINAL),HL
    LD (ML32_ORDINAL+2),HL
module32_find_next:
    LD HL,(ML32_SEARCH)
    LD DE,(ML32_SEARCH+2)
    CALL av32_length
    RET C
    LD BC,(ML32_ORDINAL)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(ML32_ORDINAL+2)
    SBC HL,BC
    LD A,H
    OR L
    OR D
    OR E
    JP Z,module32_missing
    LD HL,ML32_ORDINAL
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(ML32_SEARCH)
    LD DE,(ML32_SEARCH+2)
    CALL av32_get
    RET C
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_RV
    JP Z,module32_unsupported
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL scalar32_string
    RET C
    LD (ML32_TEMP2),HL
    LD (ML32_TEMP2+2),DE
    CALL scalar32_capture
    RET C
    CALL scalar32_pv_range
    RET C
    LD HL,(S32_LENGTH)
    LD DE,(S32_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,module32_find_add_slash
    LD BC,(S32_POSITION)
    ADD HL,BC
    EX DE,HL
    LD BC,(S32_POSITION+2)
    ADC HL,BC
    EX DE,HL
    LD A,H
    OR L
    DEC HL
    JR NZ,module32_find_last_low
    DEC DE
module32_find_last_low:
    LD (BF_POS),HL
    LD (BF_POS+2),DE
    LD HL,(S32_BUFFER)
    LD DE,(S32_BUFFER+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    LD A,(HL)
    CP 47
    JP Z,module32_find_existing_slash
module32_find_add_slash:
    LD HL,module32_slash_text
    LD BC,1
    CALL module32_text
    JP C,module32_path_failed
    LD (ML32_TEMP),HL
    LD (ML32_TEMP+2),DE
    LD (P32_OTHER),HL
    LD (P32_OTHER+2),DE
    LD HL,(ML32_TEMP2)
    LD DE,(ML32_TEMP2+2)
    CALL pv32_concat
    JP C,module32_path_failed
    LD (ML32_FRAME+4),HL
    LD (ML32_FRAME+6),DE
    CALL module32_frame_write
    RET C
    CALL module32_path_clear
    RET C
module32_find_join_name:
    LD HL,ML32_FRAME
    LD DE,P32_OTHER
    LD BC,4
    LDIR
    LD HL,(ML32_FRAME+4)
    LD DE,(ML32_FRAME+6)
    CALL pv32_concat
    RET C
    LD (ML32_TEMP2),HL
    LD (ML32_TEMP2+2),DE
    LD HL,ML32_FRAME+4
    CALL sv32_clear_owner
    RET C
    LD HL,ML32_TEMP2
    LD DE,ML32_FRAME+4
    LD BC,4
    LDIR
    LD HL,0
    LD (ML32_TEMP2),HL
    LD (ML32_TEMP2+2),HL
    CALL module32_frame_write
    RET C
    CALL module32_path_exists
    RET C
    OR A
    JP NZ,module32_frame_write
    LD HL,ML32_FRAME+4
    CALL sv32_clear_owner
    RET C
    CALL module32_frame_write
    RET C
    LD HL,(ML32_ORDINAL)
    INC HL
    LD (ML32_ORDINAL),HL
    LD A,H
    OR L
    JR NZ,module32_find_next
    LD HL,(ML32_ORDINAL+2)
    INC HL
    LD (ML32_ORDINAL+2),HL
    JP module32_find_next

module32_find_existing_slash:
    LD HL,ML32_TEMP2
    LD DE,ML32_FRAME+4
    LD BC,4
    LDIR
    LD HL,0
    LD (ML32_TEMP2),HL
    LD (ML32_TEMP2+2),HL
    CALL module32_frame_write
    RET C
    JP module32_find_join_name

; Perl pp_ctl.c removes an initial ./ (including repeated slashes) from
; tryname after opening an @INC candidate, but not an explicit require path.
; Keep the exact catalogue/disk name until module32_open has loaded it. Then
; publish the display name in both the unit and %INC before compiling source.
module59_loaded_name:
    LD A,(ML32_FRAME+35)
    OR A
    RET Z
    LD HL,(ML32_FRAME+4)
    LD DE,(ML32_FRAME+6)
    CALL namespace32_scan
    RET C
    CALL namespace32_head
    RET C
    LD A,(NS32_HEAD)
    CP 46
    JP NZ,module59_name_unchanged
    LD A,(NS32_HEAD+1)
    CP 47
    JP NZ,module59_name_unchanged
    LD HL,2
    LD (P32_OFFSET),HL
    LD HL,0
    LD (P32_OFFSET+2),HL
module59_name_slash:
    LD HL,(NS32_RANGE+8)
    LD BC,(P32_OFFSET)
    OR A
    SBC HL,BC
    LD (P32_COUNT),HL
    LD HL,(NS32_RANGE+10)
    LD BC,(P32_OFFSET+2)
    SBC HL,BC
    LD (P32_COUNT+2),HL
    LD DE,(P32_COUNT)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,module59_name_slice
    LD HL,P32_OFFSET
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
    LD HL,0xD000
    ADD HL,DE
    LD A,(HL)
    CP 47
    JR NZ,module59_name_slice
    LD HL,(P32_OFFSET)
    INC HL
    LD (P32_OFFSET),HL
    LD A,H
    OR L
    JR NZ,module59_name_slash
    LD HL,(P32_OFFSET+2)
    INC HL
    LD (P32_OFFSET+2),HL
    JR module59_name_slash
module59_name_slice:
    LD HL,(ML32_FRAME+4)
    LD DE,(ML32_FRAME+6)
    CALL pv32_slice
    RET C
    LD (ML32_TEMP),HL
    LD (ML32_TEMP+2),DE
    CALL scalar32_key
    RET C
    LD (ML32_TEMP2),HL
    LD (ML32_TEMP2+2),DE
    LD HL,ML32_TEMP
    CALL sv32_clear_owner
    RET C
    LD HL,ML32_FRAME+4
    CALL sv32_clear_owner
    RET C
    LD HL,ML32_TEMP2
    LD DE,ML32_FRAME+4
    LD BC,4
    LDIR
    LD HL,0
    LD (ML32_TEMP2),HL
    LD (ML32_TEMP2+2),HL
    CALL module32_frame_write
    RET C
    LD HL,(ML32_FRAME+4)
    LD DE,(ML32_FRAME+6)
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    PUSH DE
    PUSH HL
    CALL buf_retain
    POP HL
    POP DE
    RET C
    LD (ML32_NAME),HL
    LD (ML32_NAME+2),DE
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    CALL unit32_view
    RET C
    LD DE,28
    ADD HL,DE
    PUSH HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    PUSH BC
    PUSH DE
    LD HL,ML32_NAME
    POP BC
    POP IX
    POP DE
    PUSH IX
    PUSH BC
    LD BC,4
    LDIR
    LD HL,0
    LD (ML32_NAME),HL
    LD (ML32_NAME+2),HL
    POP HL
    POP DE
    CALL unit32_release_buffer
    RET C
    LD HL,ML32_FRAME+24
    LD DE,ML32_INC
    LD BC,4
    LDIR
    LD HL,ML32_FRAME+4
    LD DE,H32_VALUE
    LD BC,4
    LDIR
    CALL module32_inc_key
    RET C
    JP hv32_set

module59_name_unchanged:
    XOR A
    RET
