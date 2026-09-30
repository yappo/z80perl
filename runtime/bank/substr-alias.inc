; Persistent substring lvalues. Targets and caches are strong SV owners.
; Read traverses inward, then slices outward; write prepares new PVs inward
; and publishes metadata only after the final ordinary scalar assignment.
; Both traversals store their depth in managed vectors, not CPU CALL frames.
; new(DE:HL target, SB32_OFFSET/COUNT/FLAGS) -> owned alias, no range check.
; read(DE:HL alias) -> borrowed cache. write uses V32_DEST_ID/SOURCE_ID.
AR32_PATH EQU 0xE630
AR32_VALUE EQU 0xE634
AR32_NEW EQU 0xE638
AR32_CURRENT EQU 0xE63C
AR32_INDEX EQU 0xE640
AR32_RETURN EQU 0xE644
AR32_ERRNO EQU 0xE648
AW32_PATH EQU 0xE650
AW32_REPL EQU 0xE654
AW32_SOURCE EQU 0xE658
AW32_NEW EQU 0xE65C
AW32_DEST EQU 0xE660
AW32_CURRENT EQU 0xE664
AW32_TARGET EQU 0xE668
AW32_RAW EQU 0xE66C
AW32_INDEX EQU 0xE670
AW32_COUNT EQU 0xE674
AW32_REPL_LEN EQU 0xE678
AW32_REMOVED EQU 0xE67C
AW32_DELTA EQU 0xE680
AW32_ENTRY EQU 0xE684
AW32_ERRNO EQU 0xE694
AS32_TARGET EQU 0xE698
AS32_ERRNO EQU 0xE69C
AW32_MINUS EQU 0xE6A0
AW32_PLUS EQU 0xE6A4

substr32_new:
    LD (AS32_TARGET),HL
    LD (AS32_TARGET+2),DE
    CALL sv32_retain
    RET C
    CALL sv32_new
    JR C,substr32_new_failed
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD (HL),V32_SUBSTR
    INC HL
    LD A,(SB32_FLAGS)
    AND 7
    LD (HL),A
    LD DE,7
    ADD HL,DE
    EX DE,HL
    LD HL,AS32_TARGET
    LD BC,4
    LDIR
    LD HL,SB32_OFFSET
    LD BC,8
    LDIR
    POP HL
    POP DE
    XOR A
    RET
substr32_new_failed:
    LD (AS32_ERRNO),A
    LD HL,(AS32_TARGET)
    LD DE,(AS32_TARGET+2)
    CALL sv32_release
    LD A,(AS32_ERRNO)
    SCF
    RET

; HL=dead SV view. Save both IDs before any mapping changes. Child releases
; enqueue under the existing active destructor; the chain is never recursive.
sv32_release_substr:
    PUSH HL
    CALL sv32_payload_id
    EX (SP),HL
    PUSH DE
    LD DE,20
    ADD HL,DE
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD H,B
    LD L,C
    CALL sv32_release
    POP DE
    POP HL
    RET C
    JP sv32_release

; Load a substring range from its view, source length in SB32_LENGTH.
substr32_load_range:
    INC HL
    LD A,(HL)
    AND 15
    LD (SB32_FLAGS),A
    LD DE,11
    ADD HL,DE
    LD DE,SB32_OFFSET
    LD BC,8
    LDIR
    CALL substr32_effective_flags
    JP substr32_range
; Bit 0 records a negative origin; bit 3 says the stored signed displacement
; has crossed zero. Translate the current position separately from its origin.
substr32_effective_flags:
    LD A,(SB32_FLAGS)
    BIT 3,A
    JR Z,substr32_effective_ready
    XOR 1
substr32_effective_ready:
    AND 7
    LD (SB32_FLAGS),A
    RET
substr32_copy_range:
    LD HL,SB32_START
    LD DE,P32_OFFSET
    LD BC,4
    LDIR
    LD HL,SB32_SIZE
    LD DE,P32_COUNT
    LD BC,4
    LDIR
    RET
