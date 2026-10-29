F45_WRITE EQU 0x505B
F45_FILL EQU 0x505C
; Read the current inode and discard cached links if another open truncated it.
fs45_file:
    LD A,(IX+8)
    OR A
    JP Z,fs45_ebadf
    PUSH IX
    POP HL
    LD DE,F45_CUR
    CALL fs45_copy4
    CALL fs45_readnode
    RET C
    LD A,(F45_NODE)
    CP 1
    JP NZ,fs45_eio
    PUSH IX
    POP HL
    LD BC,20
    ADD HL,BC
    LD DE,F45_NODE+20
    CALL fs45_compare
    JR Z,fs45_file_size
    PUSH IX
    POP HL
    LD BC,12
    ADD HL,BC
    CALL fs45_zero4
    PUSH IX
    POP DE
    LD HL,20
    ADD HL,DE
    EX DE,HL
    LD HL,F45_NODE+20
    CALL fs45_copy4
fs45_file_size:
    LD HL,F45_NODE+16
    LD DE,F45_SIZE
    JP fs45_copy4
fs45_position:
    PUSH IX
    POP HL
    LD BC,4
    ADD HL,BC
    LD DE,F45_POS
    JP fs45_copy4
; DE:HL absolute byte position; no truncation of wider Perl values occurs here.
fs45_seek:
    LD A,(IX+8)
    OR A
    JP Z,fs45_ebadf
    LD (IX+4),L
    LD (IX+5),H
    LD (IX+6),E
    LD (IX+7),D
    XOR A
    RET
fs45_length:
    CALL fs45_file
    RET C
    LD HL,F45_SIZE
    JP fs45_load4
; Cache fields +12=current block, +16=logical start, +20=truncate generation.
; Find F45_POS; WRITE permits extending the chain, reading never does.
fs45_find:
    CALL fs45_budget
    PUSH IX
    POP HL
    LD BC,12
    ADD HL,BC
    LD DE,F45_CHAIN
    CALL fs45_copy4
    LD DE,F45_PREV
    CALL fs45_copy4
    LD HL,F45_CHAIN
    CALL fs45_iszero
    JR Z,fs45_find_start
    LD HL,F45_POS
    LD DE,F45_PREV
    CALL fs45_compare
    JR NC,fs45_find_loop
fs45_find_start:
    LD HL,F45_NODE+12
    LD DE,F45_CHAIN
    CALL fs45_copy4
    LD HL,F45_PREV
    CALL fs45_zero4
fs45_find_loop:
    LD HL,F45_CHAIN
    CALL fs45_iszero
    JR NZ,fs45_find_read
    LD A,(F45_WRITE)
    OR A
    JP Z,fs45_eio
    CALL fs45_extend
    RET C
fs45_find_read:
    CALL fs45_readdata
    RET C
    LD HL,(F45_POS)
    LD DE,(F45_PREV)
    OR A
    SBC HL,DE
    LD (F45_OFFSET),HL
    LD HL,(F45_POS+2)
    LD DE,(F45_PREV+2)
    SBC HL,DE
    LD A,H
    OR L
    JR NZ,fs45_find_advance
    LD HL,(F45_OFFSET)
    LD DE,496
    OR A
    SBC HL,DE
    JR C,fs45_find_ready
fs45_find_advance:
    ; Keep the old block for linking when its successor does not exist.
    LD HL,F45_CHAIN
    LD DE,F45_TARGET
    CALL fs45_copy4
    LD HL,F45_DATA+4
    LD DE,F45_CHAIN
    CALL fs45_copy4
    LD HL,(F45_PREV)
    LD DE,496
    ADD HL,DE
    LD (F45_PREV),HL
    LD HL,(F45_PREV+2)
    LD DE,0
    ADC HL,DE
    LD (F45_PREV+2),HL
    JP C,fs45_eio
    JR fs45_find_loop
fs45_find_ready:
    PUSH IX
    POP DE
    LD HL,12
    ADD HL,DE
    EX DE,HL
    LD HL,F45_CHAIN
    CALL fs45_copy4
    LD HL,F45_PREV
    CALL fs45_copy4
    XOR A
    RET
