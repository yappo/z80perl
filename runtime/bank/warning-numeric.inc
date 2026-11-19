; Check operands while the value stack still owns them. If a hook runs, its
; managed diagnostic row retains the next operand index. Resumption retries
; the OP before it has changed any lvalue or consumed an operand.
WN41_OP EQU 0xC730
WN41_INDEX EQU 0xC734
WN41_END EQU 0xC738
WN41_VALUE EQU 0xC73C
WN41_NUMERIC EQU 0xCFE0
WN41_UNDEF EQU 0xCFE1
WN41_CATEGORY EQU 0xCFE2
WN41_REVERSE EQU 0xCFE3
WN41_NAME EQU 0xCFE4
WN41_NODE EQU 0xCFE8
WN41_FREEZE EQU 0xCFEC
WN56_ELEMENT EQU 0xCFF2
WN56_NEGATIVE EQU 0xCFF3
WN56_INDEX EQU 0xCFF4
WN56_AMBIGUOUS EQU 0xCFF8
warning41_numeric_pair:
    LD A,26
    CALL warning41_enabled
    RET C
    PUSH AF
    CALL warning41_is_string
    POP BC
    LD A,0
    JR NZ,warning41_category_ready
    LD A,B
warning41_category_ready:
    LD (WN41_NUMERIC),A
    LD A,82
    CALL warning41_enabled
    RET C
    LD (WN41_UNDEF),A
    LD B,A
    LD A,(WN41_NUMERIC)
    OR B
    RET Z
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_length
    RET C
    CALL warning56_operand_end
    LD (WN41_END),HL
    LD (WN41_END+2),DE
    LD HL,(WN41_OP)
    LD BC,(X32_CURRENT)
    OR A
    SBC HL,BC
    JR NZ,warning41_numeric_start
    LD HL,(WN41_OP+2)
    LD BC,(X32_CURRENT+2)
    SBC HL,BC
    JR Z,warning41_numeric_next
warning41_numeric_start:
    CALL warning41_operand_order
    RET C
    LD HL,X32_CURRENT
    LD DE,WN41_OP
    LD BC,4
    LDIR
    LD A,(X32_OP)
    CP 165
    JP Z,warning59_reverse_begin
    LD HL,(WN41_END)
    LD DE,(WN41_END+2)
    CALL warning41_arity
    LD A,(WN41_REVERSE)
    OR A
    JR Z,warning41_numeric_start_index
    LD BC,1
warning41_numeric_start_index:
    OR A
    SBC HL,BC
    JR NC,warning41_numeric_start_ready
    DEC DE
warning41_numeric_start_ready:
    LD (WN41_INDEX),HL
    LD (WN41_INDEX+2),DE
    CALL warning56_array_ambiguity
    RET C
warning41_numeric_next:
    LD HL,(WN41_INDEX)
    LD DE,(WN41_END)
    OR A
    SBC HL,DE
    LD HL,(WN41_INDEX+2)
    LD DE,(WN41_END+2)
    SBC HL,DE
    JP NC,warning41_numeric_done
    CALL io49_before_offset
    RET C
    OR A
    RET NZ
    LD HL,WN41_INDEX
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    CALL scalar32_capture
    RET C
    LD HL,S32_ID
    LD DE,WN41_VALUE
    LD BC,4
    LDIR
    CALL warning41_is_string
    JR Z,warning42_numeric_kind
    CALL warning42_string_undef
    JR Z,warning41_numeric_undef
