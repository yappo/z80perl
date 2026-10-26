; Like Perl's arylen magic: the AV owns one cached scalar, whose AV link is
; weak. References keep that scalar alive, not the array. AV destruction
; clears the weak link before releasing elements. +20 owns the read cache.
V32_ALAST EQU 21
AZ42_ALIAS EQU 0xCFCC
AZ42_TARGET EQU 0xCFD0
AZ42_COUNT EQU 0xCFD4
AZ42_VECTOR EQU 0xCFD8

alast42_new:
    LD HL,(X32_CONTAINER)
    LD DE,(X32_CONTAINER+2)
    LD (AZ42_TARGET),HL
    LD (AZ42_TARGET+2),DE
    CALL sv32_view
    RET C
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,sv32_retain
    CALL sv32_new
    RET C
    LD (AZ42_ALIAS),HL
    LD (AZ42_ALIAS+2),DE
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_ALAST
    LD DE,8
    ADD HL,DE
    EX DE,HL
    LD HL,AZ42_TARGET
    LD BC,4
    LDIR
    LD HL,(AZ42_TARGET)
    LD DE,(AZ42_TARGET+2)
    CALL sv32_view
    LD DE,20
    ADD HL,DE
    EX DE,HL
    LD HL,AZ42_ALIAS
    LD BC,4
    LDIR
    LD HL,(AZ42_ALIAS)
    LD DE,(AZ42_ALIAS+2)
    JP sv32_retain

alast42_resolve:
    LD A,(L32_MODE)
    OR A
    JR Z,alast42_read
    LD HL,(L32_CURRENT)
    LD DE,(L32_CURRENT+2)
    XOR A
    RET
alast42_read:
    LD HL,L32_CURRENT
    LD DE,AZ42_ALIAS
    LD BC,4
    LDIR
    LD HL,(L32_VIEW)
    CALL sv32_payload_id
    LD A,H
    OR L
    OR D
    OR E
    JR Z,alast42_cache
    CALL av32_load
    RET C
    LD HL,(A32_VECTOR)
    LD DE,(A32_VECTOR+2)
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,alast42_count
    LD BC,-1
    CALL sv32_make_iv
    JR alast42_cached_number
alast42_count:
    LD A,H
    OR L
    JR NZ,alast42_count_low
    DEC DE
alast42_count_low:
    DEC HL
    CALL n39_from_u32
    CALL n39_make
alast42_cached_number:
    RET C
alast42_cache:
    PUSH DE
    PUSH HL
    LD HL,(AZ42_ALIAS)
    LD DE,(AZ42_ALIAS+2)
    CALL sv32_view
    LD DE,20
    ADD HL,DE
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    PUSH DE
    PUSH HL
    LD HL,(AZ42_ALIAS)
    LD DE,(AZ42_ALIAS+2)
    CALL sv32_view
    LD DE,20
    ADD HL,DE
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    INC HL
    POP BC
    LD (HL),C
    INC HL
    LD (HL),B
    DEC HL
    DEC HL
    DEC HL
    CALL named32_read_id
    JP alias32_resolve_next

alast42_write:
    CALL sv32_payload_id
    LD (AZ42_TARGET),HL
    LD (AZ42_TARGET+2),DE
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL av32_mutable
    RET C
    LD HL,A32_VECTOR
    LD DE,AZ42_VECTOR
    LD BC,4
    LDIR
    LD HL,(V32_SOURCE_ID)
    LD DE,(V32_SOURCE_ID+2)
    CALL n39_magnitude32
    RET C
    OR A
    JR Z,alast42_positive
    LD HL,0
    LD DE,0
    JR alast42_resize
alast42_positive:
    INC HL
    LD A,H
    OR L
    JR NZ,alast42_resize
    INC DE
    LD A,D
    OR E
    JP Z,buf_overflow
alast42_resize:
    LD (AZ42_COUNT),HL
    LD (AZ42_COUNT+2),DE
alast42_shrink:
    LD HL,(AZ42_VECTOR)
    LD DE,(AZ42_VECTOR+2)
    CALL vec_length
    RET C
    LD BC,(AZ42_COUNT)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(AZ42_COUNT+2)
    SBC HL,BC
    JR C,alast42_grow
    LD A,H
    OR D
    OR E
    OR H
    OR L
    RET Z
    LD HL,(AZ42_TARGET)
    LD DE,(AZ42_TARGET+2)
    CALL av32_pop
    RET C
    CALL sv32_release
    RET C
    JR alast42_shrink
alast42_grow:
    LD HL,AZ42_COUNT
    LD DE,VC_COUNT
    LD BC,4
    LDIR
    LD HL,(AZ42_VECTOR)
    LD DE,(AZ42_VECTOR+2)
    JP vec_resize

; HL=AV view, preserved. Invalidate the weak link before dropping its owner.
alast42_detach:
    PUSH HL
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR Z,alast42_detach_done
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD DE,8
    ADD HL,DE
    LD B,4
alast42_detach_zero:
    LD (HL),0
    INC HL
    DJNZ alast42_detach_zero
    POP HL
    POP DE
    CALL sv32_release
