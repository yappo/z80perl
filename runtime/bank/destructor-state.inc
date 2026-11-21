; Reentrant release suspends the caller's working registers in a RAM page.
; Allocator roots/IDs/cache entries remain shared, never rolled back.
; Snapshot: +000 E000..E7FF, +800 EF00..EFFF, +900 F500..F5FF,
; +A00 previous DT35 state (128 bytes), +B00 seven memory selectors.
; +C00 E800..EBFF Unicode helpers.
; No snapshot exists on the ordinary unblessed release path.
DT35_ROOT EQU 0xEE00
DT35_OBJECT EQU 0xEE04
DT35_CLASS EQU 0xEE08
DT35_CODE EQU 0xEE0C
DT35_REFERENCE EQU 0xEE10
DT35_ERROR_VALUE EQU 0xEE14
DT35_ERROR_SLOT EQU 0xEE18
DT35_ERROR EQU 0xEE1C
DT35_GLOBAL_CLEAN EQU 0xEE1D
DT35_PARENT_MODULE EQU 0xEE1E
DT35_PARENT_QUEUE EQU 0xEE20
DT35_FLAGS EQU 0xEE24
DT35_INDEX EQU 0xEE28
DT35_LIMIT EQU 0xEE2C
DT35_TOP EQU 0xEE26
DT35_CLASS_KEY EQU 0xEE38
DT35_BYTES EQU 128

destroy35_save:
    ; Keep room for the callback's helpers and for error cleanup. Ordinary
    ; Perl recursion uses managed frames, but release callbacks retain the
    ; interrupted Z80 helper call chain until DESTROY returns.
    LD HL,0
    ADD HL,SP
    LD DE,0xFA00
    OR A
    SBC HL,DE
    JP C,mm_capacity
    LD A,(0xF000)
    CP 64
    JP NC,mm_capacity
    PUSH IX
    PUSH IY
    LD BC,(MM_TARGET)
    PUSH BC
    LD BC,(MM_NEXT)
    PUSH BC
    LD A,(MM_ALLOC_KIND)
    PUSH AF
    IN A,(0x9A)
    LD L,A
    IN A,(0x9B)
    LD H,A
    PUSH HL
    CALL mm_page_alloc
    JR C,destroy35_save_failed
    PUSH HL
    POP IY
    POP IX
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xE000
    LD DE,0xD000
    LD BC,2048
    LDIR
    LD HL,0xEF00
    LD DE,0xD800
    LD BC,256
    LDIR
    LD HL,0xF500
    LD DE,0xD900
    LD BC,256
    LDIR
    LD HL,DT35_ROOT
    LD DE,0xDA00
    LD BC,DT35_BYTES
    LDIR
    LD HL,0xE800
    LD DE,0xDC00
    LD BC,1024
    LDIR
    LD (0xDB0C),IX
    POP AF
    LD (0xD02C),A
    POP BC
    LD (0xD028),BC
    POP BC
    LD (0xD026),BC
    IN A,(0x8a)
    LD (0xdb00),A
    IN A,(0x8b)
    LD (0xdb01),A
    IN A,(0x90)
    LD (0xdb02),A
    IN A,(0x91)
    LD (0xdb03),A
    IN A,(0x92)
    LD (0xdb04),A
    IN A,(0x93)
    LD (0xdb05),A
    IN A,(0x94)
    LD (0xdb06),A
    IN A,(0x95)
    LD (0xdb07),A
    IN A,(0x96)
    LD (0xdb08),A
    IN A,(0x97)
    LD (0xdb09),A
    IN A,(0x98)
    LD (0xdb0a),A
    IN A,(0x99)
    LD (0xdb0b),A
    LD HL,DT35_ROOT
    LD DE,DT35_ROOT+1
    LD BC,DT35_BYTES-1
    LD (HL),0
    LDIR
    LD (DT35_ROOT),IY
    LD HL,(0xDA00)
    LD A,H
    OR L
    JR NZ,destroy53_nested
    LD A,1
    LD (DT35_TOP),A
destroy53_nested:
    LD HL,(V32_ARGUMENT)
    LD DE,(V32_ARGUMENT+2)
    LD (DT35_OBJECT),HL
    LD (DT35_OBJECT+2),DE
    POP IY
    POP IX
    XOR A
    RET

destroy35_save_failed:
    POP BC
    POP BC
    POP BC
    POP BC
    POP IY
    POP IX
    RET

; Preserve the current allocator roots in the snapshot, then restore the
; suspended working fields. Directory caches describe CURRENT live memory.
destroy35_restore:
    PUSH AF
    PUSH IX
    PUSH IY
    CALL io49_restore_exception
    LD HL,(DT35_ROOT)
    PUSH HL
    POP IY
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD IX,destroy35_persistent