warning42_numeric_kind:
    LD A,(S32_CACHE)
    OR A
    JR Z,warning41_numeric_undef
    CP V32_PV
    JR NZ,warning41_numeric_advance
    LD A,(WN41_NUMERIC)
    OR A
    JR Z,warning41_numeric_advance
    CALL scalar32_pv_range
    RET C
    CALL nc39_get
    RET C
    OR A
    JR NZ,warning41_numeric_advance
    LD HL,S32_CACHE+8
    LD DE,N39_ORIGINAL_A
    LD BC,12
    LDIR
    XOR A
    LD (N39_PARSE_MODE),A
    CALL n39_parse
    RET C
    LD A,(N39_PARSE_VALID)
    CP 2
    JR Z,warning41_numeric_advance
    LD A,(X32_OP)
    CP 12
    JR NZ,warning41_numeric_invalid
    CALL warning41_negative_string
    RET C
    OR A
    JR Z,warning41_numeric_advance
warning41_numeric_invalid:
    LD A,26
    LD (WN41_CATEGORY),A
    LD A,(WN41_NUMERIC)
    JR warning41_numeric_emit
warning41_numeric_undef:
    LD A,82
    LD (WN41_CATEGORY),A
    LD A,(WN41_UNDEF)
    OR A
    JR Z,warning41_numeric_advance
warning41_numeric_emit:
    CP 2
    LD A,0
    JR NZ,warning41_numeric_mode
    INC A
warning41_numeric_mode:
    LD (X32_DIAG_FATAL),A
    CALL warning41_operand_name
    RET C
    CALL warning42_prepare
    RET C
    CALL warning41_next_operand
    CALL warning41_numeric_message
    RET C
    OR A
    RET NZ
    CALL warning42_finish
    RET C
    JR warning41_numeric_next
warning41_numeric_advance:
    CALL warning41_next_operand
    JR warning41_numeric_next
warning41_numeric_done:
    LD HL,0
    LD (WN41_OP),HL
    LD (WN41_OP+2),HL
    XOR A
    RET

; A negative read length dies before conversion of its optional offset.
io49_before_offset:
    LD A,(X32_OP)
    CP 145
    JR NZ,io49_no_check
    LD A,(X32_OP+16)
    CP 4
    JR NZ,io49_no_check
    LD HL,(WN41_END)
    LD DE,(WN41_INDEX)
    OR A
    SBC HL,DE
    DEC HL
    LD A,H
    OR L
    JR NZ,io49_no_check
    JP io49_check_length
io49_no_check:
    XOR A
    RET

; pp_hot.c pp_add and pp.c arithmetic/do_ncmp first try the right PV
; with SvIV_please_nomg. Undef is not converted by that macro; its warning
; occurs later in the left-to-right NV path. String operators keep that order.
warning41_operand_order:
    XOR A
    LD (WN41_REVERSE),A
    LD A,(X32_OP)
    CP 90
    JR Z,warning56_substr_order
    CP 145
    RET Z
    CP 146
    JR Z,warning49_io_order
    CP 12
    RET Z
    CALL warning41_is_string
    RET NZ
    LD HL,(WN41_END)
    LD DE,(WN41_END+2)
    LD A,H
    OR L
    DEC HL
    JR NZ,warning41_order_index
    DEC DE
warning41_order_index:
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),DE
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_PV
    LD A,0
    JR NZ,warning41_order_ready
    INC A
warning41_order_ready:
    LD (WN41_REVERSE),A
    OR A
    RET
warning49_io_order:
    ; pp_sys.c converts seek whence before offset; read is left to right.
    CALL warning41_arity
    LD A,C
    DEC A
    JR warning41_order_ready
warning56_substr_order:
    ; pp_substr converts length before offset. Replacement is a string.
    CALL warning41_arity
    LD A,C
    DEC A
    JR warning41_order_ready
warning41_next_operand:
    LD A,(WN41_REVERSE)
    OR A
    LD HL,WN41_INDEX
    JP Z,run32_inc_cell
    LD HL,(WN41_END)
    LD DE,(WN41_INDEX)
    OR A
    SBC HL,DE
    LD A,L
    CP 1
    JR NZ,warning41_order_finished
    LD HL,WN41_INDEX
    JP slice32_decrement_cell
