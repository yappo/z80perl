; M26: private source catalogue. The device only supplies bytes. This page
; and all catalogue records are allocated, searched and released by the Z80.
; E7BD is the input kind; E7BE..BF is the optional physical control-page root.
M32_INPUT_KIND EQU 0xE7BD
M32_MODULE_PAGE EQU 0xE7BE
ML32_CATALOG EQU 0xC000
ML32_SOURCE EQU 0xC020
ML32_NAME EQU 0xC024
ML32_VALUE EQU 0xC028
ML32_KEY EQU 0xC02C
MM_E_MODULE_MISSING EQU 39

; Select the module control page. Callers save/restore C. Allocate lazily so
; programs without modules pay no extra page or catalogue cost.
module32_ensure:
    LD HL,(M32_MODULE_PAGE)
    LD A,H
    OR L
    JP NZ,exec32_map
    CALL mm_page_alloc
    RET C
    LD (M32_MODULE_PAGE),HL
    CALL exec32_map
    CALL context32_clear_page
    CALL hv32_new
    JR C,module32_ensure_failed
    LD (ML32_CATALOG),HL
    LD (ML32_CATALOG+2),DE
    XOR A
    RET
module32_ensure_failed:
    PUSH AF
    LD HL,(M32_MODULE_PAGE)
    CALL mm_page_free
    LD HL,0
    LD (M32_MODULE_PAGE),HL
    POP AF
    RET

; Register the current unit's original name and source buffers. The private
; HV owns the name buffer and a PV retaining the source. No parse or run.
; Re-registering the same byte name replaces the saved source, like changing
; a file before its next load; already compiled units retain their own data.
module32_register:
    CALL exec32_mapping
    PUSH HL
    CALL module32_ensure
    JP C,module32_return
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    CALL unit32_view
    JR C,module32_register_done
    LD DE,24
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    PUSH DE
    PUSH BC
    LD DE,ML32_KEY
    LD BC,4
    LDIR
    POP DE
    POP HL
    CALL sv32_make_pv
    JR C,module32_register_done
    LD (ML32_VALUE),HL
    LD (ML32_VALUE+2),DE
    LD (H32_VALUE),HL
    LD (H32_VALUE+2),DE
    LD HL,ML32_KEY
    LD DE,H32_KEY
    LD BC,4
    LDIR
    LD HL,(ML32_CATALOG)
    LD DE,(ML32_CATALOG+2)
    CALL hv32_set
module32_register_done:
    PUSH AF
    LD HL,ML32_VALUE
    CALL sv32_clear_owner
    POP BC
    JP C,module32_return
    PUSH BC
    POP AF
    JP module32_return

; DE:HL = borrowed exact filename buffer. Requires M32_UNIT=0, normally
; after machine32_enter. Creates a fresh unit from the registered original.
; Compilation and execution are separate public operations, not callbacks.
module32_open:
    PUSH DE
    PUSH HL
    CALL exec32_mapping
    PUSH HL
    CALL module32_open_inner
    PUSH AF
    POP BC
    POP HL
    CALL exec32_map
    POP HL
    POP DE
    PUSH BC
    POP AF
    RET
module32_open_inner:
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    LD A,H
    OR L
    OR D
    OR E
    JP NZ,machine32_busy
    CALL module32_ensure
    RET C
    ; Return address, saved C page, caller's filename low/high words.
    LD HL,4
    ADD HL,SP
    LD E,(HL)
    INC HL
    LD D,(HL)
    INC HL
    LD C,(HL)
    INC HL
    LD B,(HL)
    EX DE,HL
    LD D,B
    LD E,C
    LD (ML32_KEY),HL
    LD (ML32_KEY+2),DE
    CALL buf_retain
    RET C
    LD HL,(ML32_KEY)
    LD DE,(ML32_KEY+2)
    LD (ML32_NAME),HL
    LD (ML32_NAME+2),DE
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    XOR A
    LD (ML48_FROM_FILE),A
    LD HL,(ML32_CATALOG)
    LD DE,(ML32_CATALOG+2)
    CALL hv32_get
    JR C,module32_open_done
    LD A,H
    OR L
    OR D
    OR E
    JR Z,module48_open_medium
    CALL sv32_view
    JR C,module32_open_done
    CALL sv32_payload_id
    PUSH DE
    PUSH HL
    CALL buf_retain
    POP HL
    POP DE
    JR C,module32_open_done
    LD (ML32_SOURCE),HL
    LD (ML32_SOURCE+2),DE
module48_open_unit:
    CALL unit32_new
    JR C,module32_open_done
    LD (M32_UNIT),HL
    LD (M32_UNIT+2),DE
    CALL unit32_view
    JR C,module32_open_done
    LD DE,24
    ADD HL,DE
    EX DE,HL
    LD HL,ML32_SOURCE
    LD BC,8
    LDIR
    ; Preserve the file bytes for the debugger and for compiled CVs.
    LD HL,(M32_UNIT)
    LD DE,(M32_UNIT+2)
    CALL unit32_view
    LD DE,40
    ADD HL,DE
    LD A,(ML48_FROM_FILE)
    LD (HL),A
    LD HL,0
    LD (ML32_SOURCE),HL
    LD (ML32_SOURCE+2),HL
    LD (ML32_NAME),HL
    LD (ML32_NAME+2),HL
    XOR A
    RET
module48_open_medium:
    CALL module48_load_source
    JR C,module32_open_done
    JR module48_open_unit
module32_missing:
    LD A,MM_E_MODULE_MISSING
    SCF
module32_open_done:
    PUSH AF
    LD HL,(ML32_SOURCE)
    LD DE,(ML32_SOURCE+2)
    CALL unit32_release_buffer
    LD HL,(ML32_NAME)
    LD DE,(ML32_NAME+2)
    CALL unit32_release_buffer
    LD HL,0
    LD (ML32_SOURCE),HL
    LD (ML32_SOURCE+2),HL
    LD (ML32_NAME),HL
    LD (ML32_NAME+2),HL
    POP AF
    RET

module32_close:
    LD HL,(M32_MODULE_PAGE)
    LD A,H
    OR L
    RET Z
    CALL exec32_mapping
    PUSH HL
    LD HL,(M32_MODULE_PAGE)
    CALL exec32_map
    CALL phase32_close
    JR C,module32_return
    CALL module32_controller_close
    JR C,module32_return
    LD HL,ML32_CATALOG
    CALL sv32_clear_owner
    JR C,module32_return
    LD HL,(M32_MODULE_PAGE)
    CALL mm_page_free
    JR C,module32_return
    LD HL,0
    LD (M32_MODULE_PAGE),HL
    XOR A
module32_return:
    PUSH AF
    POP BC
    POP HL
    CALL exec32_map
    PUSH BC
    POP AF
    RET