; A missing block is published only after its owner/header have been written.
fs45_extend:
    LD A,3
    CALL fs45_allocate
    RET C
    LD HL,F45_CUR
    LD DE,F45_DATA+8
    CALL fs45_copy4
    LD HL,F45_NEW
    CALL fs45_load4
    LD BC,F45_DATA
    CALL fs45_writeblock
    RET C
    LD HL,F45_PREV
    CALL fs45_iszero
    JR Z,fs45_extend_first
    LD HL,F45_TARGET
    LD DE,F45_CHAIN
    CALL fs45_copy4
    CALL fs45_readdata
    RET C
    LD HL,F45_NEW
    LD DE,F45_DATA+4
    CALL fs45_copy4
    LD HL,F45_TARGET
    CALL fs45_load4
    LD BC,F45_DATA
    CALL fs45_writeblock
    RET C
    JR fs45_extend_done
fs45_extend_first:
    LD HL,F45_NEW
    LD DE,F45_NODE+12
    CALL fs45_copy4
    CALL fs45_writenode
    RET C
fs45_extend_done:
    LD HL,F45_NEW
    LD DE,F45_CHAIN
    CALL fs45_copy4
    XOR A
    RET
; Choose min(WANT, remaining block). The call may shorten it further at EOF.
fs45_chunk:
    LD HL,496
    LD DE,(F45_OFFSET)
    OR A
    SBC HL,DE
    LD DE,(F45_WANT)
    OR A
    SBC HL,DE
    JR NC,fs45_chunk_want
    ADD HL,DE
    JR fs45_chunk_store
fs45_chunk_want:
    EX DE,HL
fs45_chunk_store:
    LD (F45_CHUNK),HL
    RET
fs45_success:
    LD BC,(F45_DONE)
    XOR A
    RET
fs45_failed:
    LD BC,(F45_DONE)
    SCF
    RET
; Advance position and completed count after a user-data transfer.
fs45_progress:
    LD HL,(F45_CHUNK)
    LD DE,(F45_DONE)
    ADD HL,DE
    LD (F45_DONE),HL
    LD HL,(F45_PTR)
    LD DE,(F45_CHUNK)
    ADD HL,DE
    LD (F45_PTR),HL
    LD HL,(F45_WANT)
    OR A
    SBC HL,DE
    LD (F45_WANT),HL
    CALL fs45_advance_pos
    LD HL,F45_POS
    PUSH IX
    POP DE
    INC DE
    INC DE
    INC DE
    INC DE
    JP fs45_copy4
fs45_advance_pos:
    LD HL,(F45_POS)
    LD DE,(F45_CHUNK)
    ADD HL,DE
    LD (F45_POS),HL
    LD HL,(F45_POS+2)
    LD DE,0
    ADC HL,DE
    LD (F45_POS+2),HL
    RET
fs45_request:
    LD (F45_PTR),HL
    LD (F45_WANT),BC
    LD HL,0
    LD (F45_DONE),HL
    LD A,B
    CP 16
    JR C,fs45_request_valid
    JP NZ,fs45_einval
    LD A,C
    OR A
    JP NZ,fs45_einval
fs45_request_valid:
    XOR A
    RET
; IX description, HL buffer, BC count <=4096. CF/A=errno, BC=bytes completed.
fs45_read:
    CALL fs45_request
    JP C,fs45_failed
fs45_read_start:
    LD A,(IX+8)
    AND 1
    JR NZ,fs45_read_valid
    CALL fs45_ebadf
    JP fs45_failed
fs45_read_invalid:
    CALL fs45_einval
    JP fs45_failed
fs45_read_valid:
    CALL fs45_file
    JP C,fs45_failed
    CALL fs45_position
    XOR A
    LD (F45_WRITE),A
fs45_read_loop:
    LD HL,(F45_WANT)
    LD A,H
    OR L
    JP Z,fs45_success
    LD HL,F45_POS
    LD DE,F45_SIZE
    CALL fs45_compare
    JP NC,fs45_success
    CALL fs45_find
    JP C,fs45_failed
    CALL fs45_chunk
    LD HL,(F45_SIZE)
    LD DE,(F45_POS)
    OR A
    SBC HL,DE
    LD (F45_END),HL
    LD HL,(F45_SIZE+2)
    LD DE,(F45_POS+2)
    SBC HL,DE
    LD A,H
    OR L
    JR NZ,fs45_read_copy
    LD HL,(F45_END)
    LD DE,(F45_CHUNK)
    OR A
    SBC HL,DE
    JR NC,fs45_read_copy
    LD HL,(F45_END)
    LD (F45_CHUNK),HL
