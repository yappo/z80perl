U51_DIAG_BUFFER EQU 0xEA40
unicode51_usage:
    CP 19
    JP NC,core51_usage
    SUB 11
    LD B,A
    LD HL,unicode51_usage_table
unicode51_usage_scan:
    LD A,B
    OR A
    JR Z,unicode51_usage_found
    LD E,(HL)
    LD D,0
    INC HL
    ADD HL,DE
    DJNZ unicode51_usage_scan
unicode51_usage_found:
    LD C,(HL)
    LD B,0
    INC HL
    JR unicode51_message
unicode51_wide_error:
    LD HL,MR34_PART
    CALL sv32_clear_owner
    JP C,universal34_failed
    LD HL,0
    LD (S32_LOCAL_LENGTH),HL
    CALL scalar32_local_pv
    JP C,universal34_failed
    LD (MR34_PART),HL
    LD (MR34_PART+2),DE
    LD HL,unicode51_wide_text
    LD BC,unicode51_wide_end-unicode51_wide_text
unicode51_message:
    PUSH BC
    LD DE,U51_DIAG_BUFFER
    LDIR
    POP BC
    LD HL,U51_DIAG_BUFFER
    CALL universal34_message_append
    JP C,universal34_failed
    JP universal34_message_error
unicode51_wide_text:
    DB "Wide character in subroutine entry"
unicode51_wide_end:
unicode51_usage_table:
    DB 24,"Usage: utf8::is_utf8(sv)"
    DB 22,"Usage: utf8::valid(sv)"
    DB 24,"Usage: utf8::upgrade(sv)"
    DB 36,"Usage: utf8::downgrade(sv, failok=0)"
    DB 23,"Usage: utf8::encode(sv)"
    DB 23,"Usage: utf8::decode(sv)"
    DB 34,"Usage: utf8::native_to_unicode(sv)"
    DB 34,"Usage: utf8::unicode_to_native(sv)"

core51_usage:
    LD HL,core51_many
    LD BC,23
    LD DE,(UN34_COUNT)
    LD A,D
    OR A
    JR NZ,core51_usage_prefix
    LD A,E
    CP 2
    JR NC,core51_usage_prefix
    LD HL,core51_few
    LD BC,25
core51_usage_prefix:
    LD DE,U51_DIAG_BUFFER
    LDIR
    PUSH DE
    LD A,(UN34_NATIVE)
    SUB 19
    LD B,A
    LD HL,core51_usage_names
core51_usage_scan:
    LD A,B
    OR A
    JR Z,core51_usage_name
    LD E,(HL)
    LD D,0
    INC HL
    ADD HL,DE
    DJNZ core51_usage_scan
core51_usage_name:
    LD C,(HL)
    LD B,0
    INC HL
    POP DE
    LDIR
    EX DE,HL
    LD DE,U51_DIAG_BUFFER
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,U51_DIAG_BUFFER
    JP unicode51_message
core51_many:
    DB "Too many arguments for "
core51_few:
    DB "Not enough arguments for "
core51_usage_names:
    DB 3,"chr",3,"ord",6,"length",5,"index",6,"rindex",6,"substr"
