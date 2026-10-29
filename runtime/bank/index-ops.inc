; INDEX searches the first byte with CPIR inside one mapped page, then
; verifies the complete candidate using the checked buffer-range comparator.
; Language offsets/results use the M39 numeric representation; source
; positions and the last candidate are full u32 byte positions. Window 6 is restored on
; every return, including allocation, type and range failures.
X32_INDEX_HAY EQU 0xC148
X32_INDEX_NEEDLE EQU 0xC154
X32_INDEX_POSITION EQU 0xC160
X32_INDEX_LIMIT EQU 0xC164
X32_INDEX_PAGE_OFFSET EQU 0xC168
X32_INDEX_CHUNK EQU 0xC16A
X32_INDEX_BYTE EQU 0xC16C
X32_INDEX_REMAIN EQU 0xC170
X32_INDEX_POINTER EQU 0xC174

; A=small argument ordinal, returns a borrowed SV from the fixed range.
run32_string_arg:
    LD E,A
    LD D,0
    LD HL,(X32_START)
    ADD HL,DE
    LD (A32_INDEX),HL
    LD HL,(X32_START+2)
    LD DE,0
    ADC HL,DE
    LD (A32_INDEX+2),HL
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    JP av32_get
run32_string_return:
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    LD HL,X32_START
    LD DE,ST32_COUNT
    LD BC,4
    LDIR
    CALL run32_floor
    CALL stack32_truncate
    RET C
    LD HL,(X32_RESULT)
    LD DE,(X32_RESULT+2)
    JP run32_push_owned
run32_string_number:
    LD B,H
    LD C,L
    CALL sv32_make_iv
    RET C
    JP run32_string_return

run32_index:
    IN A,(0x8C)
    LD L,A
    IN A,(0x8D)
    LD H,A
    PUSH HL
    CALL run32_index_inner
    PUSH AF
    POP BC
    POP HL
    LD A,L
    OUT (0x8C),A
    LD A,H
    OUT (0x8D),A
    PUSH BC
    POP AF
    RET
run32_index_inner:
    LD HL,(X32_OP+18)
    LD A,H
    OR L
    JP NZ,run32_join_arguments
    LD HL,(X32_OP+16)
    LD A,H
    OR A
    JP NZ,run32_join_arguments
    LD A,L
    CP 2
    JP C,run32_join_arguments
    CP 4
    JP NC,run32_join_arguments
    CALL run32_fixed_range
    RET C
    XOR A
    CALL run32_string_arg
    RET C
    CALL scalar32_string
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    LD A,1
    CALL run32_string_arg
    RET C
    CALL scalar32_string
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    CALL unicode51_index_prepare
    RET C
    LD HL,0
    LD (X32_INDEX_POSITION),HL
    LD (X32_INDEX_POSITION+2),HL
    LD A,(X32_OP+16)
    CP 3
    JR Z,run51_index_argument
    LD A,(X32_OP+2)
    AND 1
    JR Z,run32_index_clamp
    LD HL,65535
    LD (X32_INDEX_POSITION),HL
    LD (X32_INDEX_POSITION+2),HL
    JR run32_index_clamp
run51_index_argument:
    LD A,2
    CALL run32_string_arg
    RET C
    CALL n39_magnitude32
    RET C
    OR A
    JR Z,run51_index_positive
    LD A,(X32_OP+2)
    AND 1
    JP NZ,run32_index_missing
    JR run32_index_clamp
run51_index_positive:
    LD (X32_INDEX_POSITION),HL
    LD (X32_INDEX_POSITION+2),DE
run32_index_clamp:
    CALL unicode51_index_offset
    RET C
    LD HL,(X32_INDEX_HAY+8)
    LD DE,(X32_INDEX_POSITION)
    OR A
    SBC HL,DE
    LD HL,(X32_INDEX_HAY+10)
    LD DE,(X32_INDEX_POSITION+2)
    SBC HL,DE
    JR NC,run32_index_empty
    LD HL,X32_INDEX_HAY+8
    LD DE,X32_INDEX_POSITION
    LD BC,4
    LDIR
