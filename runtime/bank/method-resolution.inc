; M34 synchronous method resolution. Owned scratch is cleared before any
; Perl call. DFS frames hold borrowed PV IDs from the owned order AV.
MR34_ORDER EQU 0xCF00
MR34_STACK EQU 0xCF04
MR34_TEMP EQU 0xCF08
MR34_KEY EQU 0xCF0C
MR34_CLASS EQU 0xCF10
MR34_METHOD EQU 0xCF14
MR34_CURRENT EQU 0xCF18
MR34_PARENT EQU 0xCF1C
MR34_DEPTH EQU 0xCF20
MR34_INDEX EQU 0xCF24
MR34_LENGTH EQU 0xCF28
MR34_COUNT EQU 0xCF2C
MR34_ERROR EQU 0xCF30
MR34_SKIP EQU 0xCF31
MR34_FOUND EQU 0xCF34
MR34_SCAN EQU 0xCF38
MR34_RANGE EQU 0xCF3C
MR34_SPLIT EQU 0xCF48
MR34_PART EQU 0xCF4C
MR34_SEEN EQU 0xCF50
MR34_VISIT EQU 0xCF54
MR34_STATE EQU 0xCF58
MR34_CYCLE_START EQU 0xCF5C
MM_E_INHERITANCE EQU 46

mro34_clear:
    LD HL,MR34_SEEN
    CALL sv32_clear_owner
    RET C
    LD HL,MR34_VISIT
    CALL sv32_clear_owner
    RET C
    LD HL,MR34_ORDER
    CALL sv32_clear_owner
    RET C
    LD HL,MR34_TEMP
    CALL sv32_clear_owner
    RET C
    LD HL,MR34_KEY
    CALL sv32_clear_owner
    RET C
    LD HL,MR34_CLASS
    CALL sv32_clear_owner
    RET C
    LD HL,MR34_METHOD
    CALL sv32_clear_owner
    RET C
    LD HL,MR34_PART
    CALL sv32_clear_owner
    RET C
    LD HL,(MR34_STACK)
    LD DE,(MR34_STACK+2)
    LD BC,0
    LD (MR34_STACK),BC
    LD (MR34_STACK+2),BC
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    JP vec_delete
mro34_failed:
    LD (MR34_ERROR),A
    CALL mro34_clear
    LD A,(MR34_ERROR)
    SCF
    RET
; borrowed class PV -> owned normalized PV. Main has an empty normalized
; prefix in globals, but its visible class name remains 'main'.
mro34_class_name:
    LD A,130
    CALL namespace32_name
    RET C
    RET
; class PV MR34_CURRENT + fixed byte text HL, BC length -> owned key PV.
mro34_key_text:
    LD DE,S32_BYTES
    PUSH BC
    LDIR
    POP HL
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (MR34_KEY),HL
    LD (MR34_KEY+2),DE
    JP mro34_key_join
; A key is current class + :: + method. Normalize main:: as other globals.
mro34_key_join:
    CALL mro53_short_key
    RET C
    OR A
    JR Z,mro53_key_general
    LD HL,(MR34_KEY)
    LD DE,(MR34_KEY+2)
    OR A
    RET
mro53_key_general:
    LD HL,0x3A3A
    LD (S32_BYTES),HL
    LD HL,2
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (MR34_TEMP),HL
    LD (MR34_TEMP+2),DE
    LD (P32_OTHER),HL
    LD (P32_OTHER+2),DE
    LD HL,(MR34_CURRENT)
    LD DE,(MR34_CURRENT+2)
    CALL pv32_concat
    RET C
    PUSH DE
    PUSH HL
    LD HL,MR34_TEMP
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (MR34_TEMP),HL
    LD (MR34_TEMP+2),DE
    LD (NS32_PREFIX),HL
    LD (NS32_PREFIX+2),DE
    LD HL,(MR34_KEY)
    LD DE,(MR34_KEY+2)
    LD A,132
    CALL namespace32_name
    RET C
    PUSH DE
    PUSH HL
    LD HL,MR34_TEMP
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (MR34_TEMP),HL
    LD (MR34_TEMP+2),DE
    LD A,130
    CALL namespace32_name
    RET C
    PUSH DE
    PUSH HL
    LD HL,MR34_KEY
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (MR34_KEY),HL
    LD (MR34_KEY+2),DE
    PUSH DE
    PUSH HL
    LD HL,MR34_TEMP
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET
mro34_lookup_key:
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    CALL hv32_get
    RET C
    PUSH DE
    PUSH HL
    LD HL,MR34_KEY
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET
; Build complete DFS order from MR34_CLASS. Repeated ancestors appear once;
; active ancestors are still traversed, so cycles cannot disappear as duplicates.
mro34_build:
    CALL hv32_new
    RET C
    LD (MR34_SEEN),HL
    LD (MR34_SEEN+2),DE
    CALL av32_new
    RET C
    LD (MR34_ORDER),HL
    LD (MR34_ORDER+2),DE
    LD BC,8
    CALL vec_new
    RET C
    LD (MR34_STACK),HL
    LD (MR34_STACK+2),DE
    LD HL,0
    LD (MR34_DEPTH),HL
    LD (MR34_DEPTH+2),HL
    LD HL,(MR34_CLASS)
    LD DE,(MR34_CLASS+2)
    CALL mro34_enter
    RET C
