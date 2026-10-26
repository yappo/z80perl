; Perl Computer errno: signed32 state, shared by $! and $^E. The fixed
; English table follows the pinned Darwin reference. No host errno is read.
V32_ERRSTATE EQU 22
ER42_NUMBER EQU 0xEFE0
ER42_NEW EQU 0xEFE4
errno42_init:
    PUSH HL
    LD HL,0
    LD (ER42_NUMBER),HL
    LD (ER42_NUMBER+2),HL
    POP HL
    RET
errno42_key:
    LD HL,(GS32_INPUT_KEY)
    LD DE,(GS32_INPUT_KEY+2)
    CALL buf_length
    RET C
    LD A,D
    OR E
    OR H
    JP NZ,hints40_not_key
    LD A,L
    CP 2
    JP NZ,hints40_not_key
    LD HL,0
    LD (RG36_POS),HL
    LD (RG36_POS+2),HL
    CALL regex36_key_byte
    RET C
    CP 36
    JP NZ,hints40_not_key
    CALL regex36_key_byte
    RET C
    CP 33
    JR Z,errno42_key_yes
    CP 5
    JP NZ,hints40_not_key
errno42_key_yes:
    LD A,1
    OR A
    RET
errno42_new:
    CALL sv32_new
    RET C
    PUSH HL
    LD HL,(V32_FRESH_VIEW)
    LD (HL),V32_ERRSTATE
    POP HL
    XOR A
    RET
errno42_resolve:
    LD A,(L32_MODE)
    OR A
    JR Z,errno42_read
    LD HL,(L32_CURRENT)
    LD DE,(L32_CURRENT+2)
    XOR A
    RET
errno42_number:
    LD HL,ER42_NUMBER
    LD DE,N39_R
    LD BC,4
    LDIR
    LD A,(ER42_NUMBER+3)
    ADD A,A
    SBC A,A
    LD B,4
errno42_sign:
    LD (DE),A
    INC DE
    DJNZ errno42_sign
    XOR A
    LD (N39_R+8),A
    RET
errno42_read:
    LD HL,L32_CURRENT
    LD DE,PS37_ALIAS
    LD BC,4
    LDIR
    LD HL,(L32_CURRENT)
    LD DE,(L32_CURRENT+2)
    CALL errno42_remember
    RET C
    LD HL,(ER42_NUMBER+2)
    LD A,H
    OR L
    JR NZ,errno42_unknown
    LD HL,(ER42_NUMBER)
    LD A,H
    OR A
    JR NZ,errno42_unknown
    LD A,L
    CP 108
    JR NC,errno42_unknown
    ADD HL,HL
    LD DE,errno42_messages
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    LD C,(HL)
    LD B,0
    INC HL
    CALL errno42_literal
    JR errno42_dual
errno42_unknown:
    CALL errno42_number
    LD HL,N39_A
    LD DE,N39_R
    CALL n39_copy_slot
    CALL n39_format
    RET C
    LD HL,(S32_LOCAL_LENGTH)
    LD DE,15
    ADD HL,DE
    LD (S32_LOCAL_LENGTH),HL
    CALL errno42_buffer
    RET C
    PUSH DE
    EX DE,HL
    LD HL,errno42_unknown_prefix
    LD BC,15
    LDIR
    LD HL,(S32_LOCAL_LENGTH)
    LD BC,15
    OR A
    SBC HL,BC
    LD B,H
    LD C,L
    LD HL,S32_BYTES
    LDIR
    POP HL
    CALL mm_map5
    CALL scalar32_string_value
errno42_dual:
    RET C
    LD (ER42_NEW),HL
    LD (ER42_NEW+2),DE
    CALL scalar32_capture
    JR C,errno42_read_failed
    CALL errno42_number
    LD A,1
    LD (N39_PARSE_VALID),A
    CALL nc39_put
    JR C,errno42_read_failed
    ; Numeric caching is mandatory for this dual value. A failed optional
    ; cache allocation must not silently turn errno into parsed text/zero.
    LD HL,(S32_CACHE+20)
    LD DE,(S32_CACHE+22)
    LD A,H
    OR L
    OR D
    OR E
    LD A,MM_E_CAPACITY
    SCF
    JR Z,errno42_read_failed
    LD HL,(ER42_NEW)
    LD DE,(ER42_NEW+2)
    JP pos37_read_cache
