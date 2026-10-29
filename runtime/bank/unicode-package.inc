; Versioned package declarations are needed by the unmodified utf8.pm.
; The version object is constructed during compilation, as Perl's newATTRSUB
; / package handling does, rather than when the containing block executes.
PK51_VALUE EQU 0xE930
PK51_NAME EQU 0xE934
PK51_KEY EQU 0xE938
PK51_ERROR EQU 0xE93C
semantic32_51_package_integer:
    LD HL,0
    CALL compile32_rhs
    RET C
    LD BC,(CC32_FRAME+4)
    CALL sv32_make_iv
    RET C
    CALL lexer32_constant
    RET C
    CALL semantic32_clear
    LD HL,CC32_TOKEN_VALUE
    LD DE,CC32_SEM
    LD BC,4
    LDIR
    XOR A
    RET
semantic32_51_package_version:
    CALL semantic32_package_statement
    RET C
    LD HL,0
    LD (PK51_VALUE),HL
    LD (PK51_VALUE+2),HL
    LD (PK51_NAME),HL
    LD (PK51_NAME+2),HL
    LD (PK51_KEY),HL
    LD (PK51_KEY+2),HL
    LD HL,2
    CALL compile32_rhs
    RET C
    LD HL,(CC32_FRAME+4)
    LD DE,(CC32_FRAME+6)
    CALL package51_version_object
    RET C
    LD (PK51_VALUE),HL
    LD (PK51_VALUE+2),DE
    LD HL,package51_version_name
    LD DE,S32_BYTES
    LD BC,7
    LDIR
    LD HL,7
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    JR C,package51_failed
    LD (PK51_NAME),HL
    LD (PK51_NAME+2),DE
    LD A,1
    CALL namespace32_name
    JR C,package51_failed
    LD (P32_OTHER),HL
    LD (P32_OTHER+2),DE
    LD A,36
    LD (S32_BYTES),A
    LD HL,1
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    JR C,package51_failed
    LD (PK51_KEY),HL
    LD (PK51_KEY+2),DE
    CALL pv32_concat
    JR C,package51_failed
    PUSH DE
    PUSH HL
    LD HL,PK51_KEY
    CALL sv32_clear_owner
    POP HL
    POP DE
    LD (PK51_KEY),HL
    LD (PK51_KEY+2),DE
    CALL sv32_view
    CALL NC,sv32_payload_id
    JR C,package51_failed
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD HL,PK51_VALUE
    LD DE,H32_VALUE
    LD BC,4
    LDIR
    LD HL,(M32_GLOBAL)
    LD DE,(M32_GLOBAL+2)
    CALL hv32_set
    JR C,package51_failed
    CALL package51_clear
    RET C
    JP semantic32_clear
package51_failed:
    LD (PK51_ERROR),A
    CALL package51_clear
    LD A,(PK51_ERROR)
    SCF
    RET
package51_clear:
    LD HL,PK51_VALUE
    CALL sv32_clear_owner
    RET C
    LD HL,PK51_NAME
    CALL sv32_clear_owner
    RET C
    LD HL,PK51_KEY
    JP sv32_clear_owner
package51_version_name:
    DB "VERSION"

; version39_new uses runtime scratch in C. Use a fresh physical workspace
; while the compiler's parser stack stays in its own C page. Both success
; and failure restore/free the workspace; the returned version owns its data.
package51_version_object:
    PUSH IX
    PUSH DE
    PUSH HL
    CALL exec32_mapping
    PUSH HL
    CALL mm_page_alloc
    JR C,package51_page_failed
    PUSH HL
    CALL exec32_map
    LD HL,0xC000
    LD DE,0xC001
    LD BC,4095
    LD (HL),0
    LDIR
    LD IX,0
    ADD IX,SP
    LD L,(IX+4)
    LD H,(IX+5)
    LD E,(IX+6)
    LD D,(IX+7)
    CALL version39_new
    PUSH AF
    PUSH DE
    PUSH HL
    LD L,(IX+2)
    LD H,(IX+3)
    CALL exec32_map
    LD L,(IX+0)
    LD H,(IX+1)
    CALL mm_page_free
    POP HL
    POP DE
    POP AF
    POP BC
package51_page_failed:
    POP BC
    POP BC
    POP BC
    POP IX
    RET