warning41_order_finished:
    LD HL,WN41_END
    LD DE,WN41_INDEX
    LD BC,4
    LDIR
    XOR A
    RET

warning41_operand_name:
    XOR A
    LD (WN56_ELEMENT),A
    LD HL,0
    LD (WN41_NAME),HL
    LD (WN41_NAME+2),HL
    LD A,(X32_OP)
    CP 165
    JP Z,warning59_reverse_name
    CP 90
    JP Z,warning49_io_operand
    CP 28
    JP Z,warning49_io_operand
    CP 145
    JR Z,warning49_io_operand
    CP 146
    JR Z,warning49_io_operand
    LD HL,(X32_OP+8)
    LD DE,(X32_OP+10)
    LD (WN41_NODE),HL
    LD (WN41_NODE+2),DE
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL op32_view
    RET C
    PUSH HL
    LD HL,(WN41_END)
    LD DE,(WN41_INDEX)
    OR A
    SBC HL,DE
    LD A,L
    CP 1
    POP HL
    JR NZ,warning41_operand_node
    LD A,(X32_OP)
    CP 166
    JR Z,warning41_operand_node
    CP 172
    JR Z,warning41_operand_node
    CP 173
    JR Z,warning41_operand_node
    CP 168
    JR Z,warning41_operand_node
    CP 164
    JR Z,warning41_operand_node
    CP 163
    JR Z,warning41_operand_node
    CP 142
    JR Z,warning41_operand_node
    CP 141
    JR Z,warning41_operand_node
    CP 12
    JR Z,warning41_operand_node
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL op32_view
    RET C
warning41_operand_node:
    LD A,(HL)
    CP 51
    JP Z,warning56_array_name
    CP 3
    JR Z,warning41_operand_binding
    CP 4
    JR Z,warning41_operand_binding
    CP 56
    JR Z,warning41_operand_binding
    XOR A
    RET
warning41_operand_binding:
    LD DE,16
    ADD HL,DE
    CALL named32_read_id
    CALL binding32_read
    RET C
    LD HL,B32_CACHE
    LD DE,WN41_NAME
    LD BC,4
    LDIR
    XOR A
    RET
warning49_io_operand:
    ; IO children are fixed scalar arguments linked by op_sibling.
    LD HL,(WN41_END)
    LD DE,(WN41_INDEX)
    OR A
    SBC HL,DE
    LD A,(X32_OP+16)
    LD B,A
    LD A,(X32_OP)
    CP 90
    LD A,B
    JR NZ,warning56_operand_ordinal
    CP 4
    JR NZ,warning56_operand_ordinal
    DEC A
warning56_operand_ordinal:
    SUB L
    LD B,A
    LD HL,(X32_OP+8)
    LD DE,(X32_OP+10)
warning49_io_operand_next:
    PUSH BC
    CALL op32_view
    POP BC
    RET C
    LD A,B
    OR A
    JP Z,warning41_operand_node
    PUSH BC
    LD DE,12
    ADD HL,DE
    CALL named32_read_id
    POP BC
    DJNZ warning49_io_operand_next
    CALL op32_view
    RET C
    JP warning41_operand_node
warning41_numeric_message:
    CALL diagnostic32_location
    RET C
    CALL hook32_lookup
    RET C
    LD A,(X32_DIAG_FATAL)
    OR A
    JR Z,warning41_message_warn
    CALL exception32_begin_message
    JR warning41_message_sink
warning41_message_warn:
    CALL hook32_capture
warning41_message_sink:
    RET C
    LD A,0xF1
    LD (S32_PORT),A
    LD A,(EX32_CAPTURE)
    OR A
    JR Z,warning41_message_text
    XOR A
    LD (S32_PORT),A
warning41_message_text:
    LD A,(WN41_CATEGORY)
    CP 82
    JR Z,warning41_message_undef
    LD HL,warning41_argument_text
    CALL warning41_text
    LD HL,(WN41_VALUE)
    LD DE,(WN41_VALUE+2)
    CALL warning41_display
    RET C
    LD HL,warning41_numeric_text
    CALL warning41_text
    JR warning41_message_operation
