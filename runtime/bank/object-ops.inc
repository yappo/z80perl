; Live SV+24 owns a class-name buffer. Refcount-zero changes that field
; into the pending-release link only after releasing the class owner.
OB32_NAME EQU 0xC780
OB32_TEMP EQU 0xC784
OB32_RESULT EQU 0xC788
OB32_TARGET EQU 0xC78C
OB32_KEY EQU 0xC790
OB32_INDEX EQU 0xC794
OB32_TEXT EQU 0xC798
OB32_FRAME EQU 0xC7A0
OB32_ERROR EQU 0xC7E0
OB32_MODE EQU 0xC7E1
MM_E_METHOD EQU 37
MM_E_OBJECT EQU 38

object32_class:
    CALL sv32_view
    RET C
    LD DE,24
    ADD HL,DE
    JP named32_read_id
; Called with HL=SV+7 after the count reaches zero. Return that same view.
object32_release_class:
    PUSH HL
    LD DE,17
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR Z,object32_release_none
    CALL buf_release
    POP HL
    RET C
    LD HL,(V32_ARGUMENT)
    LD DE,(V32_ARGUMENT+2)
    CALL sv32_raw_view
    RET C
    LD DE,7
    ADD HL,DE
    XOR A
    RET
object32_release_none:
    POP HL
    XOR A
    RET
object32_clear:
    LD HL,OB32_NAME
    CALL sv32_clear_owner
    RET C
    LD HL,OB32_TEMP
    CALL sv32_clear_owner
    RET C
    LD HL,OB32_RESULT
    CALL sv32_clear_owner
    RET C
    LD HL,OB32_TEXT
    JP sv32_clear_owner
object32_failed:
    LD (OB32_ERROR),A
    CALL object32_clear
    LD A,(OB32_ERROR)
    SCF
    RET
object32_bad:
    LD A,MM_E_OBJECT
    JP object32_failed
; Owned PV for literal main. Used when no compile-time package was set.
object32_main:
    LD HL,object32_main_text
    LD DE,S32_BYTES
    LD BC,4
    LDIR
    LD HL,4
    LD (S32_LOCAL_LENGTH),HL
    JP scalar32_local_pv
object32_main_text:
    DB "main"
; Borrowed scalar -> owned class display PV. Reference class arguments
; are unsupported; do not stringify an object and treat it as a package.
object32_name:
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_RV
    JP Z,object32_bad
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL scalar32_key
    RET C
    LD (OB32_TEMP),HL
    LD (OB32_TEMP+2),DE
    CALL sv32_view
    RET C
    LD DE,16
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,object32_normalize
    CALL object32_main
    JR object32_name_ready
object32_normalize:
    LD HL,(OB32_TEMP)
    LD DE,(OB32_TEMP+2)
    CALL sv32_retain
object32_name_ready:
    JP C,object32_failed
    LD (OB32_NAME),HL
    LD (OB32_NAME+2),DE
    LD HL,OB32_TEMP
    CALL sv32_clear_owner
    RET C
    LD HL,(OB32_NAME)
    LD DE,(OB32_NAME+2)
    RET
run32_bless:
    LD A,(X32_OP+16)
    CP 2
    JR NZ,object32_bless_default
    CALL run32_pop_right
    RET C
    CALL object32_name
    JP C,object32_failed
    JR object32_bless_reference
object32_bless_default:
    LD HL,(X32_OP+24)
    LD DE,(X32_OP+26)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,object32_bless_package
    CALL object32_main
    RET C
    LD (OB32_NAME),HL
    LD (OB32_NAME+2),DE
    JR object32_bless_reference
object32_bless_package:
    CALL object32_name
    JP C,object32_failed
