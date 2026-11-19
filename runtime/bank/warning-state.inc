; Lexical warnings are immutable PV snapshots, owned by the compiler, scope
; rows and locations. A zero ID means pWARN_STD; a zero-filled PV means NONE.
; Magical reads return a scalar copy, never the compiler's owned scalar.
V32_WARNING EQU 20
CC41_WARNING EQU 0xC5E8
CC41_WARNING_OLD EQU 0xC5EC
W41_RUNTIME EQU 0xEFB8
W41_GLOBAL EQU 0xEFBC
W41_NEW EQU 0xEFC0
W41_INPUT EQU 0xEFC4
W41_EVAL EQU 0xEFC8
W41_KIND EQU 0xEFCC
CR41_WARNING EQU 0xCC88

; A=1: ${^WARNING_BITS}; A=2: $^W; A=0: ordinary global.
warning41_key:
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_length
    RET C
    LD A,D
    OR E
    OR H
    JP NZ,hints40_not_key
    LD A,L
    CP 2
    JR Z,warning41_short_key
    CP 13
    JP NZ,hints40_not_key
    LD C,1
    JR warning41_key_prefix
warning41_short_key:
    LD C,2
warning41_key_prefix:
    PUSH BC
    LD HL,0
    LD (RG36_POS),HL
    LD (RG36_POS+2),HL
    CALL regex36_key_byte
    CP 36
    JR NZ,warning41_key_no
    CALL regex36_key_byte
    CP 23
    JR NZ,warning41_key_no
    POP BC
    LD A,C
    CP 2
    RET Z
    LD HL,warning41_key_tail
    LD B,11
warning41_key_loop:
    PUSH BC
    PUSH HL
    CALL regex36_key_byte
    POP HL
    POP BC
    CP (HL)
    JP NZ,hints40_not_key
    INC HL
    DJNZ warning41_key_loop
    LD A,1
    OR A
    RET
warning41_key_no:
    POP BC
    JP hints40_not_key
warning41_key_tail:
    DB "ARNING_BITS"
warning41_new:
    PUSH AF
    CALL sv32_new
    POP BC
    RET C
    PUSH DE
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_WARNING
    LD DE,8
    ADD HL,DE
    LD (HL),B
    POP HL
    POP DE
    XOR A
    RET
warning41_resolve:
    LD A,(L32_MODE)
    OR A
    JR Z,warning41_read
    LD HL,(L32_CURRENT)
    LD DE,(L32_CURRENT+2)
    XOR A
    RET
warning41_read:
    LD HL,L32_CURRENT
    LD DE,PS37_ALIAS
    LD BC,4
    LDIR
    LD HL,(L32_CURRENT)
    LD DE,(L32_CURRENT+2)
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD A,(HL)
    CP 2
    JR Z,warning41_global_read
    CALL exec32_mapping
    PUSH HL
    CALL warning41_owner
    JP C,hints40_mapping_error
    CALL named32_read_id
    POP BC
    PUSH DE
    PUSH HL
    LD H,B
    LD L,C
    CALL exec32_map
    POP HL
    POP DE
    CALL warning41_copy
    RET C
    JP pos37_read_cache
warning41_global_read:
    LD A,(W41_GLOBAL)
    LD C,A
    LD B,0
    CALL sv32_make_iv
    RET C
    JP pos37_read_cache
; Map the active compiler and return the address of its owned mask.
warning41_owner:
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    LD A,H
    OR L
    OR D
    OR E
    LD HL,W41_RUNTIME
    RET Z
    LD HL,(M32_COMPILER)
    CALL compile32_view
    RET C
    LD HL,CC41_WARNING
    XOR A
    RET
warning41_copy:
    LD A,H
    OR L
    OR D
    OR E
    JP Z,sv32_new
    JP sv32_clone