warning41_message_undef:
    LD HL,warning41_undef_text
    CALL warning41_text
    LD HL,(WN41_NAME)
    LD DE,(WN41_NAME+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,warning41_message_in
    PUSH DE
    PUSH HL
    LD A,32
    CALL exception32_emit_byte
    POP HL
    POP DE
    CALL warning56_print_name
    RET C
warning41_message_in:
    LD HL,warning41_in_text
    CALL warning41_text
warning41_message_operation:
    LD A,(X32_OP)
    LD HL,warning41_operation_names
warning41_find_operation:
    CP (HL)
    JR Z,warning41_operation_found
    INC HL
    INC HL
    INC HL
    JR warning41_find_operation
warning41_operation_found:
    INC HL
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL warning41_text
    CALL diagnostic32_suffix_only
    RET C
    LD A,(EX32_CAPTURE)
    OR A
    CALL NZ,exception32_end_message
    RET C
    LD HL,X32_EXTRA
    CALL sv32_clear_owner
    RET C
    CALL hook32_start
    RET C
    OR A
    JR NZ,warning41_save_continuation
    LD A,(X32_DIAG_FATAL)
    OR A
    RET Z
    CALL exception32_uncaught_die
    RET C
    LD A,MM_E_DIE
    SCF
    RET
warning41_save_continuation:
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_length
    RET C
    LD A,H
    OR L
    DEC HL
    JR NZ,warning41_hook_last
    DEC DE
warning41_hook_last:
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),DE
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_read
    RET C
    LD A,2
    LD (VC_ITEM+11),A
    LD HL,WN41_INDEX
    LD DE,VC_ITEM+12
    LD BC,4
    LDIR
    LD A,(WN41_REVERSE)
    LD (VC_ITEM+16),A
    LD A,(WN56_AMBIGUOUS)
    LD (VC_ITEM+18),A
    CALL warning42_save
    LD A,(X32_OP)
    CP 2
    JR Z,warning47_print_frame
    CP 150
    JR NZ,warning47_frame_ready
warning47_print_frame:
    CALL warning41_print_save
    RET C
warning47_frame_ready:
    LD HL,(HK32_FRAMES)
    LD DE,(HK32_FRAMES+2)
    CALL vec_write
    RET C
    CALL io47_print_transferred
    CALL warning42_transferred
    LD A,1
    OR A
    RET
warning41_hook_resume:
    CALL warning42_finish
    RET C
    LD A,(HK32_ROW+18)
    LD (WN56_AMBIGUOUS),A
    LD HL,HK32_RESUME_OP
    LD DE,I49_CAST_OP
    LD BC,4
    LDIR
    LD A,1
    LD (I49_TARGET_READY),A
    LD A,(HK32_ROW+16)
    LD (WN41_REVERSE),A
    LD HL,HK32_RESUME_OP
    LD DE,WN41_OP
    LD BC,4
    LDIR
    LD HL,HK32_RESUME_OP
    LD DE,X32_NEXT
    LD BC,4
    LDIR
    LD HL,HK32_ROW+12
    LD DE,WN41_INDEX
    LD BC,4
    LDIR
    LD HL,HK32_VALUE
    CALL sv32_clear_owner
    RET C
    LD A,1
    OR A
    RET
warning59_lc_text:
    DB "lc",0
warning59_exit_text:
    DB "exit",0
warning41_argument_text:
    DB 'Argument "',0
warning41_numeric_text:
    DB '" isn',39,'t numeric in ',0
warning41_undef_text:
    DB 'Use of uninitialized value',0
warning41_in_text:
    DB ' in ',0
warning59_quotemeta_text:
    DB "quotemeta",0
warning59_ucfirst_text:
    DB "ucfirst",0