object32_bless_reference:
    LD HL,(OB32_NAME)
    LD DE,(OB32_NAME+2)
    CALL stash32_runtime_class
    JP C,object32_failed
    PUSH DE
    PUSH HL
    LD HL,OB32_NAME
    CALL sv32_clear_owner
    POP HL
    POP DE
    JP C,object32_failed
    LD (OB32_NAME),HL
    LD (OB32_NAME+2),DE
    CALL run32_pop_left
    JP C,object32_failed
    XOR A
    CALL alias32_resolve
    JP C,object32_failed
    CALL sv32_view
    JP C,object32_failed
    LD A,(HL)
    CP V32_RV
    JP NZ,object32_bad
    CALL sv32_payload_id
    LD (OB32_TARGET),HL
    LD (OB32_TARGET+2),DE
    CALL sv32_view
    JP C,object32_failed
    INC HL
    BIT 7,(HL)
    JR Z,object32_bless_writable
    LD A,V32_E_READONLY
    JP object32_failed
object32_bless_writable:
    ; Retain the new name before releasing or changing the old one.
    LD HL,(OB32_NAME)
    LD DE,(OB32_NAME+2)
    CALL sv32_view
    JP C,object32_failed
    CALL sv32_payload_id
    LD (OB32_KEY),HL
    LD (OB32_KEY+2),DE
    CALL buf_retain
    JP C,object32_failed
    LD HL,(OB32_TARGET)
    LD DE,(OB32_TARGET+2)
    CALL object32_class
    JP C,object32_bless_rollback
    LD A,H
    OR L
    OR D
    OR E
    JR Z,object32_bless_store
    CALL buf_release
    JP C,object32_bless_rollback
object32_bless_store:
    LD HL,(OB32_TARGET)
    LD DE,(OB32_TARGET+2)
    CALL sv32_view
    JP C,object32_bless_rollback
    LD DE,24
    ADD HL,DE
    EX DE,HL
    LD HL,OB32_KEY
    LD BC,4
    LDIR
    CALL object32_clear
    RET C
    LD HL,(X32_LEFT)
    LD DE,(X32_LEFT+2)
    JP run32_push_borrowed
object32_bless_rollback:
    PUSH AF
    LD HL,(OB32_KEY)
    LD DE,(OB32_KEY+2)
    CALL buf_release
    POP AF
    JP object32_failed

; A scalar RV already captured in S32_CACHE. Return its class buffer or 0.
object32_captured_class:
    LD HL,(S32_CACHE+8)
    LD DE,(S32_CACHE+10)
    JP object32_class
object32_ref:
    CALL object32_captured_class
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,run32_ref_name
    CALL sv32_make_pv
    RET C
    JP run32_push_owned
object32_print:
    CALL object32_captured_class
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,object32_print_plain
    CALL scalar32_print_buffer
    RET C
    LD A,(S32_PORT)
    LD C,A
    LD B,0
    LD A,61
    OUT (C),A
object32_print_plain:
    CALL scalar32_local
    RET C
    LD HL,S32_BYTES
    LD DE,(S32_LOCAL_LENGTH)
    JP scalar32_emit
object32_string:
    CALL object32_captured_class
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JP Z,scalar32_string_local
    CALL sv32_make_pv
    RET C
    LD (OB32_TEXT),HL
    LD (OB32_TEXT+2),DE
    CALL scalar32_local
    JP C,object32_failed
    ; Prefix '=' to the small TYPE(identity) text, not to the class bytes.
    LD BC,(S32_LOCAL_LENGTH)
    LD HL,S32_BYTES
    ADD HL,BC
    LD D,H
    LD E,L
    DEC HL
    LDDR
    LD A,61
    LD (S32_BYTES),A
    LD HL,(S32_LOCAL_LENGTH)
    INC HL
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    JP C,object32_failed
    LD (OB32_TEMP),HL
    LD (OB32_TEMP+2),DE
    LD (P32_OTHER),HL
    LD (P32_OTHER+2),DE
    LD HL,(OB32_TEXT)
    LD DE,(OB32_TEXT+2)
    CALL pv32_concat
    JP C,object32_failed
    PUSH DE
    PUSH HL
    CALL object32_clear
    POP HL
    POP DE
    RET