fs45_read_copy:
    LD HL,(F45_OFFSET)
    LD DE,F45_DATA+16
    ADD HL,DE
    LD DE,(F45_PTR)
    LD BC,(F45_CHUNK)
    LDIR
    CALL fs45_progress
    JR fs45_read_loop
fs45_write:
    CALL fs45_request
    JP C,fs45_failed
fs45_write_start:
    LD A,(IX+8)
    AND 2
    JR NZ,fs45_write_valid
    CALL fs45_ebadf
    JP fs45_failed
fs45_write_valid:
    CALL fs45_writable
    JP C,fs45_failed
    CALL fs45_file
    JP C,fs45_failed
    LD A,(IX+8)
    AND 16
    JR Z,fs45_write_position
    LD HL,F45_SIZE
    CALL fs45_load4
    CALL fs45_seek
fs45_write_position:
    CALL fs45_position
    LD HL,(F45_POS)
    LD DE,(F45_WANT)
    ADD HL,DE
    LD HL,(F45_POS+2)
    LD DE,0
    ADC HL,DE
    JP C,fs45_read_invalid
    LD A,1
    LD (F45_WRITE),A
fs45_write_loop:
    LD HL,(F45_WANT)
    LD A,H
    OR L
    JP Z,fs45_success
    XOR A
    LD (F45_FILL),A
    CALL fs45_position
    LD HL,F45_POS
    LD DE,F45_SIZE
    CALL fs45_compare
    JR C,fs45_write_find
    JR Z,fs45_write_find
    LD A,1
    LD (F45_FILL),A
    LD HL,F45_SIZE
    LD DE,F45_POS
    CALL fs45_copy4
fs45_write_find:
    CALL fs45_find
    JP C,fs45_failed
    CALL fs45_chunk
    LD A,(F45_FILL)
    OR A
    JR Z,fs45_write_copy
    ; Fill up to min(block end, user position - file size), independent of WANT.
    LD HL,496
    LD DE,(F45_OFFSET)
    OR A
    SBC HL,DE
    LD (F45_CHUNK),HL
    LD L,(IX+4)
    LD H,(IX+5)
    LD DE,(F45_POS)
    OR A
    SBC HL,DE
    LD (F45_END),HL
    LD L,(IX+6)
    LD H,(IX+7)
    LD DE,(F45_POS+2)
    SBC HL,DE
    LD A,H
    OR L
    JR NZ,fs45_write_copy
    LD HL,(F45_END)
    LD DE,(F45_CHUNK)
    OR A
    SBC HL,DE
    JR NC,fs45_write_copy
    LD HL,(F45_END)
    LD (F45_CHUNK),HL
fs45_write_copy:
    LD HL,(F45_OFFSET)
    LD DE,F45_DATA+16
    ADD HL,DE
    EX DE,HL
    LD HL,(F45_PTR)
    LD A,(F45_FILL)
    OR A
    JR Z,fs45_write_bytes
    LD HL,F45_ZERO
fs45_write_bytes:
    LD BC,(F45_CHUNK)
    LDIR
    LD HL,F45_CHAIN
    CALL fs45_load4
    LD BC,F45_DATA
    CALL fs45_writeblock
    JP C,fs45_failed
    LD A,(F45_FILL)
    OR A
    JR NZ,fs45_write_fill_advance
    CALL fs45_progress
    JR fs45_write_length
fs45_write_fill_advance:
    CALL fs45_advance_pos
fs45_write_length:
    LD HL,F45_POS
    LD DE,F45_SIZE
    CALL fs45_compare
    JP C,fs45_write_loop
    JP Z,fs45_write_loop
    LD HL,F45_POS
    LD DE,F45_SIZE
    CALL fs45_copy4
    LD HL,F45_POS
    LD DE,F45_NODE+16
    CALL fs45_copy4
    CALL fs45_writenode
    JP C,fs45_failed
    JP fs45_write_loop