alast42_detach_done:
    POP HL
    RET
alast42_release:
    LD DE,20
    ADD HL,DE
    JP sv32_clear_owner

; Before STORE consumes either operand, use the managed warning continuation.
; A resumed hook retries this OP once, with stage4 suppressing repetition.
alast42_before_update:
    LD A,(X32_OP+2)
    AND 8
    RET Z
alast42_before_store:
    LD A,24
    CALL warning41_enabled
    RET C
    OR A
    RET Z
    LD HL,(GW32_OP)
    LD BC,(X32_CURRENT)
    OR A
    SBC HL,BC
    JR NZ,alast42_warning_new
    LD HL,(GW32_OP+2)
    LD BC,(X32_CURRENT+2)
    SBC HL,BC
    JR NZ,alast42_warning_new
    LD A,(GW32_STAGE)
    CP 4
    JP Z,globwarn32_done
alast42_warning_new:
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_length
    RET C
    CALL globwarn32_previous
    LD A,(X32_OP)
    CP 57
    JR NZ,alast42_warning_index_ready
    LD A,(X32_OP+2)
    AND 1
    CALL NZ,globwarn32_previous
alast42_warning_index_ready:
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    LD A,1
    CALL alias32_resolve
    RET C
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_ALAST
    JP NZ,globwarn32_done
    CALL sv32_payload_id
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,globwarn32_done
    LD HL,X32_CURRENT
    LD DE,GW32_OP
    LD BC,4
    LDIR
    LD A,4
    LD (GW32_STAGE),A
    CALL globwarn32_message
    RET C
    OR A
    RET NZ
    JP globwarn32_done

; A list assignment can warn after earlier targets have been assigned.
; Keep only its indices and borrowed stack target in a managed buffer. The
; value stack owns all operands while the warning hook runs or throws.
AZ42_SAVED EQU 0xCFDC
alast42_list_resume:
    LD HL,(GW32_OP)
    LD BC,(X32_CURRENT)
    OR A
    SBC HL,BC
    JR NZ,alast42_list_not_resumed
    LD HL,(GW32_OP+2)
    LD BC,(X32_CURRENT+2)
    SBC HL,BC
    JR NZ,alast42_list_not_resumed
    LD A,(GW32_STAGE)
    CP 5
    JR NZ,alast42_list_not_resumed
    CALL globwarn32_done
    LD A,1
    OR A
    RET
alast42_list_not_resumed:
    XOR A
    RET
alast42_list_warning:
    LD A,24
    CALL warning41_enabled
    RET C
    OR A
    RET Z
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_ALAST
    JR NZ,alast42_list_not_resumed
    CALL sv32_payload_id
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,alast42_list_not_resumed
    LD HL,48
    LD DE,0
    CALL buf_new
    RET C
    LD (AZ42_SAVED),HL
    LD (AZ42_SAVED+2),DE
    CALL alast42_saved_view
    EX DE,HL
    LD HL,X32_ASSIGN_BEGIN
    LD BC,28
    LDIR
    LD HL,X32_ASSIGN_ORIGINAL
    LD BC,16
    LDIR
    LD HL,X32_TARGET
    LD BC,4
    LDIR
    LD HL,X32_CURRENT
    LD DE,GW32_OP
    LD BC,4
    LDIR
    LD A,5
    LD (GW32_STAGE),A
    CALL globwarn32_message
    RET C
    OR A
    JR Z,alast42_list_inline
    ; globwarn32_message has just written the last hook frame.
    LD A,5
    LD (VC_ITEM+11),A
    LD HL,AZ42_SAVED
    LD DE,VC_ITEM+20
    LD BC,4
    LDIR
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_write
    RET C
    LD HL,0
    LD (AZ42_SAVED),HL
    LD (AZ42_SAVED+2),HL
    LD A,1
    OR A
    RET
alast42_list_inline:
    CALL alast42_restore_indices
    RET C
    CALL alast42_clear_saved
    RET C
    JP globwarn32_done
alast42_saved_view:
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    LD HL,(AZ42_SAVED)
    LD DE,(AZ42_SAVED+2)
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
alast42_restore_indices:
    CALL alast42_saved_view
    RET C
    LD DE,X32_ASSIGN_BEGIN
    LD BC,28
    LDIR
    LD DE,X32_ASSIGN_ORIGINAL
    LD BC,16
    LDIR
    LD DE,X32_TARGET
    LD BC,4
    LDIR
    XOR A
    RET
alast42_clear_saved:
    LD HL,AZ42_SAVED
    JP global32_clear_buffer
alast42_restore_warning:
    LD A,(HK32_ROW+11)
    CP 5
    JR NZ,alast42_list_not_resumed
    LD HL,HK32_ROW+20
    LD DE,AZ42_SAVED
    LD BC,4
    LDIR
    LD HL,0
    LD (HK32_ROW+20),HL
    LD (HK32_ROW+22),HL
    LD A,(HK32_RETURNING)
    OR A
    CALL NZ,alast42_restore_indices
    RET C
    JP alast42_clear_saved
