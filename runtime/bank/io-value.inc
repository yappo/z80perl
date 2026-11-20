; IO objects own a 640-byte BUF. Bytes 0..31 contain the M45 open
; description; byte 32 is the stream kind (0=file), byte 33 the layer,
; byte 34 retains an error from the byte stream until it is closed.
; No device handle or CPU address is retained. Releasing the final IO
; owner closes the unbuffered file by dropping this description.
V32_IO EQU 24
IO46_ID EQU 0xCF00
IO46_BUF EQU 0xCF04
IO46_FUNCTION EQU 0xCF0A
IO46_MODE EQU 0xCF0B
IO46_POINTER EQU 0xCF0C
IO46_COUNT EQU 0xCF0E
IO46_POSITION EQU 0xCF10
IO46_SYSTEM EQU 0xCF14
IO46_STATE EQU 0x5C00

io46_new:
    CALL sv32_new
    RET C
    PUSH DE
    PUSH HL
    LD HL,640
    LD DE,0
    CALL buf_new
    JR C,io46_new_failed
    PUSH DE
    PUSH HL
    ; BUF storage is deliberately uninitialized. An IO record must start
    ; with empty read buffers, layer state, errors and positions even when
    ; its size-class slot previously belonged to another allocation.
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    LD HL,0
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    LD (BF_COUNT+2),HL
    LD HL,640
    LD (BF_COUNT),HL
    XOR A
    LD (BF_FILL),A
    CALL buf_fill
    JR C,io53_new_buffer_failed
    LD HL,4
    ADD HL,SP
    CALL named32_read_id
    CALL sv32_view
    LD (HL),V32_IO
    LD DE,8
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
    POP HL
    POP DE
    XOR A
    RET
io53_new_buffer_failed:
    POP HL
    POP DE
    PUSH AF
    CALL buf_release
    POP AF
io46_new_failed:
    POP HL
    POP DE
    PUSH AF
    CALL sv32_release
    POP AF
    RET
io46_release:
    PUSH HL
    LD HL,(V32_DROPPING)
    LD DE,(V32_DROPPING+2)
    CALL io58_drop_share
    POP HL
    RET C
    LD HL,(V32_DROPPING)
    LD DE,(V32_DROPPING+2)
    CALL sv32_raw_view
    RET C
    LD DE,20
    ADD HL,DE
    CALL glob35_take_id
    CALL unit32_release_buffer
    RET C
    LD HL,(V32_DROPPING)
    LD DE,(V32_DROPPING+2)
    CALL sv32_raw_view
    RET C
    LD DE,12
    ADD HL,DE
    CALL sv32_clear_owner
    RET C
    LD HL,(V32_DROPPING)
    LD DE,(V32_DROPPING+2)
    CALL sv32_raw_view
    RET C
    LD DE,8
    ADD HL,DE
    CALL glob35_take_id
    JP buf_release

; IO ID in DE:HL; operation A: 0 open, 1 close, 2 read, 3 write,
; 4 seek, 5 length. Arguments are the IO46_MODE/POINTER/COUNT/POSITION
; fields above. File errors are C/A with SYSTEM=0; kernel errors SYSTEM=1.
; BC/DE:HL results are those of M45. Preserve IX/IY and windows 5/D.
; Pointers may not name windows 5/D. No Perl callbacks occur here.
io46_operation:
    CALL io48_operation_target
    LD (IO46_FUNCTION),A
    LD (IO46_ID),HL
    LD (IO46_ID+2),DE
    XOR A
    LD (IO46_SYSTEM),A
    PUSH IX
    CALL mm_get5
    PUSH HL
    IN A,(0x9A)
    LD L,A
    IN A,(0x9B)
    LD H,A
    PUSH HL
    CALL mm_page_alloc
    JP C,io46_no_page
    LD (IO46_ACTIVE_PAGE),HL
    CALL mm_map5
    LD HL,(IO46_ID)
    LD DE,(IO46_ID+2)
    CALL sv32_view
    JP C,io46_bad_state
    LD A,(HL)
    CP V32_IO
    JR NZ,io46_wrong_type
    CALL sv32_payload_id
    LD (IO46_BUF),HL
    LD (IO46_BUF+2),DE
    CALL io46_state_pointer
    JP C,io46_bad_state
    LD DE,IO46_STATE
    LD BC,64
    LDIR
    LD IX,IO46_STATE
    CALL io47_prepare_operation
    CALL NC,io58_load_position
    CALL NC,io46_dispatch
    CALL C,io46_record_stream_error
    PUSH AF
    PUSH BC
    PUSH DE
    PUSH HL
    CALL io58_store_position
    CALL NC,io46_state_pointer
    JR C,io46_store_failed
    PUSH HL
    CALL io47_store_buffer
    POP HL
    EX DE,HL
    LD HL,IO46_STATE
    LD BC,64
    LDIR
