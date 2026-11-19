; ListUtil.xs first: scalar block calls with dynamically localized $_.
; Arguments retain their original scalar identities, including element aliases.
first59_prototype:
    LD A,6
    LD (FN32_CACHE+63),A
    LD A,14
    LD (FN32_CACHE+62),A
    LD HL,1
    LD (FN32_CACHE+54),HL
    ; max is the number of fixed positions before the slurpy list.
    LD (FN32_CACHE+60),HL
    XOR A
    JP globwarn36_stub_flags_ready
first59_native:
    LD HL,(UN34_COUNT)
    LD DE,(UN34_COUNT+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,first59_usage
    LD HL,0
    LD (A32_INDEX),HL
    LD (A32_INDEX+2),HL
    LD HL,(UN34_ARGS)
    LD DE,(UN34_ARGS+2)
    CALL av32_get
    JP C,universal34_failed
    LD (UN34_ARG),HL
    LD (UN34_ARG+2),DE
    CALL first59_validate
    JP C,universal34_failed
    LD A,(UN34_STAGE)
    OR A
    JR Z,first59_explicit_arguments
    LD A,1
    LD (X32_BIND_MODE),A
    CALL call32_arguments
    CALL NC,sv32_retain
    JR first59_arguments_ready
first59_explicit_arguments:
    CALL av32_new
first59_arguments_ready:
    JP C,universal34_failed
    LD (MR34_TEMP),HL
    LD (MR34_TEMP+2),DE
    LD HL,1
    LD (UN34_NUMBER),HL
    LD HL,0
    LD (UN34_NUMBER+2),HL
first59_next:
    LD HL,(UN34_NUMBER)
    LD DE,(UN34_COUNT)
    OR A
    SBC HL,DE
    LD HL,(UN34_NUMBER+2)
    LD DE,(UN34_COUNT+2)
    SBC HL,DE
    JP NC,universal34_undef
    LD HL,UN34_NUMBER
    LD DE,A32_INDEX
    LD BC,4
    LDIR
    LD HL,(UN34_ARGS)
    LD DE,(UN34_ARGS+2)
    CALL av32_get
    JP C,universal34_failed
    LD (UN34_INVOCANT),HL
    LD (UN34_INVOCANT+2),DE
    LD (CB59_DEFAULT),HL
    LD (CB59_DEFAULT+2),DE
    LD HL,UN34_ARG
    LD DE,CB59_METHOD
    LD BC,4
    LDIR
    LD HL,MR34_TEMP
    LD DE,CB59_ARGS
    LD BC,4
    LDIR
    LD A,(UN34_STAGE)
    OR A
    JR Z,first59_native_block
    CALL callback59_code_default
    JR first59_block_done
first59_native_block:
    CALL callback59_code_default_explicit
first59_block_done:
    JP C,universal34_failed
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    CALL scalar32_truth
    JP C,universal34_failed
    PUSH AF
    LD HL,MR34_PART
    CALL sv32_clear_owner
    POP BC
    JP C,universal34_failed
    LD A,B
    OR A
    JR NZ,first59_found
    LD HL,UN34_NUMBER
    CALL source32_increment
    JP C,universal34_failed
    JR first59_next
first59_found:
    LD HL,(UN34_INVOCANT)
    LD DE,(UN34_INVOCANT+2)
    CALL sv32_retain
    JP C,universal34_failed
    JP universal34_result
first59_usage:
    LD HL,first59_usage_text
    LD BC,first59_usage_end-first59_usage_text
first59_error:
    LD (S32_LOCAL_LENGTH),BC
    LD DE,S32_BYTES
    LDIR
    CALL scalar32_local_pv
    JP C,universal34_failed
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    JP universal34_message_error
first59_usage_text:
    DB "Usage: List::Util::first(block, ...)"
first59_usage_end:

first59_validate:
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_RV
    JR Z,first59_reference
    CP V32_GV
    JR Z,first59_glob
    CP V32_PV
    JR NZ,first59_not_reference
    CALL first59_prefix
    RET C
    LD HL,(UN34_ARG)
    LD DE,(UN34_ARG+2)
    LD B,0
    XOR A
    CALL symbolref32_lookup
    RET C
    LD (UN34_INVOCANT),HL
    LD (UN34_INVOCANT+2),DE
    LD HL,MR34_PART
    CALL sv32_clear_owner
    RET C
    LD BC,0
    LD (NS32_PREFIX),BC
    LD (NS32_PREFIX+2),BC
    LD HL,(UN34_INVOCANT)
    LD DE,(UN34_INVOCANT+2)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,first59_not_reference
    CALL scalar32_capture
    RET C
    LD A,(S32_CACHE)
    CP V32_RV
    JR NZ,first59_not_reference
first59_reference:
    LD HL,(S32_CACHE+8)
    LD DE,(S32_CACHE+10)
    CALL cv32_follow
    JR NC,first59_validate_cv
    CP V32_E_TYPE
    RET NZ
    JR first59_not_reference
first59_glob:
    LD HL,(S32_ID)
    LD DE,(S32_ID+2)
    CALL globwarn32_cv
    RET C
    OR A
    JR Z,first59_not_reference
first59_validate_cv:
    PUSH DE
    PUSH HL
    CALL sv32_view
    JR C,first59_validate_pop
    INC HL
    LD A,(HL)
    LD B,A
    AND 64
    XOR 64
    LD (UN34_STAGE),A
    LD A,B
    AND 68
    JR NZ,first59_validate_pop
    LD DE,15
    ADD HL,DE
    CALL named32_read_id
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,first59_validate_pop
    POP HL
    POP DE
    LD HL,first59_undefined_text
    LD BC,first59_undefined_end-first59_undefined_text
    JP first59_error
first59_validate_pop:
    POP HL
    POP DE
    RET C
    CALL sv32_make_rv
    RET C
    LD (MR34_KEY),HL
    LD (MR34_KEY+2),DE
    LD (UN34_ARG),HL
    LD (UN34_ARG+2),DE
    XOR A
    RET
first59_not_reference:
    LD HL,first59_reference_text
    LD BC,first59_reference_end-first59_reference_text
    JP first59_error
first59_reference_text:
    DB "Not a subroutine reference"
first59_reference_end:
first59_undefined_text:
    DB "Undefined subroutine in first"
first59_undefined_end:

; sv_2cv resolves a bare string in the package at the call site.
first59_prefix:
    LD HL,0
    LD (NS32_PREFIX),HL
    LD (NS32_PREFIX+2),HL
    LD A,(X32_OP)
    CP 34
    JR Z,first59_prefix_from_call
    CP 128
    JR Z,first59_prefix_from_call
    LD HL,(X32_OP+20)
    LD DE,(X32_OP+22)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    CALL location32_view
    RET C
    LD DE,32
    ADD HL,DE
    CALL named32_read_id
    LD (UN34_INVOCANT),HL
    LD (UN34_INVOCANT+2),DE
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,0x3A3A
    LD (S32_BYTES),HL
    LD HL,2
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    RET C
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    LD (P32_OTHER),HL
    LD (P32_OTHER+2),DE
    LD HL,(UN34_INVOCANT)
    LD DE,(UN34_INVOCANT+2)
    CALL pv32_concat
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
    LD (NS32_PREFIX),HL
    LD (NS32_PREFIX+2),DE
    XOR A
    RET
first59_prefix_from_call:
    LD HL,X32_OP+24
    LD DE,NS32_PREFIX
    LD BC,4
    LDIR
    XOR A
    RET
