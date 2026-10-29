; Compiler-side entry. IO and symbolic lookup need their own C scratch:
; never use them over the parser's inline stack at CE00..CFFF.
module48_source_data:
    PUSH AF
    ; Word lookahead may already have skipped the newline after __DATA__.
    ; Restore the token start before finding the end of its physical line.
    LD HL,CC32_LEX_START
    LD DE,CC32_POSITION
    LD BC,12
    LDIR
module48_data_line:
    CALL source32_take
    JR NC,module48_data_byte
    OR A
    JR NZ,module48_data_line_error
    JR module48_data_endline
module48_data_byte:
    CP 10
    JR NZ,module48_data_line
module48_data_endline:
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    CALL unit32_view
    JR C,module48_data_line_error
    LD DE,40
    ADD HL,DE
    LD B,(HL)
    POP AF
    BIT 1,B
    JP NZ,module32_source_end
    CP 253
    JR NZ,module48_data_current_package
    BIT 0,B
    JP NZ,module32_source_end
    LD DE,0
    LD HL,0
    JR module48_data_prefix
module48_data_current_package:
    LD HL,(NS32_PREFIX)
    LD DE,(NS32_PREFIX+2)
module48_data_prefix:
    PUSH DE
    PUSH HL
    LD HL,(CC32_SOURCE)
    LD DE,(CC32_SOURCE+2)
    PUSH DE
    PUSH HL
    LD HL,(CC32_POSITION)
    LD DE,(CC32_POSITION+2)
    PUSH DE
    PUSH HL
    LD HL,(CC32_UNIT_ID)
    LD DE,(CC32_UNIT_ID+2)
    PUSH DE
    PUSH HL
    CALL exec32_mapping
    PUSH HL
    CALL module32_ensure
    JR C,module48_data_restore
    LD HL,2
    ADD HL,SP
    LD DE,DA48_ARGS
    LD BC,16
    LDIR
    CALL module48_install_data
module48_data_restore:
    PUSH AF
    POP BC
    POP HL
    CALL exec32_map
    PUSH BC
    POP AF
    EX AF,AF'
    POP BC
    POP BC
    POP BC
    POP BC
    POP BC
    POP BC
    POP BC
    POP BC
    EX AF,AF'
    JP C,parser32_failed
    JP module32_source_end
module48_data_line_error:
    POP BC
    JP parser32_failed

; Module-control page scratch. Arguments are borrowed from the compiler.
DA48_ARGS EQU 0xC280
DA48_NAME EQU 0xC290
DA48_IO EQU 0xC294
DA48_GV EQU 0xC298
module48_install_data:
    LD HL,M32_GLOBAL
    LD DE,X32_GLOBAL_ID
    LD BC,4
    LDIR
    LD HL,DA48_ARGS+12
    LD DE,NS32_PREFIX
    LD BC,4
    LDIR
    LD HL,module48_data_name
    LD DE,S32_BYTES
    LD BC,4
    LDIR
    LD HL,4
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (DA48_NAME),HL
    LD (DA48_NAME+2),DE
    CALL scalar32_string
    JR C,module48_data_cleanup
    LD (SR32_NAME),HL
    LD (SR32_NAME+2),DE
    LD A,42
    LD (SR32_SIGIL),A
    LD A,1
    LD (SR32_CREATE),A
    ; This package was already declared by the compiler. Only normalize
    ; the DATA name; X32_UNIT_ID overlaps the module catalogue at C000.
    CALL symbolref32_normalize
    JR C,module48_data_cleanup
    LD (DA48_GV),HL
    LD (DA48_GV+2),DE
    CALL io46_new
    JR C,module48_data_cleanup
    LD (DA48_IO),HL
    LD (DA48_IO+2),DE
    LD (I46_IO),HL
    LD (I46_IO+2),DE
    CALL io46_file_class
    JR C,module48_data_cleanup
    LD HL,(DA48_ARGS+8)
    LD DE,(DA48_ARGS+10)
    CALL buf_retain
    JR C,module48_data_cleanup
    LD HL,(DA48_IO)
    LD DE,(DA48_IO+2)
    CALL sv32_view
    LD DE,20
    ADD HL,DE
    EX DE,HL
    LD HL,DA48_ARGS+8
    LD BC,4
    LDIR
    CALL io47_pointer
    JR C,module48_data_cleanup
    PUSH HL
    LD DE,4
    ADD HL,DE
    EX DE,HL
    LD HL,DA48_ARGS+4
    LD BC,4
    LDIR
    LD A,1
    LD (DE),A
    POP HL
    LD DE,32
    ADD HL,DE
    LD (HL),4
    LD HL,(DA48_GV)
    LD DE,(DA48_GV+2)
    CALL sv32_view
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    PUSH DE
    PUSH HL
    CALL io46_slot_index
    LD HL,DA48_IO
    LD DE,A32_VALUE
    LD BC,4
    LDIR
    POP HL
    POP DE
    CALL av32_set
module48_data_cleanup:
    PUSH AF
    LD HL,DA48_NAME
    CALL sv32_clear_owner
    LD HL,DA48_IO
    CALL sv32_clear_owner
    LD HL,X32_RESULT
    CALL sv32_clear_owner
    POP AF
    RET
module48_data_name:
    DB "DATA"