; Method arguments are laid out as name, invocant, user args. The name is
; excluded from @_ but remains in the consumed call input range.
run32_method:
    CALL run32_mark_top
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_CALL_BEGIN
    LD BC,4
    LDIR
    LD HL,X32_LIST_BEGIN
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_RV
    JP Z,object32_bad
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL scalar32_key
    RET C
    LD (OB32_TEXT),HL
    LD (OB32_TEXT+2),DE
    LD HL,X32_LIST_BEGIN
    CALL source32_increment
    JP C,object32_failed
    LD HL,X32_LIST_BEGIN
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    JP C,object32_failed
    CALL scalar32_capture
    JP C,object32_failed
    LD A,(S32_CACHE)
    CP V32_RV
    JR Z,object32_method_object
    OR A
    JP Z,object32_bad
    CP V32_PV
    JR NZ,object32_method_class_scalar
    LD HL,(S32_CACHE+16)
    LD DE,(S32_CACHE+18)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,object32_bad
object32_method_class_scalar:
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL object32_name
    JP C,object32_failed
    JR object32_method_class
object32_method_object:
    CALL object32_captured_class
    JP C,object32_failed
    LD A,H
    OR L
    OR D
    OR E
    JP Z,object32_bad
    CALL sv32_make_pv
    JP C,object32_failed
    LD (OB32_NAME),HL
    LD (OB32_NAME+2),DE
object32_method_class:
    LD HL,(OB32_NAME)
    LD DE,(OB32_NAME+2)
    LD A,130
    CALL namespace32_name
    JP C,object32_failed
    PUSH DE
    PUSH HL
    LD HL,OB32_NAME
    CALL sv32_clear_owner
    POP HL
    POP DE
    JP C,object32_failed
    LD (OB32_NAME),HL
    LD (OB32_NAME+2),DE
    LD HL,0x3A3A
    LD (S32_BYTES),HL
    LD HL,2
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    JP C,object32_failed
    LD (OB32_TEMP),HL
    LD (OB32_TEMP+2),DE
    LD (P32_OTHER),HL
    LD (P32_OTHER+2),DE
    LD HL,(OB32_NAME)
    LD DE,(OB32_NAME+2)
    CALL pv32_concat
    JP C,object32_failed
    LD (OB32_RESULT),HL
    LD (OB32_RESULT+2),DE
    LD (NS32_PREFIX),HL
    LD (NS32_PREFIX+2),DE
    LD HL,(OB32_TEXT)
    LD DE,(OB32_TEXT+2)
    LD A,132
    CALL namespace32_name
    JP C,object32_failed
    PUSH DE
    PUSH HL
    LD HL,OB32_NAME
    CALL sv32_clear_owner
    POP HL
    POP DE
    JP C,object32_failed
    LD (OB32_NAME),HL
    LD (OB32_NAME+2),DE
    CALL sv32_view
    JP C,object32_failed
    CALL sv32_payload_id
    LD (H32_KEY),HL
    LD (H32_KEY+2),DE
    LD HL,(X32_GLOBAL_ID)
    LD DE,(X32_GLOBAL_ID+2)
    CALL hv32_get
    JP C,object32_failed
    LD A,H
    OR L
    OR D
    OR E
    JR Z,object32_missing_method
    PUSH DE
    PUSH HL
    CALL object32_clear
    POP HL
    POP DE
    RET C
    JP run32_call_value
object32_missing_method:
    LD A,(X32_OP+3)
    AND 1
    JP NZ,module32_missing_import
    LD A,MM_E_METHOD
    JP object32_failed

; caller reads saved call sites, not the currently executing package.
run32_caller:
    CALL run32_list_context
    RET C
    LD (OB32_MODE),A
    LD HL,0
    LD (OB32_INDEX),HL
    LD A,(X32_OP+16)
    OR A
    JR Z,object32_caller_frame
