; Label PVs are owned by the unit. An ordinary loop frame borrows its name
; at +52. List-block frames use the same bytes for their own state and are
; excluded from named-loop matching.
L59_LOOP EQU 0xEA34
L59_NAME EQU 0xEA38
lexer59_label:
    LD HL,TOK_LABEL
    CALL parser32_token_position
    RET C
    OR A
    RET Z
    CALL source32_take
    LD A,TOK_LABEL
    CALL lexer32_text_token
    RET C
    LD A,1
    OR A
    RET
semantic32_59_label:
    CALL semantic32_second
    RET C
    LD HL,0
    CALL compile32_rhs
    RET C
    LD HL,CC32_FRAME+4
    LD DE,L59_NAME
    LD BC,4
    LDIR
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
label59_find_loop:
    LD (L59_LOOP),HL
    LD (L59_LOOP+2),DE
    CALL op32_view
    RET C
    LD A,(HL)
    CP 65
    JR Z,label59_loop_found
    CP 15
    JR NZ,label59_plain
    LD DE,8
    ADD HL,DE
    CALL named32_read_id
    JR label59_find_loop
label59_loop_found:
    LD A,155
    CALL semantic32_setup
    LD A,1
    LD (CC32_NODE+2),A
    LD HL,CC32_SEM+8
    LD DE,CC32_NODE+8
    LD BC,4
    LDIR
    LD HL,L59_NAME
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    LD HL,(L59_LOOP)
    LD DE,(L59_LOOP+2)
    CALL op32_view
    RET C
    LD DE,4
    ADD HL,DE
    LD DE,CC32_NODE+4
    LD BC,4
    LDIR
    CALL semantic32_make
    RET C
    LD HL,CC32_NEW_OP
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(L59_LOOP)
    LD DE,(L59_LOOP+2)
    LD A,4
    CALL semantic32_edge
    RET C
    LD HL,CC32_NEW_OP
    LD DE,CC32_SEM+8
    LD BC,4
    LDIR
    XOR A
    RET
label59_plain:
    LD A,155
    CALL semantic32_setup
    LD HL,L59_NAME
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    LD HL,CC32_SEM
    LD DE,CC32_NODE+4
    LD BC,4
    LDIR
    LD HL,CC32_SEM+8
    LD DE,CC32_NODE+8
    LD BC,4
    LDIR
    CALL semantic32_make
    RET C
    LD HL,CC32_NEW_OP
    LD DE,CC32_SEM
    LD BC,4
    LDIR
    LD HL,CC32_NEW_OP
    LD DE,CC32_SEM+8
    LD BC,4
    LDIR
    XOR A
    RET
semantic32_59_last:
    XOR A
    JR label59_control
semantic32_59_next:
    LD A,1
    JR label59_control
semantic32_59_redo:
    LD A,2
label59_control:
    CALL semantic32_loop_control
    RET C
    LD HL,1
    CALL compile32_rhs
    RET C
    LD HL,CC32_FRAME+4
    LD DE,CC32_EDGE_VALUE
    LD BC,4
    LDIR
    LD HL,(CC32_SEM+8)
    LD DE,(CC32_SEM+10)
    LD A,16
    JP semantic32_edge
semantic32_59_goto_label:
    CALL semantic32_first
    RET C
    LD A,156
    CALL semantic32_setup
    LD HL,1
    CALL compile32_rhs
    RET C
    LD HL,CC32_FRAME+4
    LD DE,CC32_NODE+16
    LD BC,4
    LDIR
    JP semantic32_leaf
label59_run:
    LD A,(X32_OP+2)
    OR A
    RET Z
    CALL loop32_top
    RET C
    LD HL,X32_OP+16
    LD DE,LP32_FRAME+52
    LD BC,4
    LDIR
    JP loop32_write
; Return Z if the current named request accepts the ordinary top frame.
label59_matches:
    LD HL,(X32_OP+16)
    LD DE,(X32_OP+18)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD DE,4
    ADD HL,DE
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    LD HL,(LP32_FRAME+52)
    LD DE,(LP32_FRAME+54)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,label59_compare
    LD A,1
    OR A
    RET
label59_compare:
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,BF_DST_ID
    LD BC,4
    LDIR
    LD HL,(BF_DST_ID)
    LD DE,(BF_DST_ID+2)
    CALL buf_length
    RET C
    LD BC,(BF_COUNT)
    OR A
    SBC HL,BC
    JR NZ,label59_different
    EX DE,HL
    LD BC,(BF_COUNT+2)
    SBC HL,BC
    JR NZ,label59_different
    CALL symbol32_zero_positions
    JP buf_compare
label59_different:
    LD A,1
    OR A
    RET

lexer59_control_name:
    LD A,(CC32_LEX_PREVIOUS)
    CP TOK_LAST
    JR Z,lexer59_control_identifier
    CP TOK_NEXT
    JR Z,lexer59_control_identifier
    CP TOK_REDO
    JR Z,lexer59_control_identifier
    CP TOK_GOTO
    JR Z,lexer59_control_identifier
    XOR A
    RET
lexer59_control_identifier:
    CALL lexer32_identifier
    RET C
    LD A,1
    OR A
    RET
