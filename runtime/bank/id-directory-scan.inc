; IX=namespace -> DE:HL is a safe inclusive lower bound for live IDs.
; The common radix prefix proves all lower keys absent. This is not an
; iterator: callers must still look up each candidate and handle deletion.
; Empty namespaces return next_id. Window 5 and both index registers are
; preserved; no allocation and no pointer survives the restored mapping.
id_namespace_scan_begin:
    CALL mm_get5
    PUSH HL
    CALL id_load_header
    JR NC,id_scan_prefix
    CP MM_E_ABSENT
    JR NZ,id_scan_return
    LD L,(IX+4)
    LD H,(IX+5)
    LD E,(IX+6)
    LD D,(IX+7)
    XOR A
    JR id_scan_return
id_scan_prefix:
    LD A,(ID_START)
    LD B,A
    LD A,4
    SUB B
    LD B,A
    LD HL,ID_PREFIX
    JR Z,id_scan_load
    XOR A
id_scan_zero:
    LD (HL),A
    INC HL
    DJNZ id_scan_zero
id_scan_load:
    LD HL,(ID_PREFIX)
    LD DE,(ID_PREFIX+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,id_scan_ready
    INC HL
id_scan_ready:
    XOR A
id_scan_return:
    EX AF,AF'
    EXX
    POP HL
    CALL mm_map5
    EXX
    EX AF,AF'
    RET

; IX=root/namespace, DE:HL=inclusive key -> next existing key, or ABSENT/C.
; Read the radix tree afresh on every call: callers may delete the returned
; record or run callbacks before asking for its successor. Empty subtrees
; advance the corresponding key byte, so large holes cost tree work rather
; than a lookup for every missing integer. No heap allocation; IX/IY/window5
; preserved. Key FFFFFFFF is valid; callers finish when increment wraps.
id_directory_next:
    CALL id_temp_flush
    RET C
    LD (ID_KEY),HL
    LD (ID_KEY+2),DE
    CALL mm_get5
    PUSH HL
id_next_retry:
    CALL id_load_header
    JP C,id_scan_return
    LD A,(ID_START)
    OR A
    JR Z,id_next_prefix_ready
    LD B,A
    LD HL,ID_KEY+3
    LD DE,ID_PREFIX+3
id_next_prefix_byte:
    LD A,(DE)
    CP (HL)
    JP C,id_next_absent
    JR NZ,id_next_adopt_prefix
    DEC HL
    DEC DE
    DJNZ id_next_prefix_byte
    JR id_next_prefix_ready
id_next_adopt_prefix:
    LD HL,ID_PREFIX
    LD DE,ID_KEY
    LD BC,4
    LDIR
    LD A,(ID_START)
    LD B,A
    LD A,4
    SUB B
    LD B,A
    JR Z,id_next_prefix_ready
    LD HL,ID_KEY
    XOR A
id_next_adopt_zero:
    LD (HL),A
    INC HL
    DJNZ id_next_adopt_zero
id_next_prefix_ready:
    LD A,(ID_START)
    LD (ID_DEPTH),A
id_next_walk:
    LD HL,(ID_BLOCK)
    LD A,H
    AND L
    CP 255
    JR Z,id_next_empty_child
    LD A,(ID_DEPTH)
    CP 4
    JR Z,id_next_found
    CALL mm_map5
    LD A,(ID_DEPTH)
    LD B,A
    LD A,3
    SUB B
    LD L,A
    LD H,0
    LD DE,ID_KEY
    ADD HL,DE
    LD L,(HL)
    LD H,0
    ADD HL,HL
    ADD HL,HL
    LD DE,(ID_BLOCK+2)
    ADD HL,DE
    LD DE,MM_WINDOW
    ADD HL,DE
    LD DE,ID_BLOCK
    LD BC,4
    LDIR
    LD HL,ID_DEPTH
    INC (HL)
    JR id_next_walk
id_next_empty_child:
    LD A,(ID_DEPTH)
    LD B,A
    LD A,(ID_START)
    CP B
    JR Z,id_next_absent
    LD A,4
    SUB B
    LD C,A
    LD B,A
    LD HL,ID_KEY
    OR A
    JR Z,id_next_increment
    XOR A
id_next_reset_lower:
    LD (HL),A
    INC HL
    DJNZ id_next_reset_lower
id_next_increment:
    INC (HL)
    JP NZ,id_next_retry
    INC HL
    INC C
    LD A,C
    CP 4
    JR C,id_next_increment
id_next_absent:
    LD A,MM_E_ABSENT
    SCF
    JP id_scan_return
id_next_found:
    LD HL,(ID_KEY)
    LD DE,(ID_KEY+2)
    XOR A
    JP id_scan_return