warning41_operation_names:
    DB 172
    DW warning59_quotemeta_text
    DB 173
    DW warning59_ucfirst_text
    DB 168
    DW warning59_lc_text
    DB 166
    DW warning59_exit_text
    DB 165
    DW warning59_reverse_text
    DB 164
    DW warning59_uc_text
    DB 163
    DW warning59_sleep_text
    DB 90
    DW warning56_substr_text
    DB 145
    DW warning49_read_text
    DB 146
    DW warning49_seek_text
    DB 150
    DW warning41_print_text
    DB 142
    DW warning42_srand_text
    DB 141
    DW warning42_rand_text
    DB 2
    DW warning41_print_text
    DB 7
    DW warning41_add
    DB 8
    DW warning41_subtract
    DB 9
    DW warning41_multiply
    DB 10
    DW warning41_divide
    DB 17
    DW warning41_eq
    DB 18
    DW warning41_ne
    DB 19
    DW warning41_lt
    DB 20
    DW warning41_le
    DB 21
    DW warning41_gt
    DB 22
    DW warning41_ge
    DB 40
    DW warning41_cmp
    DB 12
    DW warning41_negate_text
    DB 27
    DW warning41_concat_text
    DB 28
    DW warning41_concat_text
    DB 41
    DW warning41_seq_text
    DB 42
    DW warning41_sne_text
    DB 43
    DW warning41_slt_text
    DB 44
    DW warning41_sle_text
    DB 45
    DW warning41_sgt_text
    DB 46
    DW warning41_sge_text
    DB 47
    DW warning41_scmp_text
warning41_negate_text:
    DB "negation (-)",0
warning56_substr_text:
    DB "substr",0
warning49_read_text:
    DB "read",0
warning49_seek_text:
    DB "seek",0
warning41_concat_text:
    DB "concatenation (.) or string",0
warning41_seq_text:
    DB "string eq",0
warning41_sne_text:
    DB "string ne",0
warning41_slt_text:
    DB "string lt",0
warning41_sle_text:
    DB "string le",0
warning41_sgt_text:
    DB "string gt",0
warning41_sge_text:
    DB "string ge",0
warning41_scmp_text:
    DB "string comparison (cmp)",0
warning41_print_text:
    DB "print",0
warning41_add:
    DB 'addition (+)',0
warning41_subtract:
    DB 'subtraction (-)',0
warning41_multiply:
    DB 'multiplication (*)',0
warning41_divide:
    DB 'division (/)',0
warning41_eq:
    DB 'numeric eq (==)',0
warning41_ne:
    DB 'numeric ne (!=)',0
warning41_lt:
    DB 'numeric lt (<)',0
warning41_le:
    DB 'numeric le (<=)',0
warning41_gt:
    DB 'numeric gt (>)',0
warning41_ge:
    DB 'numeric ge (>=)',0
warning41_cmp:
    DB 'numeric comparison (<=>)',0

warning41_text:
    LD A,(HL)
    OR A
    RET Z
    CALL exception32_emit_byte
    INC HL
    JR warning41_text

; Freeze values from the NV/string conversion path before entering a hook.
; A right-PV preliminary conversion has not yet consumed the left operand.
; In particular,
; changing $x inside __WARN__ must not replace the number used by $x + 1.
; A fatal conversion is performed on a copy so the original PV stays intact.
warning41_freeze_legacy:
    LD HL,(WN41_VALUE)
    LD DE,(WN41_VALUE+2)
    CALL sv32_retain
    RET C
    LD (X32_EXTRA),HL
    LD (X32_EXTRA+2),DE
    LD A,(WN41_REVERSE)
    OR A
    JR Z,warning41_freeze_left_first
    LD HL,(WN41_INDEX)
    LD DE,(WN41_INDEX+2)
    JR warning41_freeze_start
