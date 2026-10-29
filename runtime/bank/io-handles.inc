; Runtime handle resolution. The operand stack owns argument values. LEFT
; temporarily owns a newly created GV; RECORD_TEMP owns an unpublished IO.
I46_TARGET EQU 0xCF20
I46_GLOB EQU 0xCF24
I46_IO EQU 0xCF28
I46_GP EQU 0xCF2C
I46_CREATE EQU 0xCF30
I46_ERRNO EQU 0xCF31
I46_RANGE EQU 0xCF40
I46_BUFFER EQU 0xCF4C
I46_LENGTH EQU 0xCF50
I46_DONE EQU 0xCF54
I46_OFFSET EQU 0xCF58
I46_CHUNK EQU 0xCF5C
I46_WHENCE EQU 0xCF5E
I46_SIGN EQU 0xCF5F
I46_TEMP EQU 0xCF60
I46_NAME EQU 0xCF64
I46_PRINT_RESUMED EQU 0xCF6B

; A=1 allows vivification. Return borrowed IO in DE:HL (0 if absent).
io46_handle:
    LD (I46_CREATE),A
    PUSH DE
    PUSH HL
    LD HL,0
    LD (I46_GLOB),HL
    LD (I46_GLOB+2),HL
    LD (I46_UNDEF),HL
    POP HL
    POP DE
    XOR A
    CALL alias32_resolve
    RET C
    LD (I46_TARGET),HL
    LD (I46_TARGET+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    OR A
    JR NZ,io46_handle_present
    LD A,1
    LD (I46_UNDEF),A
    LD A,(I46_CREATE)
    OR A
    JP Z,io46_absent
    CALL io46_anonymous
    RET C
    CALL sv32_make_rv
    RET C
    LD (X32_RECORD_TEMP),HL
    LD (X32_RECORD_TEMP+2),DE
    LD (V32_SOURCE_ID),HL
    LD (V32_SOURCE_ID+2),DE
    LD HL,(I46_TARGET)
    LD DE,(I46_TARGET+2)
    CALL sv32_assign
    RET C
    LD HL,X32_RECORD_TEMP
    CALL sv32_clear_owner
    RET C
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    LD (I46_TARGET),HL
    LD (I46_TARGET+2),DE
    CALL sv32_view
io46_handle_present:
    CP V32_RV
    JR NZ,io46_handle_direct
    CALL sv32_payload_id
    LD (I46_TARGET),HL
    LD (I46_TARGET+2),DE
    CALL sv32_view
    RET C
io46_handle_direct:
    LD A,(HL)
    CP V32_IO
    JR Z,io46_handle_io
    CP V32_GV
    JR Z,io46_gv_ready
    LD HL,X32_OP+24
    LD DE,NS32_PREFIX
    LD BC,4
    LDIR
    LD HL,(I46_TARGET)
    LD DE,(I46_TARGET+2)
    LD A,(I46_CREATE)
    LD B,A
    LD A,42
    CALL symbolref32_lookup
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,io46_absent
    LD (I46_TARGET),HL
    LD (I46_TARGET+2),DE
io46_gv_ready:
    LD HL,I46_TARGET
    LD DE,I46_GLOB
    LD BC,4
    LDIR
    LD HL,(I46_GLOB)
    LD DE,(I46_GLOB+2)
    CALL sv32_view
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    LD (I46_GP),HL
    LD (I46_GP+2),DE
    CALL io46_slot_index
    CALL av32_get
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,io46_handle_result
    CALL io49_gv_is_argv
    RET C
    OR A
    JR NZ,io49_create_handle
    LD A,(I46_CREATE)
    OR A
    JR Z,io46_absent
io49_create_handle:
    CALL io46_new
    RET C
    LD (X32_RECORD_TEMP),HL
    LD (X32_RECORD_TEMP+2),DE
    LD (I46_IO),HL
    LD (I46_IO+2),DE
    CALL io46_file_class
    RET C
    CALL io49_mark_argv
    RET C
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    CALL io46_slot_index
    LD HL,(I46_GP)
    LD DE,(I46_GP+2)
    CALL av32_set
    RET C
    LD HL,X32_RECORD_TEMP
    CALL sv32_clear_owner
    RET C
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    RET
io46_handle_io:
    LD HL,(I46_TARGET)
    LD DE,(I46_TARGET+2)
io46_handle_result:
    LD (I46_IO),HL
    LD (I46_IO+2),DE
    XOR A
    RET
io46_absent:
    LD HL,0
    LD DE,0
    JR io46_handle_result
io46_slot_index:
    PUSH DE
    PUSH HL
    LD HL,4
    LD (A32_INDEX),HL
    LD HL,0
    LD (A32_INDEX+2),HL
    POP HL
    POP DE
    RET

; Build an unregistered GV: using a lexical handle must not create a
; package symbol. The first OP's binding supplies its lexical name.
io46_anonymous:
    LD HL,(X32_OP+8)
    LD DE,(X32_OP+10)
    CALL op32_view
    RET C
    LD A,(HL)
    CP 3
    JR Z,io46_binding_name
    CP 4
    JR Z,io46_binding_name
    CP 5
    JR Z,io46_binding_name
    LD HL,io46_anonymous_name
    LD DE,S32_BYTES
    LD BC,10
    LDIR
    LD HL,10
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    CALL sv32_view
    CALL sv32_payload_id
    JR io46_name_ready
io46_binding_name:
    LD DE,16
    ADD HL,DE
    CALL named32_read_id
    CALL binding32_read
    RET C
    LD HL,(B32_CACHE)
    LD DE,(B32_CACHE+2)
io46_name_ready:
    CALL sv32_make_pv
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    PUSH DE
    PUSH HL
    LD HL,X32_OP+24
    LD DE,NS32_PREFIX
    LD BC,4
    LDIR
    POP HL
    POP DE
    LD A,132
    CALL namespace32_name
    RET C
    LD (X32_RECORD_TEMP),HL
    LD (X32_RECORD_TEMP+2),DE
    CALL sv32_view
    CALL sv32_payload_id
    LD (GS32_INPUT_KEY),HL
    LD (GS32_INPUT_KEY+2),DE
    CALL buf_length
    RET C
    LD (GS32_LENGTH),HL
    LD (GS32_LENGTH+2),DE
    LD HL,0
    LD (GS32_OFFSET),HL
    LD (GS32_OFFSET+2),HL
    CALL global42_create_record
    JR C,io46_anonymous_failed
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    RET C
    LD HL,X32_RECORD_TEMP
    CALL sv32_clear_owner
    RET C
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    RET C
    LD HL,(GS32_GV)
    LD DE,(GS32_GV+2)
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    CALL sv32_view
    INC HL
    SET 0,(HL)
    LD HL,0
    LD (GS32_GV),HL
    LD (GS32_GV+2),HL
    CALL global32_clear
    RET C
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    RET
io46_anonymous_failed:
    PUSH AF
    CALL global32_clear
    POP AF
    RET
io46_anonymous_name:
    DB "__ANONIO__"

; Capture a PV's buffer/start/length in the common range.
io46_range:
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,I46_RANGE
    LD BC,12
    LDIR
    XOR A
    RET
; Copy the range to a temporary BUF so an entire <=4096-byte path is
; contiguous, independent of its original slice/page boundaries.
io46_contiguous:
    LD HL,(I46_RANGE+10)
    LD A,H
    OR L
    JP NZ,mm_range
    LD HL,(I46_RANGE+8)
    LD DE,4097
    OR A
    SBC HL,DE
    JP NC,mm_range
    LD HL,(I46_RANGE+8)
    LD A,H
    OR L
    JR NZ,io46_contiguous_allocate
    INC L
io46_contiguous_allocate:
    LD DE,0
    CALL buf_new
    RET C
    LD (I46_BUFFER),HL
    LD (I46_BUFFER+2),DE
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    LD HL,0
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    LD HL,I46_RANGE
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD HL,I46_RANGE+4
    LD DE,BF_SRC_POS
    LD BC,4
    LDIR
    LD HL,I46_RANGE+8
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    CALL buf_copy
    JR C,io46_contiguous_failed
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    LD HL,(I46_BUFFER)
    LD DE,(I46_BUFFER+2)
    CALL buf_page
    JR C,io46_contiguous_failed
    LD A,L
    OUT (0x8C),A
    LD A,H
    OUT (0x8D),A
    LD HL,0x6000
    ADD HL,DE
    LD (IO46_POINTER),HL
    LD HL,(I46_RANGE+8)
    LD (IO46_COUNT),HL
    XOR A
    RET
io46_contiguous_failed:
    PUSH AF
    CALL io46_release_buffer
    POP AF
    RET
io46_release_buffer:
    LD HL,(I46_BUFFER)
    LD DE,(I46_BUFFER+2)
    CALL buf_release
    PUSH AF
    LD HL,0
    LD (I46_BUFFER),HL
    LD (I46_BUFFER+2),HL
    POP AF
    RET

; The real Perl IO slot is blessed into IO::File. This is class metadata,
; not a substitute implementation of IO::File methods.
io46_file_class:
    LD HL,io46_class_name
    LD DE,S32_BYTES
    LD BC,8
    LDIR
    LD HL,8
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (X32_RESULT),HL
    LD (X32_RESULT+2),DE
    CALL sv32_view
    CALL sv32_payload_id
    LD (I46_NAME),HL
    LD (I46_NAME+2),DE
    CALL buf_retain
    RET C
    LD HL,(I46_NAME)
    LD DE,(I46_NAME+2)
    PUSH DE
    PUSH HL
    LD HL,(I46_IO)
    LD DE,(I46_IO+2)
    CALL sv32_view
    LD DE,24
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
    LD A,1
    LD (DG35_NEEDED),A
    LD HL,X32_RESULT
    JP sv32_clear_owner
io46_class_name:
    DB "IO::File"