errno42_read_failed:
    PUSH AF
    LD HL,(ER42_NEW)
    LD DE,(ER42_NEW+2)
    CALL sv32_release
    POP AF
    RET
errno42_write:
    LD HL,(V32_SOURCE_ID)
    LD DE,(V32_SOURCE_ID+2)
    CALL n39_integer
    RET C
    LD HL,N39_R
    LD DE,ER42_NUMBER
    LD BC,4
    LDIR
    LD HL,(V32_DEST_ID)
    LD DE,(V32_DEST_ID+2)
    JP errno42_remember
errno42_local_scalar:
    LD A,131
    LD (LC32_KIND),A
    LD HL,(LC32_OLD)
    LD DE,(LC32_OLD+2)
    CALL errno42_remember
    RET C
    LD HL,ER42_NUMBER
    LD DE,LC40_HINTS
    LD BC,4
    LDIR
    XOR A
    RET
errno42_local_restore:
    LD HL,(VC_ITEM+4)
    LD DE,(VC_ITEM+6)
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    LD DE,ER42_NUMBER
    LD BC,4
    LDIR
    XOR A
    RET
errno42_remember:
    CALL sv32_view
    RET C
    LD DE,8
    ADD HL,DE
    EX DE,HL
    LD HL,ER42_NUMBER
    LD BC,4
    LDIR
    XOR A
    RET
errno42_unknown_prefix:
    DB "Unknown error: "

errno42_messages:
    DW errno42_message_0,errno42_message_1,errno42_message_2,errno42_message_3,errno42_message_4,errno42_message_5,errno42_message_6,errno42_message_7,errno42_message_8,errno42_message_9,errno42_message_10,errno42_message_11,errno42_message_12,errno42_message_13,errno42_message_14,errno42_message_15,errno42_message_16,errno42_message_17,errno42_message_18,errno42_message_19,errno42_message_20,errno42_message_21,errno42_message_22,errno42_message_23,errno42_message_24,errno42_message_25,errno42_message_26,errno42_message_27,errno42_message_28,errno42_message_29,errno42_message_30,errno42_message_31,errno42_message_32,errno42_message_33,errno42_message_34,errno42_message_35,errno42_message_36,errno42_message_37,errno42_message_38,errno42_message_39,errno42_message_40,errno42_message_41,errno42_message_42,errno42_message_43,errno42_message_44,errno42_message_45,errno42_message_46,errno42_message_47,errno42_message_48,errno42_message_49,errno42_message_50,errno42_message_51,errno42_message_52,errno42_message_53,errno42_message_54,errno42_message_55,errno42_message_56,errno42_message_57,errno42_message_58,errno42_message_59,errno42_message_60,errno42_message_61,errno42_message_62,errno42_message_63,errno42_message_64,errno42_message_65,errno42_message_66,errno42_message_67,errno42_message_68,errno42_message_69,errno42_message_70,errno42_message_71,errno42_message_72,errno42_message_73,errno42_message_74,errno42_message_75,errno42_message_76,errno42_message_77,errno42_message_78,errno42_message_79,errno42_message_80,errno42_message_81,errno42_message_82,errno42_message_83,errno42_message_84,errno42_message_85,errno42_message_86,errno42_message_87,errno42_message_88,errno42_message_89,errno42_message_90,errno42_message_91,errno42_message_92,errno42_message_93,errno42_message_94,errno42_message_95,errno42_message_96,errno42_message_97,errno42_message_98,errno42_message_99,errno42_message_100,errno42_message_101,errno42_message_102,errno42_message_103,errno42_message_104,errno42_message_105,errno42_message_106,errno42_message_107
errno42_message_0:
    DB 0
errno42_message_1:
    DB 23,79,112,101,114,97,116,105,111,110,32,110,111,116,32,112,101,114,109,105,116,116,101,100
errno42_message_2:
    DB 25,78,111,32,115,117,99,104,32,102,105,108,101,32,111,114,32,100,105,114,101,99,116,111,114,121
errno42_message_3:
    DB 15,78,111,32,115,117,99,104,32,112,114,111,99,101,115,115