warning41_write:
    LD HL,(V32_DEST_ID)
    LD DE,(V32_DEST_ID+2)
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD A,(HL)
    CP 2
    JR Z,warning41_global_write
    LD HL,(V32_SOURCE_ID)
    LD DE,(V32_SOURCE_ID+2)
    CALL warning41_normalize
    RET C
    LD (W41_NEW),HL
    LD (W41_NEW+2),DE
    CALL exec32_mapping
    PUSH HL
    CALL warning41_owner
    JR C,warning41_write_failed
    PUSH HL
    CALL sv32_clear_owner
    POP DE
    JR C,warning41_write_failed
    LD HL,W41_NEW
    LD BC,4
    LDIR
    LD HL,0
    LD (W41_NEW),HL
    LD (W41_NEW+2),HL
    POP HL
    CALL exec32_map
    JR warning41_write_done
warning41_write_failed:
    CALL hints40_mapping_error
    PUSH AF
    LD HL,W41_NEW
    CALL sv32_clear_owner
    POP AF
    RET
warning41_global_write:
    LD HL,(V32_SOURCE_ID)
    LD DE,(V32_SOURCE_ID+2)
    CALL scalar32_truth
    RET C
    LD (W41_GLOBAL),A
warning41_write_done:
    LD HL,(V32_DEST_ID)
    LD DE,(V32_DEST_ID+2)
    XOR A
    RET
