; Public machine roots occupy the remainder of the resident E page. The
; memory selector and input FIFO contain no compiler/allocation semantics.
M32_UNIT EQU 0xE790
M32_COMPILER EQU 0xE794
M32_EXECUTION EQU 0xE798
M32_SOURCE EQU 0xE79C
M32_NAME EQU 0xE7A0
M32_BUFFER EQU 0xE7A4
M32_POSITION EQU 0xE7A8
M32_NAME_LENGTH EQU 0xE7AC
M32_SOURCE_LENGTH EQU 0xE7B0
M32_INPUT_LENGTH EQU 0xE7B4
M32_WINDOW8 EQU 0xE7B8
M32_CHUNK EQU 0xE7BA
M32_ERROR EQU 0xE7BC
M32_PHASE EQU 0xE006
MM_E_INPUT EQU 36

; HL=installed RAM pages. First boot only; additional compilation must call
; the retained-context APIs instead of clearing these allocator namespaces.
machine32_boot:
    CALL machine32_start
    RET NC
    LD (M32_ERROR),A
    CALL machine32_diagnostic
    LD A,(M32_ERROR)
    SCF
    RET
machine32_start:
    PUSH HL
    LD HL,0xE000
    LD DE,0xE001
    LD BC,2047
    LD (HL),0
    LDIR
    LD HL,0x5038
    LD (0xE000),HL
    LD HL,23
    LD (0xE002),HL
    POP HL
    CALL mm_init
    RET C
    CALL mm_small_init
    RET C
    CALL buf_init
    RET C
    CALL vec_init
    RET C
    CALL sv32_init
    RET C
    CALL unit32_init
    RET C
    CALL exec32_init
    RET C
    CALL compile32_init
    RET C
    CALL input32_unit
    RET C
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    CALL compile32_new
    RET C
    LD (M32_COMPILER),HL
    LD (M32_COMPILER+2),DE
    CALL compile32_view
    RET C
    LD A,1
    CALL machine32_phase
    CALL compiler32_parse
    RET C
    LD A,2
    CALL machine32_phase
    LD HL,(M32_COMPILER)
    LD DE,(M32_COMPILER+2)
    CALL compile32_delete
    RET C
    LD HL,0
    LD (M32_COMPILER),HL
    LD (M32_COMPILER+2),HL
    LD HL,12
    CALL exec32_map
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    CALL exec32_new
    RET C
    LD (M32_EXECUTION),HL
    LD (M32_EXECUTION+2),DE
    LD A,3
    CALL machine32_phase
    LD HL,(M32_EXECUTION)
    LD DE,(M32_EXECUTION+2)
    CALL exec32_run
    RET C
    LD A,4
    CALL machine32_phase
    XOR A
    RET
machine32_phase:
    LD (M32_PHASE),A
    OUT (0xF5),A
    RET

; Read one software record: name length u32, source length u32, name bytes,
; source bytes. The unit takes the buffer owners only after all reads succeed.
input32_unit:
    LD HL,M32_NAME_LENGTH
    LD B,8
input32_header:
    CALL input32_byte
    RET C
    LD (HL),A
    INC HL
    DJNZ input32_header
    LD HL,(M32_NAME_LENGTH)
    LD DE,(M32_NAME_LENGTH+2)
    CALL input32_buffer
    RET C
    LD (M32_NAME),HL
    LD (M32_NAME+2),DE
    LD HL,(M32_SOURCE_LENGTH)
    LD DE,(M32_SOURCE_LENGTH+2)
    CALL input32_buffer
    JR C,input32_unit_failed
    LD (M32_SOURCE),HL
    LD (M32_SOURCE+2),DE
    CALL unit32_new
    JR C,input32_unit_failed
    LD (M32_UNIT),HL
    LD (M32_UNIT+2),DE
    CALL unit32_view
    RET C
    LD DE,24
    ADD HL,DE
    EX DE,HL
    LD HL,M32_SOURCE
    LD BC,8
    LDIR
    LD HL,0
    LD (M32_SOURCE),HL
    LD (M32_SOURCE+2),HL
    LD (M32_NAME),HL
    LD (M32_NAME+2),HL
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    XOR A
    RET