errno42_message_4:
    DB 23,73,110,116,101,114,114,117,112,116,101,100,32,115,121,115,116,101,109,32,99,97,108,108
errno42_message_5:
    DB 18,73,110,112,117,116,47,111,117,116,112,117,116,32,101,114,114,111,114
errno42_message_6:
    DB 21,68,101,118,105,99,101,32,110,111,116,32,99,111,110,102,105,103,117,114,101,100
errno42_message_7:
    DB 22,65,114,103,117,109,101,110,116,32,108,105,115,116,32,116,111,111,32,108,111,110,103
errno42_message_8:
    DB 17,69,120,101,99,32,102,111,114,109,97,116,32,101,114,114,111,114
errno42_message_9:
    DB 19,66,97,100,32,102,105,108,101,32,100,101,115,99,114,105,112,116,111,114
errno42_message_10:
    DB 18,78,111,32,99,104,105,108,100,32,112,114,111,99,101,115,115,101,115
errno42_message_11:
    DB 25,82,101,115,111,117,114,99,101,32,100,101,97,100,108,111,99,107,32,97,118,111,105,100,101,100
errno42_message_12:
    DB 22,67,97,110,110,111,116,32,97,108,108,111,99,97,116,101,32,109,101,109,111,114,121
errno42_message_13:
    DB 17,80,101,114,109,105,115,115,105,111,110,32,100,101,110,105,101,100
errno42_message_14:
    DB 11,66,97,100,32,97,100,100,114,101,115,115
errno42_message_15:
    DB 21,66,108,111,99,107,32,100,101,118,105,99,101,32,114,101,113,117,105,114,101,100
errno42_message_16:
    DB 13,82,101,115,111,117,114,99,101,32,98,117,115,121
errno42_message_17:
    DB 11,70,105,108,101,32,101,120,105,115,116,115
errno42_message_18:
    DB 17,67,114,111,115,115,45,100,101,118,105,99,101,32,108,105,110,107
errno42_message_19:
    DB 33,79,112,101,114,97,116,105,111,110,32,110,111,116,32,115,117,112,112,111,114,116,101,100,32,98,121,32,100,101,118,105,99,101
errno42_message_20:
    DB 15,78,111,116,32,97,32,100,105,114,101,99,116,111,114,121
errno42_message_21:
    DB 14,73,115,32,97,32,100,105,114,101,99,116,111,114,121
errno42_message_22:
    DB 16,73,110,118,97,108,105,100,32,97,114,103,117,109,101,110,116
errno42_message_23:
    DB 29,84,111,111,32,109,97,110,121,32,111,112,101,110,32,102,105,108,101,115,32,105,110,32,115,121,115,116,101,109
errno42_message_24:
    DB 19,84,111,111,32,109,97,110,121,32,111,112,101,110,32,102,105,108,101,115
errno42_message_25:
    DB 30,73,110,97,112,112,114,111,112,114,105,97,116,101,32,105,111,99,116,108,32,102,111,114,32,100,101,118,105,99,101
errno42_message_26:
    DB 14,84,101,120,116,32,102,105,108,101,32,98,117,115,121
errno42_message_27:
    DB 14,70,105,108,101,32,116,111,111,32,108,97,114,103,101
errno42_message_28:
    DB 23,78,111,32,115,112,97,99,101,32,108,101,102,116,32,111,110,32,100,101,118,105,99,101
errno42_message_29:
    DB 12,73,108,108,101,103,97,108,32,115,101,101,107
errno42_message_30:
    DB 21,82,101,97,100,45,111,110,108,121,32,102,105,108,101,32,115,121,115,116,101,109
errno42_message_31:
    DB 14,84,111,111,32,109,97,110,121,32,108,105,110,107,115
errno42_message_32:
    DB 11,66,114,111,107,101,110,32,112,105,112,101
errno42_message_33:
    DB 32,78,117,109,101,114,105,99,97,108,32,97,114,103,117,109,101,110,116,32,111,117,116,32,111,102,32,100,111,109,97,105,110
errno42_message_34:
    DB 16,82,101,115,117,108,116,32,116,111,111,32,108,97,114,103,101