object32_caller_depth:
    CALL run32_pop_left
    RET C
    CALL scalar32_number
    RET C
    BIT 7,H
    JP NZ,object32_caller_outside
    LD (OB32_INDEX),HL
object32_caller_frame:
    LD HL,(OB32_INDEX)
    LD (CR32_DEPTH),HL
    LD HL,0
    LD (CR32_DEPTH+2),HL
    LD HL,(X32_CALLS)
    LD DE,(X32_CALLS+2)
    CALL caller32_real_frame
    RET C
    OR A
    JP Z,object32_caller_module
object32_caller_found:
    LD HL,VC_ITEM
    LD DE,OB32_FRAME
    LD BC,64
    LDIR
    CALL caller32_prepare_frame
    RET C
    LD A,(OB32_FRAME+60)
    CP 4
    JP NC,caller32_synthetic_source
    LD HL,(OB32_FRAME+52)
    LD DE,(OB32_FRAME+54)
    CALL op32_view
    RET C
    PUSH HL
    LD DE,20
    ADD HL,DE
    LD DE,OB32_KEY
    LD BC,4
    LDIR
    POP HL
    LD DE,24
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR Z,object32_caller_main
    ; Symbolic call OPs store a namespace prefix, including its final ::.
    ; caller returns the package name without that separator.
    PUSH DE
    PUSH HL
    LD HL,(OB32_FRAME+52)
    LD DE,(OB32_FRAME+54)
    CALL op32_view
    LD A,(HL)
    POP HL
    POP DE
    CP 34
    JR Z,object32_caller_prefix
    CP 128
    JR Z,object32_caller_prefix
    CP 129
    JR Z,object32_caller_prefix
    JR object32_caller_push_package
object32_caller_prefix:
    CALL sv32_clone
    RET C
    PUSH DE
    PUSH HL
    CALL sv32_view
    LD DE,16
    ADD HL,DE
    PUSH HL
    CALL exception32_decrement
    POP HL
    CALL exception32_decrement
    POP HL
    POP DE
    CALL run32_push_owned
    JR object32_caller_package_ready
object32_caller_push_package:
    CALL sv32_clone
    RET C
    CALL run32_push_owned
    JR object32_caller_package_ready
object32_caller_main:
    CALL object32_main
    RET C
    CALL run32_push_owned
object32_caller_package_ready:
    RET C
    LD A,(OB32_MODE)
    OR A
    RET Z
    LD HL,(OB32_FRAME+4)
    LD DE,(OB32_FRAME+6)
    CALL unit32_view
    RET C
    LD DE,28
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR Z,object32_caller_default_file
    CALL sv32_make_pv
    JR object32_caller_file_ready
object32_caller_default_file:
    LD HL,object32_case_text
    LD DE,S32_BYTES
    LD BC,7
    LDIR
    LD HL,7
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
object32_caller_file_ready:
    RET C
    CALL run32_push_owned
    RET C
    LD HL,(OB32_KEY)
    LD DE,(OB32_KEY+2)
    LD A,H
    OR L
    OR D
    OR E
    LD BC,1
    JR Z,object32_caller_line
    CALL location32_view
    RET C
    LD DE,4
    ADD HL,DE
    LD C,(HL)
    INC HL
    LD B,(HL)
object32_caller_line:
    LD A,(OB32_FRAME+60)
    CP 4
    JR C,object32_caller_line_ready
    LD A,(OB32_FRAME+63)
    CP 1
    JR Z,object32_caller_line_ready
    LD BC,0
object32_caller_line_ready:
    LD H,B
    LD L,C
    CALL sv32_make_iv
    RET C
    CALL run32_push_owned
    RET C
    LD A,(X32_OP+16)
    OR A
    RET Z
    JP caller32_details
object32_caller_module:
    CALL module32_caller
    RET C
    OR A
    JP NZ,object32_caller_found
object32_caller_outside:
    LD A,(OB32_MODE)
    OR A
    RET NZ
    CALL sv32_new
    RET C
    JP run32_push_owned
object32_case_text:
    DB "case.pl"
