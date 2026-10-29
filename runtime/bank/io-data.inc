; Stream kind 4 owns the immutable original source BUF in IO+20. Position
; is measured from the beginning of that source, like Perl's DATA handle.
io48_drop_data:
    LD HL,(IO46_ID)
    LD DE,(IO46_ID+2)
    CALL sv32_view
    RET C
    LD DE,20
    ADD HL,DE
    CALL glob35_take_id
    JP unit32_release_buffer
io48_data_dispatch:
    LD A,(IO46_FUNCTION)
    OR A
    JP Z,io46_open
    CP 1
    JP Z,io46_close
    BIT 0,(IX+8)
    JP Z,io47_bad_descriptor
    CP 3
    JP Z,io47_bad_descriptor
    CP 4
    JR Z,io48_data_seek
    LD HL,(IO46_ID)
    LD DE,(IO46_ID+2)
    CALL sv32_view
    RET C
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    LD (0x5910),HL
    LD (0x5912),DE
    CALL buf_length
    RET C
    LD A,(IO46_FUNCTION)
    CP 5
    RET Z
    CP 6
    JR Z,io48_data_fill
    JP io48_data_read
io48_data_seek:
    LD HL,IO46_POSITION
    LD DE,IO46_STATE+4
    LD BC,4
    LDIR
    XOR A
    RET
io48_data_fill:
    PUSH DE
    PUSH HL
    LD HL,IO46_STATE+64
    LD (IO46_POINTER),HL
    LD HL,512
    LD (IO46_COUNT),HL
    POP HL
    POP DE
    CALL io48_data_read
    RET C
    JP io47_fill_done
; DE:HL=source length. Workspace is private window 5, not Perl's C page.
io48_data_read:
    LD C,(IX+4)
    LD B,(IX+5)
    OR A
    SBC HL,BC
    PUSH HL
    EX DE,HL
    LD C,(IX+6)
    LD B,(IX+7)
    SBC HL,BC
    POP DE
    LD BC,0
    JR C,io48_data_read_done
    LD A,H
    OR L
    LD BC,(IO46_COUNT)
    JR NZ,io48_data_read_count
    EX DE,HL
    OR A
    SBC HL,BC
    JR NC,io48_data_read_count
    ADD HL,BC
    LD B,H
    LD C,L
io48_data_read_count:
    LD (0x5916),BC
    LD HL,(IO46_POINTER)
    LD (0x5914),HL
    LD HL,0
    LD (0x5918),HL
io48_data_read_next:
    LD BC,(0x5916)
    LD A,B
    OR C
    JR Z,io48_data_read_finish
    LD HL,IO46_STATE+4
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(0x5910)
    LD DE,(0x5912)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,4096
    OR A
    SBC HL,DE
    LD BC,(0x5916)
    OR A
    SBC HL,BC
    JR NC,io48_data_copy
    ADD HL,BC
    LD B,H
    LD C,L
io48_data_copy:
    PUSH BC
    LD HL,0xD000
    ADD HL,DE
    LD DE,(0x5914)
    LDIR
    LD (0x5914),DE
    POP BC
    CALL io47_advance_stream
    LD HL,(0x5918)
    ADD HL,BC
    LD (0x5918),HL
    LD HL,(0x5916)
    OR A
    SBC HL,BC
    LD (0x5916),HL
    JR io48_data_read_next
io48_data_read_finish:
    LD BC,(0x5918)
io48_data_read_done:
    XOR A
    RET