run32_index_empty:
    LD HL,(X32_INDEX_NEEDLE+8)
    LD DE,(X32_INDEX_NEEDLE+10)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,unicode51_index_return
    LD HL,(X32_INDEX_HAY+8)
    LD BC,(X32_INDEX_NEEDLE+8)
    OR A
    SBC HL,BC
    LD (X32_INDEX_LIMIT),HL
    LD HL,(X32_INDEX_HAY+10)
    LD BC,(X32_INDEX_NEEDLE+10)
    SBC HL,BC
    JP C,run32_index_missing
    LD (X32_INDEX_LIMIT+2),HL
    CALL unicode51_index_reverse_limit
    RET C
    LD HL,X32_INDEX_NEEDLE+4
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(X32_INDEX_NEEDLE)
    LD DE,(X32_INDEX_NEEDLE+2)
    CALL run32_index_page
    RET C
    LD A,(HL)
    LD (X32_INDEX_BYTE),A
run32_index_next:
    LD HL,(X32_INDEX_LIMIT)
    LD BC,(X32_INDEX_POSITION)
    OR A
    SBC HL,BC
    LD (X32_INDEX_REMAIN),HL
    LD HL,(X32_INDEX_LIMIT+2)
    LD BC,(X32_INDEX_POSITION+2)
    SBC HL,BC
    JP C,run32_index_missing
    LD (X32_INDEX_REMAIN+2),HL
    LD HL,(X32_INDEX_HAY+4)
    LD DE,(X32_INDEX_POSITION)
    ADD HL,DE
    LD (BF_POS),HL
    LD HL,(X32_INDEX_HAY+6)
    LD DE,(X32_INDEX_POSITION+2)
    ADC HL,DE
    JP C,mm_range
    LD (BF_POS+2),HL
    LD HL,(X32_INDEX_HAY)
    LD DE,(X32_INDEX_HAY+2)
    CALL run32_index_page
    RET C
    LD (X32_INDEX_POINTER),HL
    LD HL,4096
    LD DE,(X32_INDEX_PAGE_OFFSET)
    OR A
    SBC HL,DE
    LD (X32_INDEX_CHUNK),HL
    LD HL,(X32_INDEX_REMAIN+2)
    LD A,H
    OR L
    JR NZ,run32_index_scan
    LD HL,(X32_INDEX_REMAIN)
    LD DE,(X32_INDEX_CHUNK)
    OR A
    SBC HL,DE
    JR NC,run32_index_scan
    LD HL,(X32_INDEX_REMAIN)
    INC HL
    LD (X32_INDEX_CHUNK),HL
run32_index_scan:
    LD BC,(X32_INDEX_CHUNK)
    LD HL,(X32_INDEX_POINTER)
    LD A,(X32_INDEX_BYTE)
    CPIR
    PUSH AF
    LD HL,(X32_INDEX_CHUNK)
    OR A
    SBC HL,BC
    EX DE,HL
    LD HL,(X32_INDEX_POSITION)
    ADD HL,DE
    LD (X32_INDEX_POSITION),HL
    LD HL,(X32_INDEX_POSITION+2)
    LD DE,0
    ADC HL,DE
    LD (X32_INDEX_POSITION+2),HL
    POP AF
    JR NZ,run32_index_next
    ; CPIR points just beyond the candidate. Move back by one full u32.
    LD HL,(X32_INDEX_POSITION)
    LD A,H
    OR L
    DEC HL
    LD (X32_INDEX_POSITION),HL
    JR NZ,run32_index_compare
    LD HL,(X32_INDEX_POSITION+2)
    DEC HL
    LD (X32_INDEX_POSITION+2),HL
run32_index_compare:
    LD HL,X32_INDEX_HAY
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,(X32_INDEX_HAY+4)
    LD DE,(X32_INDEX_POSITION)
    ADD HL,DE
    LD (BF_SRC_POS),HL
    LD HL,(X32_INDEX_HAY+6)
    LD DE,(X32_INDEX_POSITION+2)
    ADC HL,DE
    LD (BF_SRC_POS+2),HL
    LD HL,X32_INDEX_NEEDLE
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,X32_INDEX_NEEDLE+4
    LD DE,BF_DST_POS
    LD BC,4
    LDIR
    LD HL,X32_INDEX_NEEDLE+8
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL buf_compare
    RET C
    OR A
    JR Z,run32_index_found
run51_index_continue:
    LD HL,X32_INDEX_POSITION
    CALL run32_inc_cell
    RET C
    JP run32_index_next
run32_index_found:
    JP unicode51_index_found
run51_index_number:
    CALL n39_from_u32
    CALL n39_make
    RET C
    JP run32_string_return
run32_index_missing:
    JP unicode51_index_missing
run32_index_page:
    CALL buf_page
    RET C
    LD A,L
    OUT (0x8C),A
    LD A,H
    OUT (0x8D),A
    LD (X32_INDEX_PAGE_OFFSET),DE
    LD HL,0x6000
    ADD HL,DE
    XOR A
    RET