mro34_walk:
    LD HL,(MR34_DEPTH)
    LD A,H
    OR L
    RET Z
    DEC HL
    LD (VC_INDEX),HL
    LD HL,0
    LD (VC_INDEX+2),HL
    LD HL,(MR34_STACK)
    LD DE,(MR34_STACK+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,MR34_CURRENT
    LD BC,4
    LDIR
    LD HL,VC_ITEM+4
    LD DE,MR34_INDEX
    LD BC,4
    LDIR
    LD HL,mro34_isa_text
    LD BC,3
    CALL mro34_key_text
    CALL NC,mro34_array_key
    RET C
    CALL mro34_lookup_key
    RET C
    LD (MR34_PARENT),HL
    LD (MR34_PARENT+2),DE
    LD A,H
    OR L
    OR D
    OR E
    JR Z,mro34_leave
    CALL inheritance34_observe_parent
    CALL av32_length
    RET C
    LD BC,(MR34_INDEX)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(MR34_INDEX+2)
    SBC HL,BC
    JR C,mro34_leave
    OR E
    OR D
    OR H
    OR L
    JR Z,mro34_leave
    ; Advance the parent's cursor before visiting its child.
    LD HL,MR34_CURRENT
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,MR34_INDEX
    LD DE,VC_ITEM+4
    LD BC,4
    LDIR
    LD HL,VC_ITEM+4
    CALL source32_increment
    RET C
    LD HL,(MR34_DEPTH)
    DEC HL
    LD (VC_INDEX),HL
    LD HL,0
    LD (VC_INDEX+2),HL
    LD HL,(MR34_STACK)
    LD DE,(MR34_STACK+2)
    CALL vec_write
    RET C
    LD HL,MR34_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(MR34_PARENT)
    LD DE,(MR34_PARENT+2)
    CALL av32_get
    RET C
    CALL inheritance34_observe_element
    CALL scalar32_key
    RET C
    LD (MR34_TEMP),HL
    LD (MR34_TEMP+2),DE
    CALL mro34_class_name
    RET C
    PUSH DE
    PUSH HL
    LD HL,MR34_TEMP
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (MR34_TEMP),HL
    LD (MR34_TEMP+2),DE
    CALL mro34_enter
    RET C
    LD HL,MR34_TEMP
    CALL sv32_clear_owner
    RET C
    JP mro34_walk
mro34_leave:
    CALL mro34_finish_visit
    RET C
    LD HL,(MR34_DEPTH)
    DEC HL
    LD (MR34_DEPTH),HL
    LD (VC_COUNT),HL
    LD HL,0
    LD (VC_COUNT+2),HL
    LD HL,(MR34_STACK)
    LD DE,(MR34_STACK+2)
    CALL vec_resize
    RET C
    JP mro34_walk
mro34_isa_text:
    DB "ISA"
; Lookup keys require the sigil before the class, not inside it. This
; special ISA builder below moves @ from method to the beginning.
mro34_array_key:
    LD A,64
mro34_sigil_key:
    LD (S32_BYTES),A
    LD HL,1
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (MR34_TEMP),HL
    LD (MR34_TEMP+2),DE
    PUSH DE
    PUSH HL
    LD HL,MR34_KEY
    LD DE,P32_OTHER
    LD BC,4
    LDIR
    POP HL
    POP DE
    CALL pv32_concat
    RET C
    PUSH DE
    PUSH HL
    LD HL,MR34_KEY
    CALL sv32_clear_owner
    LD HL,MR34_TEMP
    CALL NC,sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (MR34_KEY),HL
    LD (MR34_KEY+2),DE
    RET
mro34_enter:
    LD (MR34_CURRENT),HL
    LD (MR34_CURRENT+2),DE
    CALL mro34_seen
    RET C
    OR A
    RET Z
    ; Match Perl's depth guard rather than consuming recursive Z80 CALLs.
    LD HL,(MR34_DEPTH)
    LD DE,101
    OR A
    SBC HL,DE
    JR C,mro34_enter_depth_ok
mro34_cycle_error:
    LD HL,(MR34_CURRENT)
    LD DE,(MR34_CURRENT+2)
    CALL scalar32_key
    RET C
    LD (MR34_VISIT),HL
    LD (MR34_VISIT+2),DE
    CALL sv32_view
    CALL NC,sv32_payload_id
    CALL NC,symbolref32_error_buffer
    CP MM_E_UNDEFINED_SUB
    SCF
    RET NZ
    LD A,MM_E_INHERITANCE
    SCF
    RET
mro34_enter_depth_ok:
    LD HL,(MR34_ORDER)
    LD DE,(MR34_ORDER+2)
    CALL av32_length
    RET C
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    LD HL,MR34_CURRENT
    LD DE,A32_VALUE
    LD BC,4
    LDIR
    LD HL,(MR34_ORDER)
    LD DE,(MR34_ORDER+2)
    CALL av32_set
    RET C
    LD HL,MR34_CURRENT
    LD DE,VC_ITEM
    LD BC,4
    LDIR
    LD HL,0
    LD (VC_ITEM+4),HL
    LD (VC_ITEM+6),HL
    LD HL,(MR34_DEPTH)
    LD (VC_INDEX),HL
    INC HL
    LD (MR34_DEPTH),HL
    LD (VC_COUNT),HL
    LD HL,0
    LD (VC_INDEX+2),HL
    LD (VC_COUNT+2),HL
    LD HL,(MR34_STACK)
    LD DE,(MR34_STACK+2)
    CALL vec_resize
    RET C
    LD HL,(MR34_STACK)
    LD DE,(MR34_STACK+2)
    JP vec_write
; ORDER contains each reachable class once in left-to-right DFS order.
mro34_find:
    LD HL,0
    LD (MR34_INDEX),HL
    LD (MR34_INDEX+2),HL
    LD A,(MR34_SKIP)
    OR A
    JR Z,mro34_find_loop
    INC HL
    LD (MR34_INDEX),HL
mro34_find_loop:
    LD HL,(MR34_ORDER)
    LD DE,(MR34_ORDER+2)
    CALL av32_length
    RET C
    LD BC,(MR34_INDEX)
    OR A
    SBC HL,BC
    EX DE,HL
    LD BC,(MR34_INDEX+2)
    SBC HL,BC
    JR C,mro34_find_none
    OR E
    OR D
    OR H
    OR L
    JR Z,mro34_find_none
    LD HL,MR34_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(MR34_ORDER)
    LD DE,(MR34_ORDER+2)
    CALL av32_get
    RET C
    LD (MR34_CURRENT),HL
    LD (MR34_CURRENT+2),DE
    CALL mro34_find_current
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
    LD HL,MR34_INDEX
    CALL source32_increment
    RET C
    JR mro34_find_loop
mro34_find_current:
    LD HL,(MR34_METHOD)
    LD DE,(MR34_METHOD+2)
    CALL sv32_retain
    RET C
    LD (MR34_KEY),HL
    LD (MR34_KEY+2),DE
    CALL mro34_key_join
    RET C
    JP mro34_lookup_key
mro34_find_none:
    LD HL,0
    LD DE,0
    XOR A
    RET
; Owned CLASS/METHOD arrive from the ordinary method argument preparation.
; Split fully qualified method names without copying the underlying bytes.
mro34_prepare:
    XOR A
    LD (MR34_SKIP),A
    LD HL,(MR34_METHOD)
    LD DE,(MR34_METHOD+2)
    CALL scalar32_capture
    RET C
    LD HL,S32_CACHE+8
    LD DE,G32_RANGE
    LD BC,12
    LDIR
    LD HL,S32_CACHE+16
    LD DE,MR34_LENGTH
    LD BC,4
    LDIR
    LD HL,0
    LD (MR34_SCAN),HL
    LD (MR34_SCAN+2),HL
    LD (MR34_SPLIT),HL
    LD (MR34_SPLIT+2),HL
    LD (MR34_COUNT),HL
mro34_split_loop:
    LD HL,(MR34_SCAN)
    LD BC,(MR34_LENGTH)
    OR A
    SBC HL,BC
    LD HL,(MR34_SCAN+2)
    LD BC,(MR34_LENGTH+2)
    SBC HL,BC
    JR NC,mro34_split_done
    CALL glob32_read_byte
    RET C
    LD B,A
    LD A,(MR34_COUNT)
    LD C,A
    LD A,B
    LD (MR34_COUNT),A
    CP 58
    JR NZ,mro34_split_next
    LD A,C
    CP 58
    JR NZ,mro34_split_next
    LD HL,MR34_SCAN
    LD DE,MR34_SPLIT
    LD BC,4
    LDIR
    LD HL,MR34_SPLIT
    CALL source32_increment
    RET C
mro34_split_next:
    LD HL,MR34_SCAN
    CALL source32_increment
    RET C
    JR mro34_split_loop
mro34_split_done:
    LD HL,(MR34_SPLIT)
    LD DE,(MR34_SPLIT+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,0
    LD (P32_OFFSET),HL
    LD (P32_OFFSET+2),HL
    LD HL,MR34_SPLIT
    LD DE,P32_COUNT
    LD BC,4
    LDIR
    LD HL,P32_COUNT
    CALL exception32_decrement
    LD HL,P32_COUNT
    CALL exception32_decrement
    LD HL,(MR34_METHOD)
    LD DE,(MR34_METHOD+2)
    CALL pv32_slice
    RET C
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    LD HL,MR34_SPLIT
    LD DE,P32_OFFSET
    LD BC,4
    LDIR
    LD HL,(MR34_LENGTH)
    LD BC,(MR34_SPLIT)
    OR A
    SBC HL,BC
    LD (P32_COUNT),HL
    LD HL,(MR34_LENGTH+2)
    LD BC,(MR34_SPLIT+2)
    SBC HL,BC
    LD (P32_COUNT+2),HL
    LD HL,(MR34_METHOD)
    LD DE,(MR34_METHOD+2)
    CALL pv32_slice
    RET C
    PUSH DE
    PUSH HL
    LD HL,MR34_METHOD
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (MR34_METHOD),HL
    LD (MR34_METHOD+2),DE
    ; SUPER uses the lexical package. Qualified A::SUPER uses A.
    LD HL,(MR34_PART)
    LD DE,(MR34_PART+2)
    CALL scalar32_capture
    RET C
    LD HL,S32_CACHE+8
    LD DE,G32_RANGE
    LD BC,12
    LDIR
    LD HL,(S32_CACHE+16)
    LD DE,(S32_CACHE+18)
    LD BC,5
    OR A
    SBC HL,BC
    JR NC,mro34_super_length
    DEC DE
mro34_super_length:
    BIT 7,D
    JR NZ,mro34_explicit_class
    LD (MR34_SPLIT),HL
    LD (MR34_SPLIT+2),DE
    LD BC,(G32_RANGE+4)
    ADD HL,BC
    LD (G32_RANGE+4),HL
    EX DE,HL
    LD BC,(G32_RANGE+6)
    ADC HL,BC
    LD (G32_RANGE+6),HL
    LD HL,mro34_super_text
    LD B,5
mro34_super_compare:
    PUSH BC
    PUSH HL
    CALL glob32_read_byte
    POP HL
    POP BC
    RET C
    CP (HL)
    JR NZ,mro34_explicit_class
    INC HL
    DJNZ mro34_super_compare
    LD HL,(MR34_SPLIT)
    LD DE,(MR34_SPLIT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,mro34_qualified_super
    LD A,1
    LD (MR34_SKIP),A
    LD HL,(X32_OP+24)
    LD DE,(X32_OP+26)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,mro34_super_package_retain
    CALL object32_main
    JR mro34_super_package_ready
mro34_super_package_retain:
    CALL sv32_retain
mro34_super_package_ready:
    RET C
    PUSH DE
    PUSH HL
    LD HL,MR34_PART
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    JR mro34_explicit_class
mro34_qualified_super:
    ; Only a component named SUPER has special meaning.
    LD HL,(MR34_SPLIT)
    LD DE,(MR34_SPLIT+2)
    LD BC,2
    OR A
    SBC HL,BC
    JR NC,mro34_super_prefix_length
    DEC DE
mro34_super_prefix_length:
    BIT 7,D
    JR NZ,mro34_explicit_class
    LD (P32_COUNT),HL
    LD (P32_COUNT+2),DE
    LD HL,0
    LD (P32_OFFSET),HL
    LD (P32_OFFSET+2),HL
    ; Check both separators immediately before SUPER.
    LD HL,(G32_RANGE+4)
    LD DE,7
    OR A
    SBC HL,DE
    LD (G32_RANGE+4),HL
    JR NC,mro34_super_separator
    LD HL,(G32_RANGE+6)
    DEC HL
    LD (G32_RANGE+6),HL
mro34_super_separator:
    CALL glob32_read_byte
    RET C
    CP 58
    JR NZ,mro34_explicit_class
    CALL glob32_read_byte
    RET C
    CP 58
    JR NZ,mro34_explicit_class
    LD A,1
    LD (MR34_SKIP),A
    LD HL,(MR34_PART)
    LD DE,(MR34_PART+2)
    CALL pv32_slice
    RET C
    PUSH DE
    PUSH HL
    LD HL,MR34_PART
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
mro34_explicit_class:
    LD HL,(MR34_PART)
    LD DE,(MR34_PART+2)
    CALL mro34_class_name
    RET C
    PUSH DE
    PUSH HL
    LD HL,MR34_CLASS
    CALL sv32_clear_owner
    LD HL,MR34_PART
    CALL NC,sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (MR34_CLASS),HL
    LD (MR34_CLASS+2),DE
    RET
mro34_super_text:
    DB "SUPER"

mro34_resolve:
    LD HL,(MR34_CLASS)
    LD DE,(MR34_CLASS+2)
    CALL mro34_class_name
    RET C
    PUSH DE
    PUSH HL
    LD HL,MR34_CLASS
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (MR34_CLASS),HL
    LD (MR34_CLASS+2),DE
    CALL mro34_prepare
    RET C
mro34_resolve_prepared:
    LD A,(MR34_SKIP)
    OR A
    JR NZ,mro34_resolve_parents
    LD HL,MR34_CLASS
    LD DE,MR34_CURRENT
    LD BC,4
    LDIR
    CALL mro34_find_current
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
mro34_resolve_parents:
    CALL mro53_has_parents
    RET C
    JR Z,mro53_universal
    CALL mro34_build
    RET C
    CALL mro34_find
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET NZ
mro53_universal:
    CALL mro53_universal_class
    RET C
    CALL mro53_has_parents
    RET C
    JR NZ,mro53_universal_graph
    ; The helper left CURRENT at the canonical UNIVERSAL class.
    JP mro34_find_current
mro53_universal_graph:
    CALL mro34_build
    RET C
    JP mro34_find

; No parent means no DFS graph to build. Still observe a present @ISA so
; assignments through aliases retain the ordinary inheritance validation.
mro53_has_parents:
    LD HL,MR34_CLASS
    LD DE,MR34_CURRENT
    LD BC,4
    LDIR
    LD HL,mro34_isa_text
    LD BC,3
    CALL mro34_key_text
    CALL NC,mro34_array_key
    RET C
    CALL mro34_lookup_key
    RET C
    LD (MR34_PARENT),HL
    LD (MR34_PARENT+2),DE
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL inheritance34_observe_parent
    CALL av32_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    RET

mro34_universal_order:
    CALL mro53_universal_class
    RET C
    JP mro34_build
mro53_universal_class:
    LD HL,MR34_SEEN
    CALL sv32_clear_owner
    RET C
    LD HL,MR34_ORDER
    CALL sv32_clear_owner
    RET C
    LD HL,(MR34_STACK)
    LD DE,(MR34_STACK+2)
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,vec_delete
    RET C
    LD HL,0
    LD (MR34_STACK),HL
    LD (MR34_STACK+2),HL
    LD HL,MR34_CLASS
    CALL sv32_clear_owner
    RET C
    LD HL,mro34_universal_text
    LD DE,S32_BYTES
    LD BC,9
    LDIR
    LD HL,9
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (MR34_CLASS),HL
    LD (MR34_CLASS+2),DE
    XOR A
    LD (MR34_SKIP),A
    RET
mro34_universal_text:
    DB "UNIVERSAL"

object34_resolve:
    JP autoload35_method
; CODE references in method position bypass class lookup and even accept
; unblessed invocants. The invocant remains the first user argument.
object34_code_method:
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    LD (OB32_TARGET),HL
    LD (OB32_TARGET+2),DE
    LD HL,X32_LIST_BEGIN
    CALL source32_increment
    RET C
    LD HL,(OB32_TARGET)
    LD DE,(OB32_TARGET+2)
    JP run32_call_value

mro34_init:
    PUSH HL
    LD HL,MR34_ORDER
    LD DE,MR34_ORDER+1
    LD BC,95
    LD (HL),0
    LDIR
    POP HL
    RET

; Non-creating lookup in the globals' package index. Missing class strings
; must not become real packages merely because isa/can was called.
mro34_class_exists:
    LD HL,MR34_CLASS
    LD DE,MR34_CURRENT
    LD BC,4
    LDIR
    LD HL,0
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (MR34_KEY),HL
    LD (MR34_KEY+2),DE
    CALL mro34_key_join
    RET C
    CALL mro34_class_name
    RET C
    PUSH DE
    PUSH HL
    LD HL,MR34_KEY
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET C
    LD (MR34_KEY),HL
    LD (MR34_KEY+2),DE
    CALL sv32_view
    CALL NC,sv32_payload_id
    RET C
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    CALL sv32_view
    RET C
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    CALL hv32_raw_get
    RET C
    PUSH DE
    PUSH HL
    LD HL,MR34_KEY
    CALL sv32_clear_owner
    POP HL
    POP DE
    RET

; Each class is added once. Seen values are IV stack-depth+1 while active,
; and zero after completion. An active duplicate is a cycle, not a diamond.
mro34_seen_key:
    LD HL,(MR34_CURRENT)
    LD DE,(MR34_CURRENT+2)
    CALL scalar32_key
    RET C
    LD (MR34_VISIT),HL
    LD (MR34_VISIT+2),DE
    CALL sv32_view
    RET C
    CALL sv32_payload_id
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD HL,(MR34_SEEN)
    LD DE,(MR34_SEEN+2)
    JP hv32_get
mro34_seen:
    CALL mro34_seen_key
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,mro34_seen_new
    CALL scalar32_number
    RET C
    LD A,H
    OR L
    JR NZ,mro34_seen_cycle
    LD HL,MR34_VISIT
    CALL sv32_clear_owner
    RET C
    XOR A
    RET
mro34_seen_new:
    LD BC,(MR34_DEPTH)
    INC BC
    CALL sv32_make_iv
    RET C
    LD (MR34_STATE),HL
    LD (MR34_STATE+2),DE
    LD (H32_VALUE),HL
    LD (H32_VALUE+2),DE
    LD HL,(MR34_SEEN)
    LD DE,(MR34_SEEN+2)
    CALL hv32_set
    PUSH AF
    LD HL,(MR34_STATE)
    LD DE,(MR34_STATE+2)
    CALL sv32_release
    LD HL,MR34_VISIT
    CALL sv32_clear_owner
    POP AF
    RET C
    LD A,1
    OR A
    RET
mro34_seen_cycle:
    DEC HL
    LD (MR34_CYCLE_START),HL
    LD D,H
    LD E,L
    LD HL,(MR34_DEPTH)
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,101
    OR A
    SBC HL,DE
mro34_cycle_remainder:
    OR A
    SBC HL,BC
    JR NC,mro34_cycle_remainder
    ADD HL,BC
    ADD HL,DE
    LD (VC_INDEX),HL
    LD HL,0
    LD (VC_INDEX+2),HL
    LD HL,MR34_VISIT
    CALL sv32_clear_owner
    RET C
    LD HL,(MR34_STACK)
    LD DE,(MR34_STACK+2)
    CALL vec_read
    RET C
    LD HL,VC_ITEM
    LD DE,MR34_CURRENT
    LD BC,4
    LDIR
    JP mro34_cycle_error
mro34_finish_visit:
    ; The walk still has the current frame's class in CURRENT.
    CALL mro34_seen_key
    RET C
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD (HL),0
    INC HL
    LD (HL),0
    LD HL,MR34_VISIT
    JP sv32_clear_owner
