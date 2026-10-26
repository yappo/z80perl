; Once a package GV is rebound, qualified dynamic names follow its actual
; HASH slots. Static OPs bypass this route and retain their compiled GV.
; The common path has one flag test; no package traversal before rebinding.
package42_changed:
    PUSH AF
    LD HL,(X32_TARGET)
    LD DE,(X32_TARGET+2)
    CALL sv32_view
    LD DE,20
    ADD HL,DE
    CALL named32_read_id
    PUSH DE
    PUSH HL
    CALL buf_length
    LD A,H
    OR L
    OR D
    OR E
    JR Z,package42_no_name
    LD A,H
    OR L
    DEC HL
    JR NZ,package42_last
    DEC DE
package42_last:
    LD (BF_POS),HL
    LD (BF_POS+2),DE
    POP HL
    POP DE
    CALL buf_page
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    LD A,(HL)
    CP 58
    JR NZ,package42_change_done
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    CALL sv32_view
    INC HL
    SET 4,(HL)
package42_change_done:
    POP AF
    RET
package42_no_name:
    POP HL
    POP DE
    JR package42_change_done

package42_route:
    LD HL,(GS32_TABLE)
    LD DE,(GS32_TABLE+2)
    CALL sv32_view
    RET C
    INC HL
    BIT 4,(HL)
    RET Z
    LD HL,PG32_TABLE
    LD B,32
package42_save:
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    PUSH DE
    DJNZ package42_save
    CALL package42_route_inner
    PUSH AF
    LD HL,PG32_PART
    CALL global32_clear_buffer
    LD HL,PG32_LOCAL
    CALL global32_clear_buffer
    LD HL,PG32_BUFFER
    CALL global32_clear_buffer
    POP AF
    EX AF,AF'
    LD HL,PG32_TABLE+63
    LD B,32
package42_restore:
    POP DE
    LD (HL),D
    DEC HL
    LD (HL),E
    DEC HL
    DJNZ package42_restore
    EX AF,AF'
    RET C
    LD HL,GS32_INPUT_KEY
    LD DE,H32_KEY
    LD BC,4
    LDIR
    XOR A
    RET
package42_route_inner:
    LD HL,0
    LD (PG32_PART),HL
    LD (PG32_PART+2),HL
    LD (PG32_LOCAL),HL
    LD (PG32_LOCAL+2),HL
    LD (PG32_BUFFER),HL
    LD (PG32_BUFFER+2),HL
    LD (PG32_PARENT),HL
    LD (PG32_PARENT+2),HL
    LD (PG32_LAST),HL
    LD HL,GS32_INPUT_KEY
    LD DE,PG32_FULL
    LD BC,4
    LDIR
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_length
    LD (PG32_LENGTH),HL
    LD (PG32_LENGTH+2),DE
    LD HL,GS32_OFFSET
    LD DE,PG32_SCAN
    LD BC,4
    LDIR
    LD HL,GS32_OFFSET
    LD DE,PG32_LIMIT
    LD BC,4
    LDIR
    LD HL,(GS32_TABLE)
    LD DE,(GS32_TABLE+2)
    CALL sv32_view
    LD DE,16
    ADD HL,DE
    CALL named32_read_id
    CALL package42_hash
    RET C
    LD (PG32_NEW),HL
    LD (PG32_NEW+2),DE
package42_scan:
    CALL package42_at_end
    JR Z,package42_compose
    CALL package32_read_byte
    RET C
    PUSH AF
    LD HL,PG32_SCAN
    CALL source32_increment
    POP AF
    CP 58
    JR Z,package42_colon
    XOR A
    LD (PG32_LAST),A
    JR package42_scan