destroy35_merge_next:
    LD L,(IX+0)
    LD H,(IX+1)
    LD C,(IX+2)
    LD B,0
    LD A,C
    OR A
    JR Z,destroy35_restore_work
    LD E,(IX+3)
    LD D,(IX+4)
    LDIR
    LD BC,5
    ADD IX,BC
    JR destroy35_merge_next

destroy35_restore_work:
    XOR A
    LD (BF_LAST_VALID),A
    LD HL,0xD000
    LD DE,0xE000
    LD BC,2048
    LDIR
    LD HL,0xD800
    LD DE,0xEF00
    LD BC,256
    LDIR
    LD HL,0xD900
    LD DE,0xF500
    LD BC,256
    LDIR
    LD HL,0xDA00
    LD DE,DT35_ROOT
    LD BC,DT35_BYTES
    LDIR
    LD HL,0xDC00
    LD DE,0xE800
    LD BC,1024
    LDIR
    XOR A
    ; Keep the current SV leaf cache with its current namespace root. It
    ; may own an empty radix leaf awaiting the final-SV prune. Invalidating
    ; only its valid byte would leave that physical allocation unreachable.
    LD (GPC_VALID),A
    LD (0xE4BA),A
    LD A,(0xdb00)
    OUT (0x8a),A
    LD A,(0xdb01)
    OUT (0x8b),A
    LD A,(0xdb02)
    OUT (0x90),A
    LD A,(0xdb03)
    OUT (0x91),A
    LD A,(0xdb04)
    OUT (0x92),A
    LD A,(0xdb05)
    OUT (0x93),A
    LD A,(0xdb06)
    OUT (0x94),A
    LD A,(0xdb07)
    OUT (0x95),A
    LD A,(0xdb08)
    OUT (0x96),A
    LD A,(0xdb09)
    OUT (0x97),A
    LD A,(0xdb0a)
    OUT (0x98),A
    LD A,(0xdb0b)
    OUT (0x99),A
    LD HL,(0xDB0C)
    PUSH HL
    PUSH IY
    POP HL
    CALL mm_page_free
    POP HL
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    POP IY
    POP IX
    LD A,(M32_PHASE)
    OUT (0xF5),A
    POP AF
    RET

; The new close exception becomes the saved parent's pending exception.
; Its old value is released while the callback still has an active machine.
io49_restore_exception:
    LD HL,(DT35_ERROR_VALUE)
    LD DE,(DT35_ERROR_VALUE+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    PUSH DE
    PUSH HL
    LD HL,(DT35_ROOT)
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,(0xD9E0)
    LD DE,(0xD9E2)
    POP BC
    LD (0xD9E0),BC
    POP BC
    LD (0xD9E2),BC
    LD BC,0
    LD (DT35_ERROR_VALUE),BC
    LD (DT35_ERROR_VALUE+2),BC
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP sv32_release

destroy35_ports:
    DB 0x8A,0x90,0x92,0x94,0x96,0x98
; source:u16, size:u8, snapshot address:u16.
destroy35_persistent:
    DW I49_LAST_IO
    DB 8
    DW 0xD8F8
    DW ER42_NUMBER
    DB 4
    DW 0xD8E0
    DW RD42_READY
    DB 12
    DW 0xD8D4
    DW W41_RUNTIME
    DB 5
    DW 0xD8B8
    DW MM_RAM_COUNT
    DB 6
    DW 0xD020
    DW MM_VIRGIN_PAGE
    DB 2
    DW 0xD02A
    DW SM_HEADS
    DB 14
    DW 0xD034
    DW BF_NAMESPACE
    DB 12
    DW 0xD080
    DW V32_NAMESPACE
    DB 16
    DW 0xD140
    DW WR57_HEAD
    DB 4
    DW 0xD170
    DW VC_NAMESPACE
    DB 16
    DW 0xD1A0
    DW U32_NAMESPACE
    DB 48
    DW 0xD3A0
    DW X32_NAMESPACE
    DB 16
    DW 0xD520
    DW B32_NAMESPACE
    DB 16
    DW 0xD560
    DW FN32_NAMESPACE
    DB 16
    DW 0xD6B0
    DW CC32_NAMESPACE
    DB 16
    DW 0xD760
    DW ID_TEMP_PAGE
    DB 8
    DW 0xD900
    DW ID_CACHE_LIVE
    DB 1
    DW 0xD92C
    DW 0
    DB 0
    DW 0