substr32_pv_length:
    CALL sv32_view
    RET C
    LD DE,16
    ADD HL,DE
    LD DE,SB32_LENGTH
    LD BC,4
    LDIR
    XOR A
    RET

substr32_read:
    LD (AR32_CURRENT),HL
    LD (AR32_CURRENT+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_SUBSTR
    JP NZ,av32_type_error
    LD HL,0
    LD (AR32_PATH),HL
    LD (AR32_PATH+2),HL
    LD (AR32_VALUE),HL
    LD (AR32_VALUE+2),HL
    LD (AR32_NEW),HL
    LD (AR32_NEW+2),HL
    LD BC,4
    CALL vec_new
    RET C
    LD (AR32_PATH),HL
    LD (AR32_PATH+2),DE
substr32_read_inward:
    LD HL,(AR32_CURRENT)
    LD DE,(AR32_CURRENT+2)
    LD A,2
    CALL alias32_resolve
    JP C,substr32_read_failed
    LD (AR32_CURRENT),HL
    LD (AR32_CURRENT+2),DE
    CALL sv32_view
    JP C,substr32_read_failed
    LD A,(HL)
    CP V32_SUBSTR
    JR NZ,substr32_read_base
    CALL sv32_payload_id
    PUSH DE
    PUSH HL
    LD HL,AR32_CURRENT
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,(AR32_PATH)
    LD DE,(AR32_PATH+2)
    CALL vec_append
    POP HL
    POP DE
    JP C,substr32_read_failed
    LD (AR32_CURRENT),HL
    LD (AR32_CURRENT+2),DE
    JP substr32_read_inward
substr32_read_base:
    LD HL,(AR32_CURRENT)
    LD DE,(AR32_CURRENT+2)
    CALL scalar32_string
    JP C,substr32_read_failed
    LD (AR32_VALUE),HL
    LD (AR32_VALUE+2),DE
    LD HL,(AR32_PATH)
    LD DE,(AR32_PATH+2)
    CALL vec_length
    JP C,substr32_read_failed
    LD (AR32_INDEX),HL
    LD (AR32_INDEX+2),DE
substr32_read_outward:
    LD HL,(AR32_INDEX)
    LD DE,(AR32_INDEX+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,substr32_read_done
    LD A,H
    OR L
    DEC HL
    JR NZ,substr32_read_index
    DEC DE
substr32_read_index:
    LD (AR32_INDEX),HL
    LD (AR32_INDEX+2),DE
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(AR32_PATH)
    LD DE,(AR32_PATH+2)
    CALL vec_read
    JP C,substr32_read_failed
    LD HL,VC_ITEM
    LD DE,AR32_CURRENT
    LD BC,4
    LDIR
    ; An out-of-range inner alias is undef; the outer alias sees its empty
    ; string conversion, exactly as an ordinary substr(undef,...) would.
    LD HL,(AR32_VALUE)
    LD DE,(AR32_VALUE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,substr32_read_length
    CALL scalar32_string
    JP C,substr32_read_failed
    LD (AR32_VALUE),HL
    LD (AR32_VALUE+2),DE
substr32_read_length:
    CALL substr32_pv_length
    JP C,substr32_read_failed
    LD HL,(AR32_CURRENT)
    LD DE,(AR32_CURRENT+2)
    CALL sv32_view
    JP C,substr32_read_failed
    CALL substr32_load_range
    JR NC,substr32_read_slice
    CP MM_E_SUBSTR
    JP NZ,substr32_read_failed
    LD HL,0
    LD DE,0
    JR substr32_read_cache
substr32_read_slice:
    CALL substr32_copy_range
    LD HL,(AR32_VALUE)
    LD DE,(AR32_VALUE+2)
    CALL pv32_slice
    JP C,substr32_read_failed
substr32_read_cache:
    LD (AR32_NEW),HL
    LD (AR32_NEW+2),DE
    CALL sv32_retain
    JP C,substr32_read_failed
    LD HL,(AR32_CURRENT)
    LD DE,(AR32_CURRENT+2)
    CALL sv32_view
    LD DE,20
    ADD HL,DE
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    PUSH DE
    PUSH BC
    DEC HL
    DEC HL
    DEC HL
    EX DE,HL
    LD HL,AR32_NEW
    LD BC,4
    LDIR
    POP HL
    POP DE
    CALL sv32_release
    JP C,substr32_read_failed
    LD HL,AR32_VALUE
    CALL sv32_clear_owner
    JP C,substr32_read_failed
    LD HL,AR32_NEW
    LD DE,AR32_VALUE
    LD BC,4
    LDIR
    LD HL,0
    LD (AR32_NEW),HL
    LD (AR32_NEW+2),HL
    JP substr32_read_outward
substr32_read_done:
    LD HL,AR32_VALUE
    LD DE,AR32_RETURN
    LD BC,4
    LDIR
    CALL substr32_read_cleanup
    RET C
    LD HL,(AR32_RETURN)
    LD DE,(AR32_RETURN+2)
    XOR A
    RET
substr32_read_failed:
    LD (AR32_ERRNO),A
    CALL substr32_read_cleanup
    LD A,(AR32_ERRNO)
    SCF
    RET
substr32_read_cleanup:
    LD HL,AR32_NEW
    CALL sv32_clear_owner
    RET C
    LD HL,AR32_VALUE
    CALL sv32_clear_owner
    RET C
    LD HL,(AR32_PATH)
    LD DE,(AR32_PATH+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP vec_delete

substr32_write:
    LD HL,V32_DEST_ID
    LD DE,AW32_DEST
    LD BC,4
    LDIR
    LD HL,0
    LD (AW32_PATH),HL
    LD (AW32_PATH+2),HL
    LD (AW32_REPL),HL
    LD (AW32_REPL+2),HL
    LD (AW32_SOURCE),HL
    LD (AW32_SOURCE+2),HL
    LD (AW32_NEW),HL
    LD (AW32_NEW+2),HL
    LD HL,(V32_SOURCE_ID)
    LD DE,(V32_SOURCE_ID+2)
    CALL scalar32_string
    RET C
    LD (AW32_REPL),HL
    LD (AW32_REPL+2),DE
    LD HL,(AW32_DEST)
    LD DE,(AW32_DEST+2)
    CALL substr32_read
    JP C,substr32_write_failed
    LD BC,16
    CALL vec_new
    JP C,substr32_write_failed
    LD (AW32_PATH),HL
    LD (AW32_PATH+2),DE
    LD HL,AW32_DEST
    LD DE,AW32_CURRENT
    LD BC,4
    LDIR
substr32_write_inward:
    LD HL,(AW32_CURRENT)
    LD DE,(AW32_CURRENT+2)
    CALL sv32_view
    JP C,substr32_write_failed
    INC HL
    BIT 7,(HL)
    JP NZ,substr32_write_readonly
    LD A,(HL)
    AND 15
    LD (AW32_ENTRY+12),A
    LD DE,7
    ADD HL,DE
    LD DE,AW32_TARGET
    LD BC,4
    LDIR
    LD DE,AW32_ENTRY+4
    LD BC,8
    LDIR
    LD HL,AW32_CURRENT
    LD DE,AW32_ENTRY
    LD BC,4
    LDIR
    LD HL,(AW32_TARGET)
    LD DE,(AW32_TARGET+2)
    LD A,2
    CALL alias32_resolve
    JP C,substr32_write_failed
    LD (AW32_RAW),HL
    LD (AW32_RAW+2),DE
    CALL sv32_view
    JP C,substr32_write_failed
    LD A,(HL)
    CP V32_SUBSTR
    JR NZ,substr32_write_base_source
    LD DE,20
    ADD HL,DE
    LD C,(HL)
    INC HL
    LD B,(HL)
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    LD H,B
    LD L,C
    JR substr32_write_source
substr32_write_base_source:
    LD HL,(AW32_RAW)
    LD DE,(AW32_RAW+2)
substr32_write_source:
    CALL scalar32_string
    JP C,substr32_write_failed
    LD (AW32_SOURCE),HL
    LD (AW32_SOURCE+2),DE
    CALL substr32_pv_length
    JP C,substr32_write_failed
    LD HL,AW32_ENTRY+4
    LD DE,SB32_OFFSET
    LD BC,9
    LDIR
    CALL substr32_effective_flags
    CALL substr32_range
    JP C,substr32_write_failed
    LD HL,SB32_SIZE
    LD DE,AW32_REMOVED
    LD BC,4
    LDIR
    CALL substr32_copy_range
    LD HL,AW32_REPL
    LD DE,P32_OTHER
    LD BC,4
    LDIR
    LD HL,(AW32_REPL)
    LD DE,(AW32_REPL+2)
    CALL substr32_pv_length
    JP C,substr32_write_failed
    LD HL,SB32_LENGTH
    LD DE,AW32_REPL_LEN
    LD BC,4
    LDIR
    LD HL,(AW32_SOURCE)
    LD DE,(AW32_SOURCE+2)
    CALL pv32_splice
    JP C,substr32_write_failed
    LD (AW32_NEW),HL
    LD (AW32_NEW+2),DE
    CALL substr32_write_metadata
    JP C,substr32_write_failed
    LD HL,AW32_ENTRY
    LD DE,VC_ITEM
    LD BC,16
    LDIR
    LD HL,(AW32_PATH)
    LD DE,(AW32_PATH+2)
    CALL vec_append
    JP C,substr32_write_failed
    LD HL,AW32_SOURCE
    CALL sv32_clear_owner
    JP C,substr32_write_failed
    LD HL,AW32_REPL
    CALL sv32_clear_owner
    JP C,substr32_write_failed
    LD HL,AW32_NEW
    LD DE,AW32_REPL
    LD BC,4
    LDIR
    LD HL,0
    LD (AW32_NEW),HL
    LD (AW32_NEW+2),HL
    LD HL,(AW32_RAW)
    LD DE,(AW32_RAW+2)
    LD (AW32_CURRENT),HL
    LD (AW32_CURRENT+2),DE
    CALL sv32_view
    JP C,substr32_write_failed
    LD A,(HL)
    CP V32_SUBSTR
    JP Z,substr32_write_inward
    ; Keep the original element alias until this final write. A missing
    ; element read returned ID zero, which is not a writable destination.
    LD HL,(AW32_TARGET)
    LD DE,(AW32_TARGET+2)
    LD A,1
    CALL alias32_resolve
    JP C,substr32_write_failed
    LD BC,(AW32_REPL)
    LD (V32_SOURCE_ID),BC
    LD BC,(AW32_REPL+2)
    LD (V32_SOURCE_ID+2),BC
    CALL sv32_assign
    JP C,substr32_write_failed
    LD HL,(AW32_PATH)
    LD DE,(AW32_PATH+2)
    CALL vec_length
    JP C,substr32_write_failed
    LD (AW32_COUNT),HL
    LD (AW32_COUNT+2),DE
    LD HL,0
    LD (AW32_INDEX),HL
    LD (AW32_INDEX+2),HL
substr32_write_publish:
    LD HL,(AW32_INDEX)
    LD BC,(AW32_COUNT)
    OR A
    SBC HL,BC
    LD A,H
    OR L
    LD HL,(AW32_INDEX+2)
    LD BC,(AW32_COUNT+2)
    SBC HL,BC
    OR H
    OR L
    JR Z,substr32_write_done
    LD HL,AW32_INDEX
    LD DE,VC_INDEX
    LD BC,4
    LDIR
    LD HL,(AW32_PATH)
    LD DE,(AW32_PATH+2)
    CALL vec_read
    JP C,substr32_write_failed
    LD HL,(VC_ITEM)
    LD DE,(VC_ITEM+2)
    CALL sv32_view
    JP C,substr32_write_failed
    INC HL
    LD A,(VC_ITEM+12)
    LD (HL),A
    LD DE,11
    ADD HL,DE
    EX DE,HL
    LD HL,VC_ITEM+4
    LD BC,8
    LDIR
    EX DE,HL
    CALL sv32_clear_owner
    JP C,substr32_write_failed
    LD HL,AW32_INDEX
    INC (HL)
    JR NZ,substr32_write_publish
    INC HL
    INC (HL)
    JR NZ,substr32_write_publish
    INC HL
    INC (HL)
    JR NZ,substr32_write_publish
    INC HL
    INC (HL)
    JP substr32_write_publish
substr32_write_done:
    CALL substr32_write_cleanup
    RET C
    LD HL,(AW32_DEST)
    LD DE,(AW32_DEST+2)
    XOR A
    RET
substr32_write_readonly:
    LD A,V32_E_READONLY
substr32_write_failed:
    LD (AW32_ERRNO),A
    CALL substr32_write_cleanup
    LD A,(AW32_ERRNO)
    SCF
    RET
substr32_write_cleanup:
    LD HL,AW32_NEW
    CALL sv32_clear_owner
    RET C
    LD HL,AW32_SOURCE
    CALL sv32_clear_owner
    RET C
    LD HL,AW32_REPL
    CALL sv32_clear_owner
    RET C
    LD HL,(AW32_PATH)
    LD DE,(AW32_PATH+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP vec_delete
; Mutable metadata uses u32 sizes even when the original language positions
; were 16-bit IVs. Avoid a false overflow from either intermediate order of
; offset - removed + replacement. A truly out-of-u32 result is an error.
substr32_write_metadata:
    LD A,(AW32_ENTRY+12)
    AND 6
    CP 4
    JR NZ,substr32_write_offset
    LD HL,AW32_REPL_LEN
    LD DE,AW32_ENTRY+8
    LD BC,4
    LDIR
substr32_write_offset:
    LD A,(AW32_ENTRY+12)
    AND 1
    RET Z
    ; The original negative offset keeps moving with the end even if its
    ; effective position becomes positive. Store its magnitude and sign;
    ; do not rely on a host-sized unsigned two's-complement wrap.
    LD HL,AW32_REMOVED
    LD DE,AW32_REPL_LEN
    LD A,(AW32_ENTRY+12)
    BIT 3,A
    JR Z,substr32_write_terms
    EX DE,HL
substr32_write_terms:
    PUSH DE
    LD DE,AW32_MINUS
    LD BC,4
    LDIR
    POP HL
    LD DE,AW32_PLUS
    LD BC,4
    LDIR
    LD HL,AW32_ENTRY+4
    LD DE,AW32_MINUS
    LD BC,AW32_DELTA
    CALL substr32_sub
    JR C,substr32_write_borrow
    LD HL,AW32_DELTA
    LD DE,AW32_PLUS
    LD BC,AW32_ENTRY+4
    CALL substr32_add
    JP C,buf_overflow
    XOR A
    RET
substr32_write_borrow:
    LD HL,AW32_MINUS
    LD DE,AW32_ENTRY+4
    LD BC,AW32_DELTA
    CALL substr32_sub
    LD HL,AW32_PLUS
    LD DE,AW32_DELTA
    LD BC,AW32_ENTRY+4
    CALL substr32_sub
    JR NC,substr32_write_metadata_done
    LD HL,AW32_DELTA
    LD DE,AW32_PLUS
    LD BC,AW32_ENTRY+4
    CALL substr32_sub
    LD A,(AW32_ENTRY+12)
    XOR 8
    LD (AW32_ENTRY+12),A
substr32_write_metadata_done:
    XOR A
    RET