warning41_freeze_left_first:
    LD A,(X32_OP)
    CP 165
    JP Z,warning59_reverse_freeze
    LD HL,(WN41_END)
    LD DE,(WN41_END+2)
    CALL warning41_arity
    OR A
    SBC HL,BC
    JR NC,warning41_freeze_start
    DEC DE
warning41_freeze_start:
    LD (WN41_FREEZE),HL
    LD (WN41_FREEZE+2),DE
warning41_freeze_next:
    LD HL,WN41_FREEZE
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_get
    RET C
    XOR A
    CALL alias32_resolve
    RET C
    LD A,(X32_DIAG_FATAL)
    OR A
    JR Z,warning41_freeze_number
    CALL sv32_clone
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
warning41_freeze_number:
    PUSH DE
    PUSH HL
    CALL warning41_is_string
    POP HL
    POP DE
    JR NZ,warning41_freeze_string
    CALL n39_load
    RET C
    CALL n39_make
    JR warning41_freeze_value
warning41_freeze_string:
    CALL scalar32_string
warning41_freeze_value:
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    LD (A32_VALUE),HL
    LD (A32_VALUE+2),DE
    LD HL,WN41_FREEZE
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(X32_VALUES)
    LD DE,(X32_VALUES+2)
    CALL av32_set
    RET C
    LD HL,X32_LEFT
    CALL sv32_clear_owner
    RET C
    LD HL,X32_RIGHT
    CALL sv32_clear_owner
    RET C
    LD HL,(WN41_FREEZE)
    LD DE,(WN41_INDEX)
    OR A
    SBC HL,DE
    LD HL,(WN41_FREEZE+2)
    LD DE,(WN41_INDEX+2)
    SBC HL,DE
    JR NC,warning41_freeze_done
    LD HL,WN41_FREEZE
    CALL run32_inc_cell
    JR warning41_freeze_next
warning41_freeze_done:
    XOR A
    RET

; sv.c S_sv_display: bounded byte rendering in the C locale. The source is
; not modified; at most 56 output columns plus one expanded byte and ellipsis.
warning41_display:
    CALL scalar32_capture
    RET C
    CALL scalar32_pv_range
    RET C
    LD HL,0
    LD (S32_LOCAL_LENGTH),HL