io46_store_failed:
    ; The state buffer cannot disappear or move during a device operation.
    ; Preserve the first operation's result; internal damage is surfaced.
    JR NC,io46_stored
    POP HL
    POP DE
    POP BC
    POP BC
    JR io46_bad_state
io46_stored:
    POP HL
    POP DE
    POP BC
    POP AF
    JR io46_free_page
io46_wrong_type:
    LD A,V32_E_TYPE
    SCF
io46_bad_state:
    PUSH AF
    LD A,1
    LD (IO46_SYSTEM),A
    POP AF
io46_free_page:
    PUSH AF
    PUSH BC
    PUSH DE
    PUSH HL
    CALL io46_release_page
    POP HL
    POP DE
    POP BC
    POP AF
    JR io46_restore
io46_no_page:
    PUSH AF
    LD A,1
    LD (IO46_SYSTEM),A
    POP AF
io46_restore:
    EX AF,AF'
    EXX
    POP HL
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    POP HL
    CALL mm_map5
    POP IX
    EXX
    EX AF,AF'
    RET
io46_release_page:
    LD HL,(IO46_ACTIVE_PAGE)
    CALL mm_page_free
    RET C
    LD HL,0
    LD (IO46_ACTIVE_PAGE),HL
    RET
io46_state_pointer:
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    LD HL,(IO46_BUF)
    LD DE,(IO46_BUF+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    OR A
    RET
io46_dispatch:
    LD A,(IX+32)
    OR A
    JP NZ,io47_stream_dispatch
    LD A,(IO46_FUNCTION)
    OR A
    JR Z,io46_open
    CP 1
    JR Z,io46_close
    CP 4
    JR Z,io46_seek
    CALL fs45_mount
    RET C
    LD A,(IO46_FUNCTION)
    CP 5
    JP Z,fs45_length
    CP 6
    JP Z,io47_file_fill
    LD HL,(IO46_POINTER)
    LD BC,(IO46_COUNT)
    CP 2
    JP Z,fs45_read
    CP 3
    JP Z,fs45_write
    LD A,22
    SCF
    RET
io46_open:
    LD HL,(IO46_ID)
    LD DE,(IO46_ID+2)
    CALL io58_drop_share
    RET C
    CALL io48_drop_data
    RET C
    CALL io48_drop_parent
    RET C
    CALL io47_reopen_record
    LD (IX+32),0
    LD (IX+34),0
    LD A,(I52_LAYER)
    LD (IX+33),A
    LD HL,(IO46_POINTER)
    LD BC,(IO46_COUNT)
    LD A,(IO46_MODE)
    JP fs45_open
io46_seek:
    LD HL,(IO46_POSITION)
    LD DE,(IO46_POSITION+2)
    JP fs45_seek
io46_close:
    LD HL,(IO46_ID)
    LD DE,(IO46_ID+2)
    CALL io58_drop_share
    RET C
    CALL io48_drop_data
    RET C
    CALL io48_drop_parent
    RET C
    CALL io48_close_flags
    RET C
    CALL io47_reset_record
    CALL fs45_close
    RET C
    LD A,(IX+34)
    OR A
    RET Z
    SCF
    RET
io46_record_stream_error:
    PUSH AF
    LD A,(IO46_FUNCTION)
    CP 2
    JR Z,io46_stream_error_save
    CP 3
    JR Z,io46_stream_error_save
    POP AF
    RET
io46_stream_error_save:
    POP AF
    LD (IX+34),A
    RET
