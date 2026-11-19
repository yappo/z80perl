; The AV owns the selected output GV. Last-input identities are weak,
; matching PL_last_in_gv: observing $. must not prolong a lexical handle.
I47_ROOT EQU 0xEFF4
I49_LAST_IO EQU 0xEFF8
I49_LAST_GV EQU 0xEFFC
I47_BOOT_KIND EQU 0xCF74
I47_BOOT_GV EQU 0xCF78
I47_BOOT_IO EQU 0xCF7C
io47_initialize:
    LD HL,0
    LD (I47_ROOT),HL
    LD (I47_ROOT+2),HL
    LD (I49_LAST_IO),HL
    LD (I49_LAST_IO+2),HL
    LD (I49_LAST_GV),HL
    LD (I49_LAST_GV+2),HL
    CALL av32_new
    RET C
    LD (I47_ROOT),HL
    LD (I47_ROOT+2),DE
    LD A,1
    LD (I47_BOOT_KIND),A
    LD HL,io47_stdin_key
    LD BC,6
    CALL io47_install
    RET C
    LD A,2
    LD (I47_BOOT_KIND),A
    LD HL,io47_stdout_key
    LD BC,7
    CALL io47_install
    RET C
    LD HL,(I47_BOOT_GV)
    LD DE,(I47_BOOT_GV+2)
    LD A,0
    CALL io47_root_set
    RET C
    LD A,3
    LD (I47_BOOT_KIND),A
    LD HL,io47_stderr_key
    LD BC,7
    CALL io47_install
    RET C
    ; Perl_error_log falls back to the original stream when a localized
    ; *STDERR has no output handle. Preserve its layer and closed state.
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    LD A,I60_ORIGINAL_STDERR
    CALL io47_root_set
    RET C
    JP io48_install_argv
io47_install:
    CALL io47_global
    RET C
    LD (I47_BOOT_GV),HL
    LD (I47_BOOT_GV+2),DE
    CALL io46_new
    RET C
    LD (I47_BOOT_IO),HL
    LD (I47_BOOT_IO+2),DE
    LD (I46_IO),HL
    LD (I46_IO+2),DE
    CALL sv32_view
    INC HL
    INC HL
    LD A,(I47_BOOT_KIND)
    LD (HL),A
    CALL io46_file_class
    JR C,io47_install_failed
    CALL io47_pointer
    JR C,io47_install_failed
    PUSH HL
    LD DE,8
    ADD HL,DE
    LD A,(I47_BOOT_KIND)
    LD (HL),2
    OR A
    JR NZ,io48_install_active
    LD (HL),0
io48_install_active:
    CP 1
    JR NZ,io47_install_output
    LD (HL),1
io47_install_output:
    POP HL
    LD DE,32
    ADD HL,DE
    LD (HL),A
    LD HL,(I47_BOOT_GV)
    LD DE,(I47_BOOT_GV+2)
    CALL sv32_view
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    PUSH DE
    PUSH HL
    CALL io46_slot_index
    LD HL,I47_BOOT_IO
    LD DE,A32_VALUE
    LD BC,4
    LDIR
    POP HL
    POP DE
    CALL av32_set
io47_install_failed:
    PUSH AF
    LD HL,I47_BOOT_IO
    CALL sv32_clear_owner
    POP AF
    RET
io47_stdin_key:
    DB "*STDIN"
io47_stdout_key:
    DB "*STDOUT"
io47_stderr_key:
    DB "*STDERR"
