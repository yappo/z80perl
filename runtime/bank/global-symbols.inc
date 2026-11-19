; A globals HV (flags bit 3) indexes GV identities by full slot keys and
; '*name'. Each GV owns one AV of shared slots: scalar, array, hash, CODE.
; Existing data-key entries are lookup caches, not extra owners of slot SVs.
; The GV's +12 field owns that AV, +20 owns its own canonical bare name,
; and +8/+16 retain the printable display buffer/length. No raw CPU pointers.
; EF00..EF3F is resident scratch: global lookup also runs with the parser
; page mapped, whose CE00..CFFF inline stack must remain untouched.
GS32_CREATED EQU 0xEF42
GS32_TABLE EQU 0xEF00
GS32_INPUT_KEY EQU 0xEF04
GS32_INPUT_VALUE EQU 0xEF08
GS32_MODE EQU 0xEF0C
GS32_SLOT EQU 0xEF0D
GS32_ERROR EQU 0xEF0E
GS32_GV EQU 0xEF10
GS32_GP EQU 0xEF14
GS32_KEY EQU 0xEF18
GS32_DISPLAY EQU 0xEF1C
GS32_BASE EQU 0xEF20
GS32_LENGTH EQU 0xEF24
GS32_OFFSET EQU 0xEF28
GS32_CANON EQU 0xEF2C
GS32_RESULT EQU 0xEF30
GS32_NEW_VALUE EQU 0xEF34
GS32_BORROWED_GV EQU 0xEF38
GS32_PREFIX EQU 0xEF3C
GS32_PREFIX_SIZE EQU 0xEF3E

; Preserve the caller's key/value and DE:HL. NZ only for a globals table.
global32_is_table:
    PUSH DE
    PUSH HL
    CALL sv32_view
    JR C,global32_is_done
    LD A,(HL)
    CP V32_HV
    JR NZ,global32_is_no
    INC HL
    LD A,(HL)
    BIT 3,(HL)
    JR global32_is_done
global32_is_no:
    XOR A
global32_is_done:
    POP HL
    POP DE
    RET
global32_new:
    CALL hv32_new
    RET C
    PUSH HL
    PUSH DE
    CALL sv32_view
    INC HL
    SET 3,(HL)
    POP DE
    POP HL
    JP package32_new_registry

; A=0 get,1 set,2 ensure,3 delete,4 exists. H32_KEY/H32_VALUE follow HV ABI.
global32_access:
    LD B,A
    XOR A
    LD (GS42_BOUND),A
    LD A,B
global42_access_start:
    LD (GS32_MODE),A
    XOR A
    LD (GS32_CREATED),A
    LD (GS32_TABLE),HL
    LD (GS32_TABLE+2),DE
    LD HL,H32_KEY
    LD DE,GS32_INPUT_KEY
    LD BC,8
    LDIR
    LD HL,(GS32_INPUT_KEY+2)
    PUSH HL
    LD HL,(GS32_INPUT_KEY)
    PUSH HL
    LD HL,A32_ID
    LD B,16
global32_save_array_scratch:
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH DE
    DJNZ global32_save_array_scratch
    CALL global32_access_inner
    CALL NC,inheritance34_watch_global
    LD (GS32_ERROR),A
    LD (GS32_RESULT),HL
    LD (GS32_RESULT+2),DE
    PUSH AF
    CALL global32_clear
    LD HL,GS32_INPUT_KEY
    LD DE,H32_KEY
    LD BC,8
    LDIR
    LD HL,(GS32_TABLE)
    LD DE,(GS32_TABLE+2)
    LD (H32_ID),HL
    LD (H32_ID+2),DE
    POP AF
    CALL NC,package32_after_global
    PUSH AF
    POP BC
    LD (GS32_ERROR),BC
    ; Package publication also uses H32_KEY/H32_VALUE; restore the caller ABI.
    LD HL,GS32_INPUT_KEY
    LD DE,H32_KEY
    LD BC,8
    LDIR
    LD HL,(GS32_TABLE)
    LD DE,(GS32_TABLE+2)
    LD (H32_ID),HL
    LD (H32_ID+2),DE
    LD HL,A32_ID+31
    LD B,16
global32_restore_array_scratch:
    POP DE
    LD (HL),D
    DEC HL
    LD (HL),E
    DEC HL
    DJNZ global32_restore_array_scratch
    POP HL
    POP DE
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD BC,(GS32_INPUT_KEY)
    OR A
    SBC HL,BC
    JR NZ,global42_release_route
    EX DE,HL
    LD BC,(GS32_INPUT_KEY+2)
    SBC HL,BC
    JR Z,global42_route_done