package42_colon:
    LD A,(PG32_LAST)
    XOR 1
    LD (PG32_LAST),A
    JR NZ,package42_scan
    CALL package42_at_end
    JR Z,package42_compose
    LD HL,PG32_LIMIT
    LD DE,PG32_OFFSET
    LD BC,4
    LDIR
    LD HL,(PG32_SCAN)
    LD BC,(PG32_LIMIT)
    OR A
    SBC HL,BC
    LD (PG32_COUNT),HL
    LD HL,(PG32_SCAN+2)
    LD BC,(PG32_LIMIT+2)
    SBC HL,BC
    LD (PG32_COUNT+2),HL
    CALL package32_slice
    RET C
    LD (PG32_PART),HL
    LD (PG32_PART+2),DE
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD HL,(PG32_NEW)
    LD DE,(PG32_NEW+2)
    CALL hv32_raw_get
    RET C
    CALL package42_hash
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,package42_compose
    LD (PG32_NEW),HL
    LD (PG32_NEW+2),DE
    CALL sv32_view
    INC HL
    BIT 2,(HL)
    JR Z,package42_compose
    LD DE,11
    ADD HL,DE
    CALL named32_read_id
    LD (PG32_PARENT),HL
    LD (PG32_PARENT+2),DE
    LD HL,PG32_SCAN
    LD DE,PG32_SPLIT
    LD BC,4
    LDIR
    LD HL,PG32_SCAN
    LD DE,PG32_LIMIT
    LD BC,4
    LDIR
    LD HL,PG32_PART
    CALL global32_clear_buffer
    RET C
    JP package42_scan
package42_compose:
    LD HL,(PG32_PARENT)
    LD DE,(PG32_PARENT+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL buf_length
    RET C
    LD (PG32_OFFSET),HL
    LD (PG32_OFFSET+2),DE
    LD BC,(GS32_OFFSET)
    ADD HL,BC
    LD (PG32_LIMIT),HL
    EX DE,HL
    LD BC,0
    ADC HL,BC
    LD (PG32_LIMIT+2),HL
    LD HL,(PG32_LENGTH)
    LD BC,(PG32_SPLIT)
    OR A
    SBC HL,BC
    LD (PG32_COUNT),HL
    LD HL,(PG32_LENGTH+2)
    LD BC,(PG32_SPLIT+2)
    SBC HL,BC
    LD (PG32_COUNT+2),HL
    LD HL,(PG32_LIMIT)
    LD BC,(PG32_COUNT)
    ADD HL,BC
    EX DE,HL
    LD HL,(PG32_LIMIT+2)
    LD BC,(PG32_COUNT+2)
    ADC HL,BC
    JP C,buf_overflow
    EX DE,HL
    LD (PG32_LENGTH),HL
    LD (PG32_LENGTH+2),DE
    CALL buf_new
    RET C
    LD (PG32_LOCAL),HL
    LD (PG32_LOCAL+2),DE
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    LD HL,PG32_FULL
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,GS32_OFFSET
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    LD HL,0
    LD (BF_SRC_POS),HL
    LD (BF_SRC_POS+2),HL
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    CALL buf_copy
    RET C
    LD HL,PG32_PARENT
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,PG32_OFFSET
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    LD HL,GS32_OFFSET
    LD DE,BF_DST_POS
    LD BC,4
    LDIR
    CALL buf_copy
    RET C
    LD HL,PG32_FULL
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,PG32_SPLIT
    LD DE,BF_SRC_POS
    LD BC,4
    LDIR
    LD HL,PG32_LIMIT
    LD DE,BF_DST_POS
    LD BC,4
    LDIR
    LD HL,PG32_COUNT
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL buf_copy
    RET C
    LD HL,PG32_LOCAL
    LD DE,GS32_INPUT_KEY
    LD BC,4
    LDIR
    LD HL,0
    LD (PG32_LOCAL),HL
    LD (PG32_LOCAL+2),HL
    LD HL,(PG32_LENGTH)
    LD BC,(GS32_OFFSET)
    OR A
    SBC HL,BC
    LD (GS32_LENGTH),HL
    LD HL,(PG32_LENGTH+2)
    LD BC,(GS32_OFFSET+2)
    SBC HL,BC
    LD (GS32_LENGTH+2),HL
    XOR A
    RET
package42_at_end:
    LD HL,(PG32_SCAN)
    LD BC,(PG32_LENGTH)
    OR A
    SBC HL,BC
    RET NZ
    LD HL,(PG32_SCAN+2)
    LD BC,(PG32_LENGTH+2)
    SBC HL,BC
    RET
package42_hash:
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_GV
    JP NZ,av32_absent
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    PUSH DE
    PUSH HL
    LD HL,2
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    POP HL
    POP DE
    JP av32_get