; mg.c only treats a PV as a bitfield. Numeric values and undef reset STD.
; util.c pads short masks with zeros to WARNsize (21 bytes in Perl 5.44).
warning41_normalize:
    XOR A
    CALL alias32_resolve
    RET C
    LD (W41_INPUT),HL
    LD (W41_INPUT+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_PV
    JR Z,warning41_normalize_pv
    LD HL,0
    LD DE,0
    XOR A
    RET
warning41_normalize_pv:
    LD DE,16
    ADD HL,DE
    CALL named32_read_id
    LD A,D
    OR E
    OR H
    JR NZ,warning41_normalize_long
    LD A,L
    CP 21
    JR Z,warning41_normalize_clone
    JR NC,warning41_normalize_long
    LD B,A
    LD A,21
    SUB B
    LD L,A
    LD H,0
    LD (S32_LOCAL_LENGTH),HL
    LD HL,S32_BYTES
    LD B,21
    XOR A
warning41_zero_pad:
    LD (HL),A
    INC HL
    DJNZ warning41_zero_pad
    CALL scalar32_local_pv
    RET C
    LD (W41_NEW),HL
    LD (W41_NEW+2),DE
    LD (P32_OTHER),HL
    LD (P32_OTHER+2),DE
    LD HL,(W41_INPUT)
    LD DE,(W41_INPUT+2)
    CALL pv32_concat
    PUSH AF
    PUSH DE
    PUSH HL
    LD HL,W41_NEW
    CALL sv32_clear_owner
    POP HL
    POP DE
    POP AF
    RET
warning41_normalize_clone:
    LD HL,(W41_INPUT)
    LD DE,(W41_INPUT+2)
    JP sv32_clone

warning41_init:
    PUSH HL
    LD HL,W41_RUNTIME
    LD DE,W41_RUNTIME+1
    LD BC,20
    LD (HL),0
    LDIR
    POP HL
    RET
warning41_scope_enter:
    LD HL,(CC41_WARNING)
    LD DE,(CC41_WARNING+2)
    CALL sv32_retain
    RET C
    LD (CC41_WARNING_OLD),HL
    LD (CC41_WARNING_OLD+2),DE
    CALL hints40_scope_enter
    RET NC
    PUSH AF
    LD HL,CC41_WARNING_OLD
    CALL sv32_clear_owner
    POP AF
    RET
warning41_scope_row:
    LD HL,CC41_WARNING_OLD
    LD DE,VC_ITEM+28
    LD BC,4
    LDIR
    RET
warning41_scope_rollback:
    PUSH AF
    LD HL,CC41_WARNING_OLD
    CALL sv32_clear_owner
    POP AF
    JP hints40_scope_rollback
warning41_scope_published:
    LD HL,0
    LD (CC41_WARNING_OLD),HL
    LD (CC41_WARNING_OLD+2),HL
    JP hints40_scope_published
warning41_scope_leave:
    LD HL,(VC_ITEM+28)
    LD DE,(VC_ITEM+30)
    PUSH DE
    PUSH HL
    LD HL,CC41_WARNING
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (CC41_WARNING),HL
    LD (CC41_WARNING+2),DE
    JP hints40_scope_leave
warning41_location:
    LD HL,(CC32_NODE+20)
    LD DE,(CC32_NODE+22)
    CALL location32_view
    RET C
    LD DE,20
    ADD HL,DE
    LD DE,CC41_WARNING
    LD B,4
warning41_location_compare:
    LD A,(DE)
    CP (HL)
    JR NZ,warning41_location_replace
    INC HL
    INC DE
    DJNZ warning41_location_compare
    XOR A
    RET
warning41_location_replace:
    LD HL,(CC41_WARNING)
    LD DE,(CC41_WARNING+2)
    CALL sv32_retain
    RET C
    LD HL,(CC32_NODE+20)
    LD DE,(CC32_NODE+22)
    CALL location32_view
    RET C
    LD DE,20
    ADD HL,DE
    CALL sv32_clear_owner
    RET C
    LD HL,(CC32_NODE+20)
    LD DE,(CC32_NODE+22)
    CALL location32_view
    RET C
    LD DE,20
    ADD HL,DE
    EX DE,HL
    LD HL,CC41_WARNING
    LD BC,4
    LDIR
    XOR A
    RET
warning41_drop_location:
    PUSH DE
    PUSH HL
    CALL location32_view
    JR C,warning41_drop_return
    LD DE,20
    ADD HL,DE
    CALL sv32_clear_owner
warning41_drop_return:
    POP HL
    POP DE
    RET C
    CALL code42_drop_location
    RET C
    JP hints40_drop_location

; local rows +24 own the previous mask for kind 129; kind 130 stores $^W.
LC41_SAVED EQU 0xC72C
warning41_local_scalar:
    LD HL,(LC32_OLD)
    LD DE,(LC32_OLD+2)
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_RS
    JP Z,io47_rs_local
    CP V32_GLOBAL_PHASE
    JP Z,phase59_local
    CP V32_STATUS
    JP Z,status59_local
    CP V32_FLUSH
    JP Z,io58_flush_local
    CP V32_LINE
    JP Z,io47_line_local
    CP V32_ERRSTATE
    JP Z,errno42_local_scalar
    CP V32_WARNING
    JP NZ,hints40_local_scalar
    LD DE,8
    ADD HL,DE
    LD A,(HL)
    ADD A,128
    LD (LC32_KIND),A
    CP 130
    JR Z,warning41_local_global
    CALL exec32_mapping
    PUSH HL
    CALL warning41_owner
    JP C,hints40_mapping_error
    CALL named32_read_id
    CALL sv32_retain
    JP C,hints40_mapping_error
    POP BC
    PUSH DE
    PUSH HL
    LD H,B
    LD L,C
    CALL exec32_map
    POP HL
    POP DE
    LD (LC41_SAVED),HL
    LD (LC41_SAVED+2),DE
    LD (LC40_HINTS),HL
    LD (LC40_HINTS+2),DE
    XOR A
    RET
warning41_local_global:
    LD A,(W41_GLOBAL)
    LD L,A
    LD H,0
    LD (LC40_HINTS),HL
    LD HL,0
    LD (LC40_HINTS+2),HL
    XOR A
    RET
warning41_local_new:
    SUB 128
    JP warning41_new
warning41_local_zero:
    LD HL,0
    LD (LC41_SAVED),HL
    LD (LC41_SAVED+2),HL
    LD A,(LC32_KIND)
    CP 135
    JP Z,status59_init
    CP 134
    JP Z,io58_flush_zero
    CP 131
    JP Z,errno42_init
    CP 129
    JR Z,warning41_local_zero_mask
    CP 130
    JP NZ,hints40_local_zero
    XOR A
    LD (W41_GLOBAL),A
    RET
warning41_local_zero_mask:
    CALL exec32_mapping
    PUSH HL
    CALL warning41_owner
    JP C,hints40_mapping_error
    CALL sv32_clear_owner
    JP C,hints40_mapping_error
    POP HL
    JP exec32_map
warning41_local_restore:
    LD A,(VC_ITEM+20)
    CP 135
    JP Z,status59_restore
    CP 134
    JP Z,io58_flush_restore
    CP 132
    JP Z,io47_line_restore
    CP 131
    JP Z,errno42_local_restore
    CP 129
    JR Z,warning41_local_restore_mask
    CP 130
    JP NZ,hints40_local_restore
    LD A,(VC_ITEM+24)
    LD (W41_GLOBAL),A
    XOR A
    RET
warning41_local_restore_mask:
    CALL exec32_mapping
    PUSH HL
    CALL warning41_owner
    JP C,hints40_mapping_error
    PUSH HL
    CALL sv32_clear_owner
    POP DE
    JP C,hints40_mapping_error
    LD HL,VC_ITEM+24
    LD BC,4
    LDIR
    POP HL
    JP exec32_map

; mg.c canonicalizes all-zero and all-0x55 bitfields, including long masks.
; Other extended masks keep their full length for user-defined categories.
warning41_normalize_long:
    LD HL,(W41_INPUT)
    LD DE,(W41_INPUT+2)
    CALL scalar32_capture
    RET C
    CALL scalar32_pv_range
    RET C
    CALL warning41_mask_byte
    RET C
    OR A
    JR Z,warning41_mask_uniform
    CP 0x55
    JP NZ,warning41_normalize_clone
warning41_mask_uniform:
    LD (WC41_BYTE),A
warning41_mask_scan:
    LD HL,(S32_LENGTH)
    LD DE,(S32_LENGTH+2)
    LD A,H
    OR L
    JR NZ,warning41_mask_decrement
    DEC DE
warning41_mask_decrement:
    DEC HL
    LD (S32_LENGTH),HL
    LD (S32_LENGTH+2),DE
    LD A,H
    OR L
    OR D
    OR E
    JR Z,warning41_mask_canonical
    LD HL,S32_POSITION
    CALL run32_inc_cell
    CALL warning41_mask_byte
    RET C
    LD B,A
    LD A,(WC41_BYTE)
    CP B
    JP NZ,warning41_normalize_clone
    JR warning41_mask_scan
warning41_mask_canonical:
    LD HL,S32_BYTES
    LD B,21
    LD A,(WC41_BYTE)
warning41_mask_fill:
    LD (HL),A
    INC HL
    DJNZ warning41_mask_fill
    LD HL,21
    LD (S32_LOCAL_LENGTH),HL
    JP scalar32_local_pv
warning41_mask_byte:
    LD HL,S32_POSITION
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(S32_BUFFER)
    LD DE,(S32_BUFFER+2)
    CALL buf_page
    RET C
    CALL byte32_map
    LD A,(HL)
    OR A
    RET

; op.c enables lexical warnings for use v5.35 and newer.
warning41_version:
    LD A,B
    CP 5
    JR C,warning41_version_none
    LD A,C
    CP 35
    JR C,warning41_version_none
    PUSH BC
    LD HL,S32_BYTES
    LD B,21
    LD A,0x55
warning41_version_fill:
    LD (HL),A
    INC HL
    DJNZ warning41_version_fill
    LD HL,21
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    POP BC
    RET C
    PUSH BC
    PUSH DE
    PUSH HL
    LD HL,CC41_WARNING
    CALL sv32_clear_owner
    POP HL
    POP DE
    LD (CC41_WARNING),HL
    LD (CC41_WARNING+2),DE
    POP BC
    XOR A
    RET
warning41_version_none:
    XOR A
    RET