global42_release_route:
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_release
global42_route_done:
    LD HL,H32_KEY
    LD DE,GS32_INPUT_KEY
    LD BC,4
    LDIR
    LD BC,(GS32_ERROR)
    PUSH BC
    POP AF
    LD HL,(GS32_RESULT)
    LD DE,(GS32_RESULT+2)
    RET

global32_access_inner:
    CALL regex36_global_mode
    RET C
    ; Decode the sigil without allocating a key on the common path.
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_length
    RET C
    LD (GS32_LENGTH),HL
    LD (GS32_LENGTH+2),DE
    LD A,H
    OR L
    OR D
    OR E
    JP Z,av32_type_error
    LD HL,0
    LD (GS32_OFFSET),HL
    LD (GS32_OFFSET+2),HL
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    LD A,(HL)
    LD B,0
    CP 36
    JR Z,global32_sigil
    INC B
    CP 64
    JR Z,global32_sigil
    INC B
    CP 37
    JR Z,global32_sigil
    INC B
    CP 42
    JR NZ,global32_slot_ready
    LD B,4
global32_sigil:
    LD HL,1
    LD (GS32_OFFSET),HL
    LD HL,(GS32_LENGTH)
    LD DE,(GS32_LENGTH+2)
    LD A,H
    OR L
    DEC HL
    JR NZ,global32_name_length
    DEC DE
global32_name_length:
    LD (GS32_LENGTH),HL
    LD (GS32_LENGTH+2),DE
global32_slot_ready:
    LD A,B
    LD (GS32_SLOT),A
    LD A,(GS42_BOUND)
    OR A
    JP NZ,global42_bound_found
    CALL package42_route
    RET C
    CALL package32_hash_mode
    RET C
    LD HL,(GS32_TABLE)
    LD DE,(GS32_TABLE+2)
    CALL hv32_raw_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,global32_gv_found
    CALL global32_canonical_key
    RET C
    LD HL,GS32_CANON
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(GS32_TABLE)
    LD DE,(GS32_TABLE+2)
    CALL hv32_raw_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,global32_cache_gv
    LD A,(GS32_MODE)
    CP 7
    JP Z,global32_create
    CP 6
    JP Z,global32_create
    CP 1
    JR Z,global32_create
    CP 2
    JP NZ,global32_missing
    JP global32_create
global32_cache_gv:
    LD (GS32_BORROWED_GV),HL
    LD (GS32_BORROWED_GV+2),DE
    LD A,(GS32_MODE)
    CP 1
    JR Z,global32_cache_write
    CP 2
    JR NZ,global32_cache_done
global32_cache_write:
    LD HL,GS32_INPUT_KEY
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,GS32_BORROWED_GV
    LD DE,H32_VALUE
    LD BC,4
    LDIR
    LD HL,(GS32_TABLE)
    LD DE,(GS32_TABLE+2)
    CALL hv32_raw_set
    RET C
global32_cache_done:
    LD HL,(GS32_BORROWED_GV)
    LD DE,(GS32_BORROWED_GV+2)
global32_gv_found:
    LD (GS32_BORROWED_GV),HL
    LD (GS32_BORROWED_GV+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_GV
    JP NZ,stash42_expand
global42_gv_ready:
    CALL core51_maybe_slot
    RET C
    LD A,(GS32_MODE)
    CP 7
    JR Z,global42_return_gv
    CP 6
    JR Z,global42_return_gv
    LD A,(GS32_SLOT)
    CP 4
    JR NZ,global42_gv_slot
global42_return_gv:
    LD HL,(GS32_BORROWED_GV)
    LD DE,(GS32_BORROWED_GV+2)
    XOR A
    RET
global42_gv_slot:
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    LD (GS32_BASE),HL
    LD (GS32_BASE+2),DE
    CALL global32_index
    CALL av32_get
    RET C
    LD A,(GS32_MODE)
    CP 4
    JR Z,global32_exists
    CP 1
    JR Z,global32_set
    CP 3
    JR Z,global32_delete
    CP 2
    JR NZ,global32_return_slot
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    LD A,(GS32_SLOT)
    CP 1
    JR Z,global32_new_array
    CP 2
    JR Z,global32_new_hash
    CALL global32_new_scalar
    JR global32_new_slot_ready
global32_new_array:
    CALL regex37_array_new
    JR global32_new_slot_ready
global32_new_hash:
    CALL hints40_hash_new
global32_new_slot_ready:
    RET C
    LD (GS32_NEW_VALUE),HL
    LD (GS32_NEW_VALUE+2),DE
    LD (GS32_INPUT_VALUE),HL
    LD (GS32_INPUT_VALUE+2),DE
    JR global32_set
global32_return_slot:
    XOR A
    RET
global32_set:
    LD A,(GS32_SLOT)
    CP 3
    JR NZ,global56_set_slot
    LD HL,(GS32_BORROWED_GV)
    LD DE,(GS32_BORROWED_GV+2)
    CALL warning56_once_acknowledge
    RET C
global56_set_slot:
    LD HL,GS32_INPUT_VALUE
    LD DE,A32_VALUE
    LD BC,4
    LDIR
    LD HL,(GS32_BASE)
    LD DE,(GS32_BASE+2)
    CALL global32_index
    CALL av32_set
    RET C
    LD HL,(GS32_INPUT_VALUE)
    LD DE,(GS32_INPUT_VALUE+2)
    XOR A
    RET
global32_delete:
    CALL sv32_retain
    RET C
    PUSH DE
    PUSH HL
    LD HL,0
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),HL
    LD HL,(GS32_BASE)
    LD DE,(GS32_BASE+2)
    CALL global32_index
    CALL av32_set
    POP HL
    POP DE
    RET