errno42_message_35:
    DB 32,82,101,115,111,117,114,99,101,32,116,101,109,112,111,114,97,114,105,108,121,32,117,110,97,118,97,105,108,97,98,108,101
errno42_message_36:
    DB 25,79,112,101,114,97,116,105,111,110,32,110,111,119,32,105,110,32,112,114,111,103,114,101,115,115
errno42_message_37:
    DB 29,79,112,101,114,97,116,105,111,110,32,97,108,114,101,97,100,121,32,105,110,32,112,114,111,103,114,101,115,115
errno42_message_38:
    DB 30,83,111,99,107,101,116,32,111,112,101,114,97,116,105,111,110,32,111,110,32,110,111,110,45,115,111,99,107,101,116
errno42_message_39:
    DB 28,68,101,115,116,105,110,97,116,105,111,110,32,97,100,100,114,101,115,115,32,114,101,113,117,105,114,101,100
errno42_message_40:
    DB 16,77,101,115,115,97,103,101,32,116,111,111,32,108,111,110,103
errno42_message_41:
    DB 30,80,114,111,116,111,99,111,108,32,119,114,111,110,103,32,116,121,112,101,32,102,111,114,32,115,111,99,107,101,116
errno42_message_42:
    DB 22,80,114,111,116,111,99,111,108,32,110,111,116,32,97,118,97,105,108,97,98,108,101
errno42_message_43:
    DB 22,80,114,111,116,111,99,111,108,32,110,111,116,32,115,117,112,112,111,114,116,101,100
errno42_message_44:
    DB 25,83,111,99,107,101,116,32,116,121,112,101,32,110,111,116,32,115,117,112,112,111,114,116,101,100
errno42_message_45:
    DB 23,79,112,101,114,97,116,105,111,110,32,110,111,116,32,115,117,112,112,111,114,116,101,100
errno42_message_46:
    DB 29,80,114,111,116,111,99,111,108,32,102,97,109,105,108,121,32,110,111,116,32,115,117,112,112,111,114,116,101,100
errno42_message_47:
    DB 47,65,100,100,114,101,115,115,32,102,97,109,105,108,121,32,110,111,116,32,115,117,112,112,111,114,116,101,100,32,98,121,32,112,114,111,116,111,99,111,108,32,102,97,109,105,108,121
errno42_message_48:
    DB 22,65,100,100,114,101,115,115,32,97,108,114,101,97,100,121,32,105,110,32,117,115,101
errno42_message_49:
    DB 30,67,97,110,39,116,32,97,115,115,105,103,110,32,114,101,113,117,101,115,116,101,100,32,97,100,100,114,101,115,115
errno42_message_50:
    DB 15,78,101,116,119,111,114,107,32,105,115,32,100,111,119,110
errno42_message_51:
    DB 22,78,101,116,119,111,114,107,32,105,115,32,117,110,114,101,97,99,104,97,98,108,101
errno42_message_52:
    DB 35,78,101,116,119,111,114,107,32,100,114,111,112,112,101,100,32,99,111,110,110,101,99,116,105,111,110,32,111,110,32,114,101,115,101,116
errno42_message_53:
    DB 32,83,111,102,116,119,97,114,101,32,99,97,117,115,101,100,32,99,111,110,110,101,99,116,105,111,110,32,97,98,111,114,116
errno42_message_54:
    DB 24,67,111,110,110,101,99,116,105,111,110,32,114,101,115,101,116,32,98,121,32,112,101,101,114
errno42_message_55:
    DB 25,78,111,32,98,117,102,102,101,114,32,115,112,97,99,101,32,97,118,97,105,108,97,98,108,101
errno42_message_56:
    DB 27,83,111,99,107,101,116,32,105,115,32,97,108,114,101,97,100,121,32,99,111,110,110,101,99,116,101,100
errno42_message_57:
    DB 23,83,111,99,107,101,116,32,105,115,32,110,111,116,32,99,111,110,110,101,99,116,101,100
errno42_message_58:
    DB 32,67,97,110,39,116,32,115,101,110,100,32,97,102,116,101,114,32,115,111,99,107,101,116,32,115,104,117,116,100,111,119,110
errno42_message_59:
    DB 33,84,111,111,32,109,97,110,121,32,114,101,102,101,114,101,110,99,101,115,58,32,99,97,110,39,116,32,115,112,108,105,99,101
