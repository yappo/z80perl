; Generic comparisons suspend at one of numbered continuation states.
; Saved state contains no CPU instruction address.
; A sort frame owns a byte vector (+60), length 144, holding PM32 scratch.
; It in turn owns work vectors A/B/RUNS; their SV IDs borrow from input AV.
; The byte buffer is never resized after creation and fits one physical
; block/page. Each copy obtains a fresh checked view and holds it only for
; the synchronous LDIR. Nested sort/calls may freely overwrite PM32 scratch.
merge32_resume:
    LD HL,(LP32_FRAME+60)
    LD DE,(LP32_FRAME+62)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,merge32_resume_new
    ; Interpret the previous comparator's captured scalar before restoring
    ; merge scratch. An empty return has the existing undef numeric value 0.
    LD HL,(LP32_FRAME+56)
    LD DE,(LP32_FRAME+58)
    CALL av32_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,merge32_resume_order
    CALL list32_previous_index
    LD HL,(LP32_FRAME+56)
    LD DE,(LP32_FRAME+58)
    CALL av32_get
    RET C
    CALL n39_integer_order
    RET C
merge32_resume_order:
    LD (SO32_ORDER),HL
    LD HL,0
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),HL
    CALL list32_replace_capture
    RET C
    CALL merge32_state_load
    RET C
    LD HL,(SO32_ORDER)
    LD A,H
    OR L
    JR Z,merge32_resume_zero
    LD A,1
    BIT 7,H
    JR NZ,merge32_resume_zero
    INC A
merge32_resume_zero:
    LD (PM32_ORDER),A
    CALL perlmerge32_dispatch
    JR merge32_resume_save

merge32_resume_new:
    LD HL,(LP32_FRAME+40)
    LD DE,(LP32_FRAME+42)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,merge32_resume_allocate
    LD A,3
    CALL merge32_sort
    RET C
    JP list32_finish
merge32_resume_allocate:
    LD BC,1
    CALL vec_new
    RET C
    LD (LP32_FRAME+60),HL
    LD (LP32_FRAME+62),DE
    CALL loop32_write
    JR NC,merge32_resume_published
    PUSH AF
    LD HL,(LP32_FRAME+60)
    LD DE,(LP32_FRAME+62)
    CALL vec_delete
    POP AF
    RET
merge32_resume_published:
    LD HL,PM32_BYTES
    LD (VC_COUNT),HL
    LD HL,0
    LD (VC_COUNT+2),HL
    LD HL,(LP32_FRAME+60)
    LD DE,(LP32_FRAME+62)
    CALL vec_resize
    RET C
    LD HL,PM32_ARRAY_A
    LD DE,PM32_ARRAY_A+1
    LD BC,PM32_BYTES-1
    LD (HL),0
    LDIR
    CALL perlmerge32_body
merge32_resume_save:
    ; Preserve the body error or yield status while publishing every child
    ; owner, including partially completed allocation, before returning.
    PUSH AF
    CALL merge32_state_save
    POP BC
    RET C
    PUSH BC
    POP AF
    RET C
    CP 255
    JR Z,merge32_resume_yielded
    JP list32_finish
merge32_resume_yielded:
    XOR A
    RET

merge32_state_view:
    LD HL,0
    LD (VC_INDEX),HL
    LD (VC_INDEX+2),HL
    LD HL,(LP32_FRAME+60)
    LD DE,(LP32_FRAME+62)
    JP vec_get
merge32_state_save:
    CALL merge32_state_view
    RET C
    EX DE,HL
    LD HL,PM32_ARRAY_A
    LD BC,PM32_BYTES
    LDIR
    XOR A
    RET
merge32_state_load:
    CALL merge32_state_view
    RET C
    LD DE,PM32_ARRAY_A
    LD BC,PM32_BYTES
    LDIR
    XOR A
    RET

perlmerge32_comparator:
    ; Keep transient owners until bindings have taken their own references.
    LD HL,(PM32_LEFT)
    LD DE,(PM32_LEFT+2)
    CALL sv32_retain
    RET C
    LD (X32_LEFT),HL
    LD (X32_LEFT+2),DE
    LD HL,(PM32_RIGHT)
    LD DE,(PM32_RIGHT+2)
    CALL sv32_retain
    RET C
    LD (X32_RIGHT),HL
    LD (X32_RIGHT+2),DE
    CALL sort32_block
    RET C
    LD A,255
    OR A
    RET

merge32_frame_cleanup:
    LD HL,(LP32_FRAME+60)
    LD DE,(LP32_FRAME+62)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL vec_length
    RET C
    LD A,H
    OR L
    OR D
    OR E
    JR Z,merge32_frame_delete
    CALL merge32_state_load
    RET C
    CALL merge32_cleanup
    RET C
    CALL merge32_state_save
    RET C
merge32_frame_delete:
    LD HL,(LP32_FRAME+60)
    LD DE,(LP32_FRAME+62)
    CALL vec_delete
    RET C
    LD HL,0
    LD (LP32_FRAME+60),HL
    LD (LP32_FRAME+62),HL
    XOR A
    RET