input32_unit_failed:
    LD (M32_ERROR),A
    LD HL,(M32_NAME)
    LD DE,(M32_NAME+2)
    CALL unit32_release_buffer
    LD HL,(M32_SOURCE)
    LD DE,(M32_SOURCE+2)
    CALL unit32_release_buffer
    LD HL,0
    LD (M32_NAME),HL
    LD (M32_NAME+2),HL
    LD (M32_SOURCE),HL
    LD (M32_SOURCE+2),HL
    LD A,(M32_ERROR)
    SCF
    RET
input32_byte:
    IN A,(0xE1)
    OR A
    JR Z,input32_eof
    IN A,(0xE0)
    OR A
    RET
input32_eof:
    LD A,MM_E_INPUT
    SCF
    RET

; DE:HL byte length -> owned buffer. Transfer a bounded physical chunk, then
; resolve the next page. The logical position is u32; HL is only a short view.
input32_buffer:
    LD (M32_INPUT_LENGTH),HL
    LD (M32_INPUT_LENGTH+2),DE
    CALL buf_new
    RET C
    LD (M32_BUFFER),HL
    LD (M32_BUFFER+2),DE
    LD HL,0
    LD (M32_POSITION),HL
    LD (M32_POSITION+2),HL
input32_buffer_next:
    LD HL,(M32_INPUT_LENGTH)
    LD DE,(M32_POSITION)
    OR A
    SBC HL,DE
    LD (M32_CHUNK),HL
    LD HL,(M32_INPUT_LENGTH+2)
    LD DE,(M32_POSITION+2)
    SBC HL,DE
    LD BC,(M32_CHUNK)
    LD A,H
    OR L
    OR B
    OR C
    JR Z,input32_buffer_done
    LD HL,M32_POSITION
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(M32_BUFFER)
    LD DE,(M32_BUFFER+2)
    CALL buf_page
    JR C,input32_buffer_failed
    ; Save the selected data page while reading the current window selector.
    PUSH HL
    IN A,(0x90)
    LD L,A
    IN A,(0x91)
    LD H,A
    LD (M32_WINDOW8),HL
    POP HL
    LD A,L
    OUT (0x90),A
    LD A,H
    OUT (0x91),A
    LD HL,4096
    OR A
    SBC HL,DE
    PUSH DE
    LD BC,(M32_INPUT_LENGTH+2)
    LD DE,(M32_POSITION+2)
    LD A,B
    CP D
    JR NZ,input32_chunk_ready
    LD A,C
    CP E
    JR NZ,input32_chunk_ready
    LD BC,(M32_CHUNK)
    OR A
    SBC HL,BC
    ADD HL,BC
    JR C,input32_chunk_ready
    LD H,B
    LD L,C
input32_chunk_ready:
    LD (M32_CHUNK),HL
    LD B,H
    LD C,L
    POP DE
    LD HL,0x8000
    ADD HL,DE
input32_buffer_byte:
    CALL input32_byte
    JR C,input32_chunk_failed
    LD (HL),A
    INC HL
    DEC BC
    LD A,B
    OR C
    JR NZ,input32_buffer_byte
    CALL input32_restore8
    LD HL,(M32_POSITION)
    LD DE,(M32_CHUNK)
    ADD HL,DE
    LD (M32_POSITION),HL
    JR NC,input32_buffer_next
    LD HL,(M32_POSITION+2)
    INC HL
    LD (M32_POSITION+2),HL
    JR input32_buffer_next
input32_chunk_failed:
    PUSH AF
    CALL input32_restore8
    POP AF
input32_buffer_failed:
    PUSH AF
    LD HL,(M32_BUFFER)
    LD DE,(M32_BUFFER+2)
    CALL buf_release
    POP AF
    RET
input32_restore8:
    LD HL,(M32_WINDOW8)
    LD A,L
    OUT (0x90),A
    LD A,H
    OUT (0x91),A
    RET
input32_buffer_done:
    LD HL,(M32_BUFFER)
    LD DE,(M32_BUFFER+2)
    XOR A
    RET