global32_exists:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD A,1
    OR A
    RET
global32_missing:
    CALL core51_name_kind
    RET C
    OR A
    JP NZ,global32_create
    LD HL,0
    LD DE,0
    XOR A
    RET
global32_index:
    PUSH HL
    LD A,(GS32_SLOT)
    LD L,A
    LD H,0
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    POP HL
    RET

; Create '*'+base lookup key from the canonical caller key's name range.
global32_canonical_key:
    LD HL,global32_star
    LD (GS32_PREFIX),HL
    LD HL,1
    LD (GS32_PREFIX_SIZE),HL
    CALL global32_prefixed_buffer
    RET C
    LD (GS32_CANON),HL
    LD (GS32_CANON+2),DE
    XOR A
    RET
; PREFIX points into this code pair; source is INPUT_KEY/OFFSET/LENGTH.
; Return owned buffer, also stored in KEY until caller transfers it.
global32_prefixed_buffer:
    LD HL,(GS32_LENGTH)
    LD BC,(GS32_PREFIX_SIZE)
    ADD HL,BC
    EX DE,HL
    LD HL,(GS32_LENGTH+2)
    LD BC,0
    ADC HL,BC
    JP C,buf_overflow
    EX DE,HL
    CALL buf_new
    RET C
    LD (GS32_KEY),HL
    LD (GS32_KEY+2),DE
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    LD BC,(GS32_PREFIX_SIZE)
    LD A,B
    OR C
    JR Z,global32_copy_base
    LD HL,(GS32_KEY)
    LD DE,(GS32_KEY+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    EX DE,HL
    LD HL,(GS32_PREFIX)
    LD BC,(GS32_PREFIX_SIZE)
    LDIR
global32_copy_base:
    LD HL,GS32_INPUT_KEY
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,GS32_OFFSET
    LD DE,BF_SRC_POS
    LD BC,4
    LDIR
    LD HL,GS32_LENGTH
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    LD HL,(GS32_PREFIX_SIZE)
    LD (BF_DST_POS),HL
    LD HL,0
    LD (BF_DST_POS+2),HL
    CALL buf_copy
    RET C
    LD HL,(GS32_KEY)
    LD DE,(GS32_KEY+2)
    LD BC,0
    LD (GS32_KEY),BC
    LD (GS32_KEY+2),BC
    XOR A
    RET

global32_create:
    LD A,1
    LD (GS32_CREATED),A
    CALL global42_create_record
    RET C
    LD HL,GS32_GV
    LD DE,H32_VALUE
    LD BC,4
    LDIR
    LD HL,GS32_CANON
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(GS32_TABLE)
    LD DE,(GS32_TABLE+2)
    CALL hv32_raw_set
    RET C
    LD HL,(GS32_GV)
    LD DE,(GS32_GV+2)
    JP global32_cache_gv
global42_create_record:
    CALL av32_new
    RET C
    LD (GS32_GP),HL
    LD (GS32_GP+2),DE
    LD HL,0
    LD (GS32_PREFIX_SIZE),HL
    CALL global32_prefixed_buffer
    RET C
    LD (GS32_KEY),HL
    LD (GS32_KEY+2),DE
    ; Reuse the existing scan to distinguish a qualified name for display.
    CALL sv32_make_pv
    RET C
    LD (GS32_NEW_VALUE),HL
    LD (GS32_NEW_VALUE+2),DE
    CALL namespace32_scan
    RET C
    LD HL,GS32_NEW_VALUE
    CALL sv32_clear_owner
    RET C
    LD A,(NS32_EXPLICIT)
    OR A
    LD HL,1
    JR NZ,global32_display_size
    LD HL,7
global32_display_size:
    LD (GS32_PREFIX_SIZE),HL
    LD HL,global32_display_prefix
    LD (GS32_PREFIX),HL
    ; KEY owns the base buffer, so transfer it before allocating display.
    LD HL,GS32_KEY
    LD DE,GS32_DISPLAY
    LD BC,4
    LDIR
    LD HL,0
    LD (GS32_KEY),HL
    LD (GS32_KEY+2),HL
    CALL global32_prefixed_buffer
    RET C
    ; KEY becomes the display, DISPLAY temporarily owns the bare name.
    LD (GS32_KEY),HL
    LD (GS32_KEY+2),DE
    CALL sv32_make_pv
    RET C
    LD (GS32_GV),HL
    LD (GS32_GV+2),DE
    CALL sv32_view
    RET C
    LD (HL),V32_GV
    PUSH HL
    LD DE,29
    ADD HL,DE
    LD (HL),2
    POP HL
    LD DE,12
    ADD HL,DE
    EX DE,HL
    LD HL,GS32_GP
    LD BC,4
    LDIR
    EX DE,HL
    LD DE,4
    ADD HL,DE
    EX DE,HL
    LD HL,GS32_DISPLAY
    LD BC,4
    LDIR
    LD HL,0
    LD (GS32_GP),HL
    LD (GS32_GP+2),HL
    LD (GS32_DISPLAY),HL
    LD (GS32_DISPLAY+2),HL
    XOR A
    RET

global32_clear:
    LD HL,GS32_GV
    CALL sv32_clear_owner
    RET C
    LD HL,GS32_GP
    CALL sv32_clear_owner
    RET C
    LD HL,GS32_NEW_VALUE
    CALL sv32_clear_owner
    RET C
    LD HL,GS32_KEY
    CALL global32_clear_buffer
    RET C
    LD HL,GS32_DISPLAY
    CALL global32_clear_buffer
    RET C
    LD HL,GS32_CANON
global32_clear_buffer:
    PUSH HL
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,buf_release
    POP HL
    RET C
    XOR A
    LD (HL),A
    INC HL
    LD (HL),A
    INC HL
    LD (HL),A
    INC HL
    LD (HL),A
    RET

global32_print_glob:
    LD HL,0
    LD (S32_CACHE+12),HL
    LD (S32_CACHE+14),HL
    JP scalar32_print_pv
global32_star:
    DB "*"
global32_display_prefix:
    DB "*main::"

; $@ is a defined empty PV even when its GV is created during compilation.
; Other scalars remain undef; a later explicit assignment of undef is kept.
global32_new_scalar:
    CALL phase59_key
    RET C
    OR A
    JP NZ,phase59_new
    CALL io47_special_key
    RET C
    OR A
    JP NZ,io47_special_new
    CALL errno42_key
    RET C
    OR A
    JP NZ,errno42_new
    CALL warning41_key
    RET C
    OR A
    JP NZ,warning41_new
    CALL hints40_scalar_key
    RET C
    OR A
    JP NZ,hints40_new
    CALL quote37_separator_key
    RET C
    OR A
    JP NZ,quote37_separator_new
    CALL regex36_number_key
    RET C
    OR A
    JP NZ,regex36_capture_new
    LD A,(GS32_SLOT)
    OR A
    JP NZ,sv32_new
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_length
    RET C
    LD A,D
    OR E
    JP NZ,sv32_new
    LD DE,2
    OR A
    SBC HL,DE
    JP NZ,sv32_new
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    LD A,(HL)
    CP 36
    JP NZ,sv32_new
    INC HL
    LD A,(HL)
    CP 64
    JP NZ,sv32_new
    LD HL,0
    LD DE,0
    CALL buf_new
    RET C
    PUSH IY
    PUSH DE
    PUSH HL
    CALL sv32_make_pv
    PUSH AF
    PUSH DE
    PUSH HL
    LD IY,0
    ADD IY,SP
    LD L,(IY+6)
    LD H,(IY+7)
    LD E,(IY+8)
    LD D,(IY+9)
    CALL buf_release
    POP HL
    POP DE
    POP AF
    POP BC
    POP BC
    POP IY
    RET