errno42_message_60:
    DB 19,79,112,101,114,97,116,105,111,110,32,116,105,109,101,100,32,111,117,116
errno42_message_61:
    DB 18,67,111,110,110,101,99,116,105,111,110,32,114,101,102,117,115,101,100
errno42_message_62:
    DB 33,84,111,111,32,109,97,110,121,32,108,101,118,101,108,115,32,111,102,32,115,121,109,98,111,108,105,99,32,108,105,110,107,115
errno42_message_63:
    DB 18,70,105,108,101,32,110,97,109,101,32,116,111,111,32,108,111,110,103
errno42_message_64:
    DB 12,72,111,115,116,32,105,115,32,100,111,119,110
errno42_message_65:
    DB 16,78,111,32,114,111,117,116,101,32,116,111,32,104,111,115,116
errno42_message_66:
    DB 19,68,105,114,101,99,116,111,114,121,32,110,111,116,32,101,109,112,116,121
errno42_message_67:
    DB 18,84,111,111,32,109,97,110,121,32,112,114,111,99,101,115,115,101,115
errno42_message_68:
    DB 14,84,111,111,32,109,97,110,121,32,117,115,101,114,115
errno42_message_69:
    DB 19,68,105,115,99,32,113,117,111,116,97,32,101,120,99,101,101,100,101,100
errno42_message_70:
    DB 21,83,116,97,108,101,32,78,70,83,32,102,105,108,101,32,104,97,110,100,108,101
errno42_message_71:
    DB 33,84,111,111,32,109,97,110,121,32,108,101,118,101,108,115,32,111,102,32,114,101,109,111,116,101,32,105,110,32,112,97,116,104
errno42_message_72:
    DB 17,82,80,67,32,115,116,114,117,99,116,32,105,115,32,98,97,100
errno42_message_73:
    DB 17,82,80,67,32,118,101,114,115,105,111,110,32,119,114,111,110,103
errno42_message_74:
    DB 19,82,80,67,32,112,114,111,103,46,32,110,111,116,32,97,118,97,105,108
errno42_message_75:
    DB 21,80,114,111,103,114,97,109,32,118,101,114,115,105,111,110,32,119,114,111,110,103
errno42_message_76:
    DB 25,66,97,100,32,112,114,111,99,101,100,117,114,101,32,102,111,114,32,112,114,111,103,114,97,109
errno42_message_77:
    DB 18,78,111,32,108,111,99,107,115,32,97,118,97,105,108,97,98,108,101
errno42_message_78:
    DB 24,70,117,110,99,116,105,111,110,32,110,111,116,32,105,109,112,108,101,109,101,110,116,101,100
errno42_message_79:
    DB 33,73,110,97,112,112,114,111,112,114,105,97,116,101,32,102,105,108,101,32,116,121,112,101,32,111,114,32,102,111,114,109,97,116
errno42_message_80:
    DB 20,65,117,116,104,101,110,116,105,99,97,116,105,111,110,32,101,114,114,111,114
errno42_message_81:
    DB 18,78,101,101,100,32,97,117,116,104,101,110,116,105,99,97,116,111,114
errno42_message_82:
    DB 19,68,101,118,105,99,101,32,112,111,119,101,114,32,105,115,32,111,102,102
errno42_message_83:
    DB 12,68,101,118,105,99,101,32,101,114,114,111,114
errno42_message_84:
    DB 41,86,97,108,117,101,32,116,111,111,32,108,97,114,103,101,32,116,111,32,98,101,32,115,116,111,114,101,100,32,105,110,32,100,97,116,97,32,116,121,112,101
errno42_message_85:
    DB 34,66,97,100,32,101,120,101,99,117,116,97,98,108,101,32,40,111,114,32,115,104,97,114,101,100,32,108,105,98,114,97,114,121,41
errno42_message_86:
    DB 26,66,97,100,32,67,80,85,32,116,121,112,101,32,105,110,32,101,120,101,99,117,116,97,98,108,101
errno42_message_87:
    DB 31,83,104,97,114,101,100,32,108,105,98,114,97,114,121,32,118,101,114,115,105,111,110,32,109,105,115,109,97,116,99,104