I60_ORIGINAL_STDERR EQU 2
io60_stderr:
    ; Standalone OP execution can precede installation of the standard IOs.
    LD HL,(I47_ROOT)
    LD DE,(I47_ROOT+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,io47_stderr_key
    LD BC,7
    CALL io47_global
    RET C
    XOR A
    CALL io46_handle
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    LD A,I60_ORIGINAL_STDERR
    CALL io47_root_get
    RET C
    JP io46_handle_result
; Global key bytes HL/BC -> borrowed slot, ensuring it exists. All literal
; copying stays in this ROM group. Temporary PV is owned on CPU stack.
io47_global:
    LD (S32_LOCAL_LENGTH),BC
    LD DE,S32_BYTES
    LDIR
    CALL scalar32_local_pv
    RET C
    PUSH DE
    PUSH HL
    CALL sv32_view
    CALL sv32_payload_id
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    CALL hv32_ensure
    LD (I47_GLOBAL_RESULT),HL
    LD (I47_GLOBAL_RESULT+2),DE
    POP HL
    POP DE
    PUSH AF
    CALL sv32_release
    POP AF
    LD HL,(I47_GLOBAL_RESULT)
    LD DE,(I47_GLOBAL_RESULT+2)
    RET
; A=index, DE:HL=borrowed SV. AV retains its own reference.
io47_root_set:
    CP 1
    JP Z,io49_last_set
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD L,A
    LD H,0
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    LD HL,(I47_ROOT)
    LD DE,(I47_ROOT+2)
    JP av32_set
io47_root_get:
    CP 1
    JP Z,io49_last_get
    LD L,A
    LD H,0
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    LD HL,(I47_ROOT)
    LD DE,(I47_ROOT+2)
    JP av32_get
io49_last_set:
    LD (I49_LAST_IO),HL
    LD (I49_LAST_IO+2),DE
    LD HL,I46_GLOB
    LD DE,I49_LAST_GV
    LD BC,4
    LDIR
    XOR A
    RET
io49_last_get:
    LD HL,(I49_LAST_GV)
    LD DE,(I49_LAST_GV+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,io49_last_direct
    CALL sv32_view
    JR C,io49_last_absent
    LD A,(HL)
    CP V32_GV
    JR NZ,io49_last_absent
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    CALL io46_slot_index
    JP av32_get
io49_last_direct:
    LD HL,(I49_LAST_IO)
    LD DE,(I49_LAST_IO+2)
    PUSH DE
    PUSH HL
    CALL sv32_view
    JR C,io49_last_invalid
    LD A,(HL)
    CP V32_IO
    JR NZ,io49_last_invalid
    POP HL
    POP DE
    XOR A
    RET
io49_last_invalid:
    POP HL
    POP DE
io49_last_absent:
    LD HL,0
    LD DE,0
    XOR A
    RET
io47_bad_descriptor:
    LD A,9
    SCF
    RET

I47_GLOBAL_RESULT EQU 0xCF80

run47_select:
    CALL io46_begin
    RET C
    XOR A
    CALL io47_root_get
    RET C
    CALL sv32_retain
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD A,(X32_OP+16)
    OR A
    JR Z,io47_select_return
    XOR A
    CALL run32_string_arg
    RET C
    LD A,1
    CALL io46_handle
    RET C
    LD HL,(I46_GLOB)
    LD DE,(I46_GLOB+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,io46_arguments
    XOR A
    CALL io47_root_set
    RET C
io47_select_return:
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    CALL sv32_view
    INC HL
    BIT 0,(HL)
    JR Z,io47_select_name
    LD HL,(X32_EXTRA)
    LD DE,(X32_EXTRA+2)
    CALL sv32_make_rv
    RET C
    JP run32_string_return
io47_select_name:
    DEC HL
    CALL sv32_payload_id
    CALL sv32_make_pv
    RET C
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD DE,12
    ADD HL,DE
    LD (HL),1
    LD DE,4
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    DEC HL
    JR NZ,io47_select_length
    DEC DE
io47_select_length:
    LD (I47_GLOBAL_RESULT),HL
    LD (I47_GLOBAL_RESULT+2),DE
    LD HL,0
    ADD HL,SP
    CALL named32_read_id
    CALL sv32_view
    LD DE,16
    ADD HL,DE
    EX DE,HL
    LD HL,I47_GLOBAL_RESULT
    LD BC,4
    LDIR
    POP HL
    POP DE
    JP run32_string_return

io47_special_key:
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_length
    RET C
    LD A,D
    OR E
    OR H
    JR NZ,io47_not_special
    LD A,L
    CP 2
    JR NZ,io47_not_special
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_page
    RET C
    CALL byte32_map
    LD A,(HL)
    CP 36
    JR NZ,io47_not_special
    INC HL
    LD A,(HL)
    CP 63
    JR Z,status59_key
    CP 124
    JR Z,io58_flush_key
    CP 46
    JR Z,io47_line_key
    CP 47
    JR NZ,io47_not_special
    LD A,1
    OR A
    RET
status59_key:
    LD A,4
    OR A
    RET
io58_flush_key:
    LD A,3
    OR A
    RET
io47_line_key:
    LD A,2
    OR A
    RET
io47_not_special:
    XOR A
    RET
io47_special_new:
    CP 4
    JP Z,status59_new
    CP 3
    JP Z,io58_flush_new
    CP 2
    JP Z,io47_line_new
    JP io47_rs_default

V32_LINE EQU 25
io47_line_new:
    CALL sv32_new
    RET C
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_LINE
    POP HL
    XOR A
    RET
io47_line_resolve:
    LD A,(L32_MODE)
    OR A
    JR Z,io47_line_read
    LD HL,(L32_CURRENT)
    LD DE,(L32_CURRENT+2)
    XOR A
    RET
io47_line_read:
    LD HL,L32_CURRENT
    LD DE,PS37_ALIAS
    LD BC,4
    LDIR
    LD A,1
    CALL io47_root_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,io47_line_io
    LD HL,I49_LAST_IO
    LD B,8
    XOR A
io49_line_was_bound:
    OR (HL)
    INC HL
    DJNZ io49_line_was_bound
    JR Z,io49_line_unbound_value
    ; The observed GV was freed; its cached line value is no longer $. .
    LD HL,0
    LD DE,0
    XOR A
    JP alias32_resolve_next
io49_line_unbound_value:
    LD HL,(PS37_ALIAS)
    LD DE,(PS37_ALIAS+2)
    CALL sv32_view
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    JP alias32_resolve_next
io47_line_io:
    CALL sv32_view
    CALL sv32_payload_id
    LD (IO46_BUF),HL
    LD (IO46_BUF+2),DE
    CALL io46_state_pointer
    RET C
    LD DE,44
    ADD HL,DE
    LD DE,N39_R
    LD BC,8
    LDIR
    XOR A
    LD (N39_R+8),A
    CALL n39_make
    RET C
    JP pos37_read_cache
io47_line_write:
    LD HL,(V32_SOURCE_ID)
    LD DE,(V32_SOURCE_ID+2)
    CALL n39_load
    RET C
    CALL n39_truncate
    RET C
    LD A,1
    CALL io47_root_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,io47_line_write_unbound
    CALL sv32_view
    CALL sv32_payload_id
    LD (IO46_BUF),HL
    LD (IO46_BUF+2),DE
    CALL io46_state_pointer
    RET C
    LD DE,44
    ADD HL,DE
    EX DE,HL
    LD HL,N39_R
    LD BC,8
    LDIR
    XOR A
    RET
io47_line_write_unbound:
    LD HL,0
    LD (I49_LAST_IO),HL
    LD (I49_LAST_IO+2),HL
    LD (I49_LAST_GV),HL
    LD (I49_LAST_GV+2),HL
    LD HL,V32_DEST_ID
    LD DE,PS37_ALIAS
    LD BC,4
    LDIR
    CALL n39_make
    RET C
    JP pos37_read_cache
io47_line_local:
    LD A,132
    LD (LC32_KIND),A
    ; Save weak IDs as an ordinary numeric value, owning no handle.
    LD HL,I49_LAST_IO
    LD DE,N39_R
    LD BC,8
    LDIR
    LD A,1
    LD (N39_R+8),A
    CALL n39_make
    RET C
    LD (LC41_SAVED),HL
    LD (LC41_SAVED+2),DE
    LD (LC40_HINTS),HL
    LD (LC40_HINTS+2),DE
    XOR A
    RET
io47_line_restore:
    LD HL,(VC_ITEM+24)
    LD DE,(VC_ITEM+26)
    LD (LC41_SAVED),HL
    LD (LC41_SAVED+2),DE
    CALL n39_load
    RET C
    LD HL,N39_R
    LD DE,I49_LAST_IO
    LD BC,8
    LDIR
    ; av32_set reuses VC_ITEM. The caller still needs the saved local row
    ; to restore the symbol and transfer its owners out of the save stack.
    LD HL,LC32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_LOCALS)
    LD DE,(X32_LOCALS+2)
    JP vec_read

io47_touch:
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    LD A,1
    JP io47_root_set

io47_stream_eof:
    CALL io47_pointer
    RET C
    PUSH HL
    LD DE,8
    ADD HL,DE
    LD A,(HL)
    POP HL
    OR A
    JR NZ,io48_eof_open
    LD HL,1
    LD A,1
    OR A
    RET
io48_eof_open:
    LD DE,32
    ADD HL,DE
    LD A,(HL)
    OR A
    RET Z
    CP 4
    JR NZ,io48_eof_standard
    XOR A
    RET
io48_eof_standard:
    CP 5
    JP Z,io48_forward_eof
    CP 1
    LD HL,1
    LD A,1
    RET NZ
    CALL io47_pointer
    LD DE,40
    ADD HL,DE
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    OR A
    SBC HL,BC
    LD A,H
    OR L
    LD HL,0
    JR NZ,io47_stdin_not_eof
    IN A,(0xE3)
    AND 1
    JR NZ,io47_stdin_not_eof
    INC HL
io47_stdin_not_eof:
    LD A,1
    OR A
    RET

io47_output_global:
    LD (S32_BYTES+1),A
    LD A,36
    LD (S32_BYTES),A
    LD HL,S32_BYTES
    LD BC,2
    JP io47_global

; close defaults to select(), whereas tell/bare eof use the last IO.
io47_default_handle:
    LD A,(X32_OP)
    CP 151
    JP Z,io48_default_argv
    CP 144
    JR NZ,io47_default_last
    XOR A
    CALL io47_root_get
    RET C
    XOR A
    CALL io46_handle
    RET C
    JR io47_default_present
io47_default_last:
    LD HL,0
    LD (I46_GLOB),HL
    LD (I46_GLOB+2),HL
    LD (I46_UNDEF),HL
    LD A,1
    CALL io47_root_get
    RET C
    LD (I46_IO),HL
    LD (I46_IO+2),DE
    PUSH DE
    PUSH HL
    LD HL,I49_LAST_GV
    LD DE,I46_GLOB
    LD BC,4
    LDIR
    POP HL
    POP DE
io47_default_present:
    LD A,H
    OR L
    OR D
    OR E
    RET