warning41_display_next:
    LD HL,(S32_LENGTH)
    LD DE,(S32_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,warning41_display_end
    LD A,(S32_LOCAL_LENGTH)
    CP 56
    JR NC,warning41_display_more
    CALL warning41_mask_byte
    RET C
    BIT 7,A
    JR Z,warning41_display_ascii
    AND 127
    PUSH AF
    LD A,77
    CALL warning41_display_put
    LD A,45
    CALL warning41_display_put
    POP AF
warning41_display_ascii:
    LD B,110
    CP 10
    JR Z,warning41_display_escape
    LD B,114
    CP 13
    JR Z,warning41_display_escape
    LD B,102
    CP 12
    JR Z,warning41_display_escape
    LD B,92
    CP 92
    JR Z,warning41_display_escape
    LD B,48
    OR A
    JR Z,warning41_display_escape
    CP 32
    JR C,warning41_display_control
    CP 127
    JR C,warning41_display_character
warning41_display_control:
    XOR 64
    LD B,A
    LD A,94
    JR warning41_display_prefix
warning41_display_escape:
    LD A,92
warning41_display_prefix:
    CALL warning41_display_put
    LD A,B
warning41_display_character:
    CALL warning41_display_put
    LD HL,S32_POSITION
    CALL run32_inc_cell
    LD HL,S32_LENGTH
    CALL slice32_decrement_cell
    JR warning41_display_next
warning41_display_more:
    LD A,46
    CALL warning41_display_put
    CALL warning41_display_put
    CALL warning41_display_put
warning41_display_end:
    XOR A
    RET
warning41_display_put:
    CALL exception32_emit_byte
    PUSH HL
    LD HL,(S32_LOCAL_LENGTH)
    INC HL
    LD (S32_LOCAL_LENGTH),HL
    POP HL
    RET

warning41_arity:
    LD BC,2
    LD A,(X32_OP)
    CP 90
    JR Z,warning56_substr_arity
    CP 28
    JR NZ,warning56_arity_fixed
    LD BC,(X32_OP+16)
    RET
warning56_arity_fixed:
    CP 145
    JR NZ,warning49_arity_ready
    LD BC,(X32_OP+16)
    DEC BC
    DEC BC
    RET
warning49_arity_ready:
    CP 166
    JR Z,warning42_unary
    CP 172
    JR Z,warning42_unary
    CP 173
    JR Z,warning42_unary
    CP 168
    JR Z,warning42_unary
    CP 164
    JR Z,warning42_unary
    CP 163
    JR Z,warning42_unary
    CP 142
    JR Z,warning42_unary
    CP 141
    JR Z,warning42_unary
    CP 12
    RET NZ
warning42_unary:
    DEC BC
    RET
warning56_substr_arity:
    LD A,(X32_OP+16)
    CP 2
    RET NZ
    DEC BC
    RET
warning56_operand_end:
    LD A,(X32_OP)
    CP 90
    RET NZ
    LD A,(X32_OP+16)
    CP 4
    RET NZ
    JP caller32_depth_decrement
warning41_is_string:
    LD A,(X32_OP)
    CP 165
    JR Z,warning41_is_string_yes
    CP 172
    JR Z,warning41_is_string_yes
    CP 173
    JR Z,warning41_is_string_yes
    CP 168
    JR Z,warning41_is_string_yes
    CP 164
    JR Z,warning41_is_string_yes
    CP 28
    JR Z,warning41_is_string_yes
    CP 142
    JR Z,warning41_is_string_yes
    CP 27
    JR Z,warning41_is_string_yes
    CP 41
    JR C,warning41_is_string_no
    CP 48
    JR NC,warning41_is_string_no
warning41_is_string_yes:
    LD A,1
    OR A
    RET
warning41_is_string_no:
    XOR A
    RET
warning42_srand_text:
    DB "srand",0
; Invalid strings starting with a sign or identifier have Perl's string
; negation behavior, rather than numeric conversion.
warning41_negative_string:
    LD HL,(WN41_VALUE)
    LD DE,(WN41_VALUE+2)
    CALL scalar32_capture
    RET C
    CALL scalar32_pv_range
    RET C
    LD HL,(S32_LENGTH)
    LD DE,(S32_LENGTH+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,warning41_negative_number
    CALL warning41_mask_byte
    RET C
    CP 43
    JR Z,warning41_is_string_no
    CP 45
    JR Z,warning41_is_string_no
    CP 95
    JR Z,warning41_is_string_no
    CP 65
    JR C,warning41_negative_number
    CP 91
    JR C,warning41_is_string_no
    CP 97
    JR C,warning41_negative_number
    CP 123
    JR C,warning41_is_string_no
warning41_negative_number:
    LD A,1
    OR A
    RET

warning42_rand_text:
    DB "rand",0

warning59_sleep_text:
    DB "sleep",0

warning59_uc_text:
    DB "uc",0

warning59_reverse_text:
    DB "reverse",0
warning59_reverse_begin:
    CALL run32_mark_top
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,WN41_INDEX
    LD BC,4
    LDIR
    JP warning41_numeric_next

warning59_reverse_name:
    CALL run32_mark_top
    RET C
    LD HL,X32_LIST_BEGIN
    LD DE,X32_START
    LD BC,4
    LDIR
    LD HL,WN41_INDEX
    LD DE,X32_INDEX
    LD BC,4
    LDIR
    JP warning41_print_name

warning59_reverse_freeze:
    CALL run32_mark_top
    RET C
    LD HL,(X32_LIST_BEGIN)
    LD DE,(X32_LIST_BEGIN+2)
    JP warning41_freeze_start