errno42_message_88:
    DB 21,77,97,108,102,111,114,109,101,100,32,77,97,99,104,45,111,32,102,105,108,101
errno42_message_89:
    DB 18,79,112,101,114,97,116,105,111,110,32,99,97,110,99,101,108,101,100
errno42_message_90:
    DB 18,73,100,101,110,116,105,102,105,101,114,32,114,101,109,111,118,101,100
errno42_message_91:
    DB 26,78,111,32,109,101,115,115,97,103,101,32,111,102,32,100,101,115,105,114,101,100,32,116,121,112,101
errno42_message_92:
    DB 21,73,108,108,101,103,97,108,32,98,121,116,101,32,115,101,113,117,101,110,99,101
errno42_message_93:
    DB 19,65,116,116,114,105,98,117,116,101,32,110,111,116,32,102,111,117,110,100
errno42_message_94:
    DB 11,66,97,100,32,109,101,115,115,97,103,101
errno42_message_95:
    DB 20,69,77,85,76,84,73,72,79,80,32,40,82,101,115,101,114,118,101,100,41
errno42_message_96:
    DB 30,78,111,32,109,101,115,115,97,103,101,32,97,118,97,105,108,97,98,108,101,32,111,110,32,83,84,82,69,65,77
errno42_message_97:
    DB 18,69,78,79,76,73,78,75,32,40,82,101,115,101,114,118,101,100,41
errno42_message_98:
    DB 19,78,111,32,83,84,82,69,65,77,32,114,101,115,111,117,114,99,101,115
errno42_message_99:
    DB 12,78,111,116,32,97,32,83,84,82,69,65,77
errno42_message_100:
    DB 14,80,114,111,116,111,99,111,108,32,101,114,114,111,114
errno42_message_101:
    DB 20,83,84,82,69,65,77,32,105,111,99,116,108,32,116,105,109,101,111,117,116
errno42_message_102:
    DB 33,79,112,101,114,97,116,105,111,110,32,110,111,116,32,115,117,112,112,111,114,116,101,100,32,111,110,32,115,111,99,107,101,116
errno42_message_103:
    DB 16,80,111,108,105,99,121,32,110,111,116,32,102,111,117,110,100
errno42_message_104:
    DB 21,83,116,97,116,101,32,110,111,116,32,114,101,99,111,118,101,114,97,98,108,101
errno42_message_105:
    DB 19,80,114,101,118,105,111,117,115,32,111,119,110,101,114,32,100,105,101,100
errno42_message_106:
    DB 30,73,110,116,101,114,102,97,99,101,32,111,117,116,112,117,116,32,113,117,101,117,101,32,105,115,32,102,117,108,108

errno42_message_107:
    DB 25,"Capabilities insufficient"

errno42_literal:
    LD (S32_LOCAL_LENGTH),BC
    LD (S32_POSITION),HL
    LD A,B
    OR C
    JP Z,scalar32_local_pv
    LD H,B
    LD L,C
    CALL errno42_buffer
    RET C
    PUSH DE
    EX DE,HL
    LD HL,(S32_POSITION)
    LD BC,(S32_LOCAL_LENGTH)
    LDIR
    POP HL
    CALL mm_map5
    JP scalar32_string_value

; Allocate the final short message directly. S32_BYTES has only 24 bytes,
; so it must not hold an errno message or a prefixed signed32 number.
; Input HL=nonzero length (<4 KiB). Return HL=destination, DE=old slot 5.
; The caller restores slot 5 before creating the PV or making other calls.
errno42_buffer:
    LD DE,0
    CALL buf_new
    RET C
    LD (S32_NEW_BUFFER),HL
    LD (S32_NEW_BUFFER+2),DE
    LD HL,0
    LD (BF_POS),HL
    LD (BF_POS+2),HL
    LD HL,(S32_NEW_BUFFER)
    LD DE,(S32_NEW_BUFFER+2)
    CALL buf_page
    JP C,scalar32_string_failed
    PUSH DE
    PUSH HL
    CALL mm_get5
    EX (SP),HL
    CALL mm_map5
    POP BC
    POP DE
    LD HL,0x5000
    ADD HL,DE
    LD D,B
    LD E,C
    OR A
    RET
