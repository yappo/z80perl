; Module-control-page owners. No Perl callbacks occur during these reads.
ML48_IO EQU 0xC230
ML48_FROM_FILE EQU 0xC234

; Catalogue misses try the same candidate path on the virtual medium.
module48_exists:
    IN A,(0xA5)
    AND 1
    RET Z
    ; A machine without an attached filesystem has a zero-byte medium.
    ; Catalogue lookup still works, but there is no disk path to search.
    ; Keep errors from nonempty (including damaged) media distinguishable.
    IN A,(0xA8)
    LD B,A
    IN A,(0xA9)
    OR B
    LD B,A
    IN A,(0xAA)
    OR B
    LD B,A
    IN A,(0xAB)
    OR B
    RET Z
    LD HL,(ML32_FRAME+4)
    LD DE,(ML32_FRAME+6)
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    CALL module48_open_file
    JR C,module48_exists_error
    CALL module48_close_file
    RET C
    LD A,1
    OR A
    RET
module48_exists_error:
    LD B,A
    LD A,(IO46_SYSTEM)
    OR A
    LD A,B
    SCF
    RET NZ
    CP 2
    JR Z,module48_absent
    CP 20
    JR Z,module48_absent
    SCF
    RET
module48_absent:
    XOR A
    RET

; Borrowed filename BUF in DE:HL. Return an owned private IO in ML48_IO.
; It is not published as a Perl handle and must not affect $. or select().
module48_open_file:
    LD (I46_RANGE),HL
    LD (I46_RANGE+2),DE
    LD BC,0
    LD (I46_RANGE+4),BC
    LD (I46_RANGE+6),BC
    CALL buf_length
    RET C
    LD (I46_RANGE+8),HL
    LD (I46_RANGE+10),DE
    LD A,1
    LD (IO46_SYSTEM),A
    CALL io46_new
    RET C
    LD (ML48_IO),HL
    LD (ML48_IO+2),DE
    LD (I46_IO),HL
    LD (I46_IO+2),DE
    CALL io46_contiguous
    JR C,module48_open_cleanup
    LD A,1
    LD (IO46_MODE),A
    LD HL,(ML48_IO)
    LD DE,(ML48_IO+2)
    XOR A
    CALL io46_operation
module48_open_failed:
    PUSH AF
    CALL io46_release_buffer
    POP AF
    RET NC
module48_open_cleanup:
    PUSH AF
    CALL module48_close_file
    POP AF
    RET
module48_close_file:
    LD HL,ML48_IO
    JP sv32_clear_owner

; ML32_NAME retains the path; publish the read BUF in ML32_SOURCE.
module48_load_source:
    LD HL,(ML32_NAME)
    LD DE,(ML32_NAME+2)
    CALL module48_open_file
    RET C
    LD HL,(ML48_IO)
    LD DE,(ML48_IO+2)
    LD A,5
    CALL io46_operation
    JR C,module48_load_done
    LD (I46_LENGTH),HL
    LD (I46_LENGTH+2),DE
module48_allocate_source:
    CALL buf_new
    JR C,module48_load_done
    LD (ML32_SOURCE),HL
    LD (ML32_SOURCE+2),DE
    LD (I46_BUFFER),HL
    LD (I46_BUFFER+2),DE
    LD HL,0
    LD (I46_OFFSET),HL
    LD (I46_OFFSET+2),HL
    LD (I46_DONE),HL
    LD (I46_DONE+2),HL
module48_read_next:
    LD HL,(I46_LENGTH)
    LD DE,(I46_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,module48_loaded
    CALL io46_transfer_chunk
    JR C,module48_load_done
    LD HL,(ML48_IO)
    LD DE,(ML48_IO+2)
    LD A,2
    CALL io46_operation
    JR C,module48_load_done
    LD A,B
    OR C
    JR Z,module48_short_read
    CALL io46_progress
    JR module48_read_next
module48_short_read:
    LD A,5
    SCF
    JR module48_load_done
module48_loaded:
    LD A,4
    LD (ML48_FROM_FILE),A
    XOR A
module48_load_done:
    PUSH AF
    CALL module48_close_file
    POP AF
    RET
