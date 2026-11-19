; Package state and normalized names are borrowed unit literals. Scope
; frames save both IDs; no runtime package switch or host name resolution.
NS32_PREFIX EQU 0xC850
NS32_PACKAGE EQU 0xC854
NS32_SYMBOL_RAW EQU 0xC858
NS32_OUR_TARGET EQU 0xC85C
NS32_PENDING_OUR EQU 0xC860
NS32_OUR_RAW EQU 0xC864
NS32_OUR_SIGIL EQU 0xC868
NS32_OUR_ALIAS EQU 0xC86C
NS32_RAW EQU 0xC890
NS32_RANGE EQU 0xC894
NS32_SCAN_POS EQU 0xC8A0
NS32_REMAIN EQU 0xC8A4
NS32_EXPLICIT EQU 0xC8A8
NS32_MODE EQU 0xC8A9
NS32_ERROR EQU 0xC8AA
NS32_HEAD EQU 0xC8AC
NS32_HEAD_COUNT EQU 0xC8BC
NS32_PREFIX_RANGE EQU 0xC8C0
NS32_BUFFER EQU 0xC8CC
NS32_RESULT EQU 0xC8D0
NS32_SAVED_TOKEN EQU 0xC8D4
NS32_LENGTH EQU 0xC8D8
NS32_SKIP EQU 0xC8DC
NS32_BYTE_INDEX EQU 0xC8DE
NS32_CHUNK EQU 0xC8E0
NS51_NAME_FLAGS EQU 0xC8AB

; Read the raw name and classify explicit qualification. This does not
; interpret source text: the Z80 lexer already produced a name PV.
namespace32_scan:
    LD (NS32_RAW),HL
    LD (NS32_RAW+2),DE
    CALL sv32_view
    RET C
    LD A,(HL)
    CP V32_PV
    JP NZ,av32_type_error
    PUSH HL
    INC HL
    INC HL
    INC HL
    LD A,(HL)
    AND V51_UTF8
    LD (NS51_NAME_FLAGS),A
    POP HL
    LD DE,8
    ADD HL,DE
    LD DE,NS32_RANGE
    LD BC,12
    LDIR
    LD HL,NS32_RANGE+4
    LD DE,NS32_SCAN_POS
    LD BC,8
    LDIR
    XOR A
    LD (NS32_EXPLICIT),A
namespace32_scan_next:
    LD HL,(NS32_REMAIN)
    LD DE,(NS32_REMAIN+2)
    LD A,H
    OR L
    OR D
    OR E
    RET Z
    LD HL,NS32_SCAN_POS
    LD DE,BF_POS
    LD BC,4
    LDIR
    LD HL,(NS32_RANGE)
    LD DE,(NS32_RANGE+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,4096
    OR A
    SBC HL,DE
    LD BC,(NS32_REMAIN+2)
    LD A,B
    OR C
    JR NZ,namespace32_scan_chunk
    LD BC,(NS32_REMAIN)
    OR A
    SBC HL,BC
    ADD HL,BC
    JR C,namespace32_scan_chunk
    LD H,B
    LD L,C
namespace32_scan_chunk:
    LD (NS32_CHUNK),HL
    LD B,H
    LD C,L
    LD HL,0xD000
    ADD HL,DE
    LD A,58
    CPIR
    JR Z,namespace32_explicit
    LD HL,(NS32_SCAN_POS)
    LD DE,(NS32_CHUNK)
    ADD HL,DE
    LD (NS32_SCAN_POS),HL
    LD HL,(NS32_SCAN_POS+2)
    LD DE,0
    ADC HL,DE
    LD (NS32_SCAN_POS+2),HL
    LD HL,(NS32_REMAIN)
    LD DE,(NS32_CHUNK)
    OR A
    SBC HL,DE
    LD (NS32_REMAIN),HL
    LD HL,(NS32_REMAIN+2)
    LD DE,0
    SBC HL,DE
    LD (NS32_REMAIN+2),HL
    JR namespace32_scan_next
namespace32_explicit:
    LD A,1
    LD (NS32_EXPLICIT),A
    XOR A
    RET
; First 16 bytes, including across a page boundary. Only normalization and
; the short Perl special-name table use this small bounded copy.
namespace32_head:
    LD HL,NS32_HEAD
    LD DE,NS32_HEAD+1
    LD BC,15
    LD (HL),0
    LDIR
    LD HL,16
    LD DE,(NS32_RANGE+10)
    LD A,D
    OR E
    JR NZ,namespace32_head_count
    LD DE,(NS32_RANGE+8)
    OR A
    SBC HL,DE
    LD HL,16
    JR C,namespace32_head_count
    EX DE,HL
namespace32_head_count:
    LD (NS32_HEAD_COUNT),HL
    LD HL,0
    LD (NS32_BYTE_INDEX),HL
namespace32_head_next:
    LD HL,(NS32_BYTE_INDEX)
    LD DE,(NS32_HEAD_COUNT)
    OR A
    SBC HL,DE
    RET Z
    LD HL,(NS32_RANGE+4)
    LD DE,(NS32_BYTE_INDEX)
    ADD HL,DE
    LD (BF_POS),HL
    LD HL,(NS32_RANGE+6)
    LD DE,0
    ADC HL,DE
    LD (BF_POS+2),HL
    LD HL,(NS32_RANGE)
    LD DE,(NS32_RANGE+2)
    CALL buf_page
    RET C
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD000
    ADD HL,DE
    ; Copy the available portion at once. The head contains at most 16
    ; bytes, but its source can cross a physical page boundary.
    PUSH HL
    LD HL,4096
    OR A
    SBC HL,DE
    LD B,H
    LD C,L
    LD HL,(NS32_HEAD_COUNT)
    LD DE,(NS32_BYTE_INDEX)
    OR A
    SBC HL,DE
    OR A
    SBC HL,BC
    JR NC,namespace53_head_chunk
    ADD HL,BC
    LD B,H
    LD C,L
namespace53_head_chunk:
    LD HL,NS32_HEAD
    ADD HL,DE
    EX DE,HL
    LD HL,(NS32_BYTE_INDEX)
    ADD HL,BC
    LD (NS32_BYTE_INDEX),HL
    POP HL
    LDIR
    JR namespace32_head_next

; A=0 function, 1 variable, 2 package name, 3 our target. Returns a borrowed, flat PV;
; root main names need no prefix. Explicit names never acquire a prefix.
namespace32_name:
    JP unicode51_symbol_name
namespace51_name_inner:
    LD (NS32_MODE),A
    CALL namespace32_scan
    RET C
    LD HL,0
    LD (NS32_PREFIX_RANGE+8),HL
    LD (NS32_PREFIX_RANGE+10),HL
    LD A,(NS32_EXPLICIT)
    OR A
    JP NZ,namespace32_normalize
    LD A,(NS32_MODE)
    AND 127
    CP 2
    JP Z,namespace32_original
    LD HL,(NS32_PREFIX)
    LD DE,(NS32_PREFIX+2)
    LD A,H
    OR L
    OR D
    OR E
    JP Z,namespace32_original
    CALL namespace32_head
    RET C
    LD A,(NS32_MODE)
    CP 3
    JR NZ,namespace32_regular_special
    ; our names belong to the declaration stash. Only '_' remains in main;
    ; alphabetical special names such as ENV are not default-stash lookups.
    LD HL,(NS32_RANGE+8)
    DEC HL
    LD A,H
    OR L
    JR NZ,namespace32_add_prefix
    LD HL,(NS32_RANGE+10)
    LD A,H
    OR L
    JR NZ,namespace32_add_prefix
    LD A,(NS32_HEAD)
    CP 95
    JP Z,namespace32_original
    JR namespace32_add_prefix
namespace32_regular_special:
    ; A method lookup stays in the invocant's package, even for names
    ; such as ENV whose unqualified declaration belongs to main.
    LD A,(NS32_MODE)
    CP 132
    JR Z,namespace32_add_prefix
    CALL namespace32_special
    JP Z,namespace32_original
namespace32_add_prefix:
    LD HL,(NS32_PREFIX)
    LD DE,(NS32_PREFIX+2)
    CALL sv32_view
    RET C
    PUSH HL
    INC HL
    INC HL
    INC HL
    LD A,(HL)
    AND V51_UTF8
    LD B,A
    LD A,(NS51_NAME_FLAGS)
    OR B
    LD (NS51_NAME_FLAGS),A
    POP HL
    LD DE,8
    ADD HL,DE
    LD DE,NS32_PREFIX_RANGE
    LD BC,12
    LDIR
    JP namespace32_build
namespace32_normalize:
    CALL namespace32_head
    RET C
    LD HL,NS32_HEAD
    LD A,(HL)
    CP 58
    JR NZ,namespace32_main_prefix
    INC HL
    LD A,(HL)
    CP 58
    JP NZ,namespace32_unsupported
    LD BC,2
    JR namespace32_strip
namespace32_main_prefix:
    LD HL,(NS32_HEAD)
    LD DE,0x616D
    OR A
    SBC HL,DE
    JR NZ,namespace32_normalized
    LD HL,(NS32_HEAD+2)
    LD DE,0x6E69
    OR A
    SBC HL,DE
    JR NZ,namespace32_normalized
    LD HL,(NS32_HEAD+4)
    LD DE,0x3A3A
    OR A
    SBC HL,DE
    JR NZ,namespace32_normalized
    LD BC,6
namespace32_strip:
    LD HL,(NS32_RANGE+4)
    ADD HL,BC
    LD (NS32_RANGE+4),HL
    LD HL,(NS32_RANGE+6)
    LD DE,0
    ADC HL,DE
    LD (NS32_RANGE+6),HL
    LD HL,(NS32_RANGE+8)
    OR A
    SBC HL,BC
    LD (NS32_RANGE+8),HL
    LD HL,(NS32_RANGE+10)
    LD DE,0
    SBC HL,DE
    LD (NS32_RANGE+10),HL
    JR namespace32_normalize
namespace32_normalized:
    ; A flat name that needed no prefix stripping is already canonical.
    ; Keep its PV instead of allocating and copying identical bytes.
    LD HL,(NS32_RANGE+4)
    LD DE,(NS32_RANGE+6)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,namespace53_materialize
    LD HL,(NS32_RANGE)
    LD DE,(NS32_RANGE+2)
    CALL buf_length
    RET C
    LD BC,(NS32_RANGE+8)
    OR A
    SBC HL,BC
    JR NZ,namespace53_materialize
    EX DE,HL
    LD BC,(NS32_RANGE+10)
    SBC HL,BC
    JP Z,namespace32_original
namespace53_materialize:
    LD HL,(NS32_RANGE+8)
    LD DE,(NS32_RANGE+10)
    LD A,H
    OR L
    OR D
    OR E
    ; Empty canonical name denotes the main package stash.
    ; A normalized range may start inside the original buffer. Materialize
    ; a flat name so persistent function metadata never assumes offset zero.
    JP namespace32_build
namespace32_original:
    LD HL,(NS32_RAW)
    LD DE,(NS32_RAW+2)
    LD A,(NS32_MODE)
    AND 128
    JP NZ,sv32_retain
    XOR A
    RET
namespace32_special:
    LD A,(NS32_HEAD)
    CP 49
    JR C,namespace32_special_normal
    CP 58
    JR NC,namespace32_special_normal
    XOR A
    RET
namespace32_special_normal:
    LD HL,(NS32_RANGE+10)
    LD A,H
    OR L
    RET NZ
    LD HL,(NS32_RANGE+8)
    LD A,H
    OR A
    RET NZ
    LD A,L
    PUSH IX
    LD IX,namespace32_special_names
namespace32_special_next:
    LD A,(IX+0)
    OR A
    JR Z,namespace32_not_special
    LD B,A
    LD A,(NS32_RANGE+8)
    CP B
    JR NZ,namespace32_special_skip
    LD HL,NS32_HEAD
    PUSH IX
    POP DE
    INC DE
namespace32_special_compare:
    LD A,(DE)
    CP (HL)
    JR NZ,namespace32_special_skip
    INC HL
    INC DE
    DJNZ namespace32_special_compare
    POP IX
    XOR A
    RET
namespace32_special_skip:
    LD E,(IX+0)
    LD D,0
    INC DE
    ADD IX,DE
    JR namespace32_special_next
namespace32_not_special:
    POP IX
    LD A,1
    OR A
    RET
namespace32_special_names:
    DB 12,7,"LOBAL_PHASE",5,20,"AINT",1,3
    DB 1,"|",1,"?"
    DB 1,48,1,24,1,15,1,36
    DB 1,44,1,92
    DB 1,33,1,5
    DB 12,23,"ARNING_BITS",7,12,"AST_FH"
    DB 1,23,1,47
    DB 1,93,1,22,1,8
    DB 1,34,1,38,1,39,1,96,1,43,1,45
    DB 1,".",1,"@",1,"_",3,"ENV",3,"INC",3,"SIG",4,"ARGV",7,"ARGVOUT"
    DB 5,"STDIN",6,"STDOUT",6,"STDERR",0
namespace32_build:
    LD HL,(NS32_RANGE+8)
    LD BC,(NS32_PREFIX_RANGE+8)
    ADD HL,BC
    LD (NS32_LENGTH),HL
    LD HL,(NS32_RANGE+10)
    LD BC,(NS32_PREFIX_RANGE+10)
    ADC HL,BC
    JP C,buf_overflow
    LD (NS32_LENGTH+2),HL
    EX DE,HL
    LD HL,(NS32_LENGTH)
    CALL buf_new
    RET C
    LD (NS32_BUFFER),HL
    LD (NS32_BUFFER+2),DE
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    LD HL,0
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    LD HL,(NS32_PREFIX_RANGE+8)
    LD DE,(NS32_PREFIX_RANGE+10)
    LD A,H
    OR L
    OR D
    OR E
    JR Z,namespace32_copy_name
    LD HL,NS32_PREFIX_RANGE
    CALL namespace32_copy_range
    CALL buf_copy
    JR C,namespace32_failed_buffer
namespace32_copy_name:
    LD HL,NS32_PREFIX_RANGE+8
    LD DE,BF_DST_POS
    LD BC,4
    LDIR
    LD HL,NS32_RANGE
    CALL namespace32_copy_range
    CALL buf_copy
    JR C,namespace32_failed_buffer
namespace32_publish_buffer:
    LD HL,(NS32_BUFFER)
    LD DE,(NS32_BUFFER+2)
    CALL sv32_make_pv
    JR C,namespace32_failed_buffer
    LD (NS32_RESULT),HL
    LD (NS32_RESULT+2),DE
    LD A,(NS51_NAME_FLAGS)
    OR A
    CALL NZ,unicode51_set_utf8
    JR C,namespace51_failed_value
    LD HL,(NS32_BUFFER)
    LD DE,(NS32_BUFFER+2)
    CALL buf_release
    RET C
    LD A,(NS32_MODE)
    AND 128
    JR Z,namespace32_adopt
    LD HL,(NS32_RESULT)
    LD DE,(NS32_RESULT+2)
    XOR A
    RET
namespace32_adopt:
    LD HL,CC32_TOKEN_VALUE
    LD DE,NS32_SAVED_TOKEN
    LD BC,4
    LDIR
    LD HL,(NS32_RESULT)
    LD DE,(NS32_RESULT+2)
    CALL lexer32_constant
    PUSH AF
    LD HL,NS32_SAVED_TOKEN
    LD DE,CC32_TOKEN_VALUE
    LD BC,4
    LDIR
    POP AF
    RET C
    LD HL,(NS32_RESULT)
    LD DE,(NS32_RESULT+2)
    XOR A
    RET
namespace32_failed_buffer:
    LD (NS32_ERROR),A
    LD HL,(NS32_BUFFER)
    LD DE,(NS32_BUFFER+2)
    CALL buf_release
    LD A,(NS32_ERROR)
    SCF
    RET
namespace51_failed_value:
    PUSH AF
    LD HL,(NS32_RESULT)
    LD DE,(NS32_RESULT+2)
    CALL sv32_release
    POP AF
    JP namespace32_failed_buffer

namespace32_copy_range:
    LD DE,BF_SRC_ID
    LD BC,4
    LDIR
    LD DE,BF_SRC_POS
    LD BC,4
    LDIR
    LD DE,BF_COUNT
    LD BC,4
    LDIR
    RET

; Change the default package after a complete declaration header. The raw
; spelling selects the stash; its first name supplies __PACKAGE__. The
; declaration spelling supplies normalized symbol identities.
namespace32_set:
    CALL compiler32_hint_block
    PUSH DE
    PUSH HL
    CALL stash32_package
    LD (NS32_PACKAGE),HL
    LD (NS32_PACKAGE+2),DE
    POP HL
    POP DE
    RET C
    LD A,2
    CALL namespace32_name
    RET C
    CALL namespace32_scan
    RET C
    CALL namespace32_head
    RET C
    LD HL,(NS32_RANGE+8)
    LD DE,4
    OR A
    SBC HL,DE
    JR NZ,namespace32_set_prefix
    LD HL,(NS32_RANGE+10)
    LD A,H
    OR L
    JR NZ,namespace32_set_prefix
    LD HL,(NS32_HEAD)
    LD DE,0x616D
    OR A
    SBC HL,DE
    JR NZ,namespace32_set_prefix
    LD HL,(NS32_HEAD+2)
    LD DE,0x6E69
    OR A
    SBC HL,DE
    JR NZ,namespace32_set_prefix
    LD HL,0
    LD (NS32_PREFIX),HL
    LD (NS32_PREFIX+2),HL
    XOR A
    RET
namespace32_set_prefix:
    LD HL,(NS32_RANGE+8)
    LD DE,2
    ADD HL,DE
    LD (NS32_LENGTH),HL
    LD HL,(NS32_RANGE+10)
    LD DE,0
    ADC HL,DE
    JP C,buf_overflow
    EX DE,HL
    LD HL,(NS32_LENGTH)
    CALL buf_new
    RET C
    LD (NS32_BUFFER),HL
    LD (NS32_BUFFER+2),DE
    LD (BF_DST_ID),HL
    LD (BF_DST_ID+2),DE
    LD HL,0
    LD (BF_DST_POS),HL
    LD (BF_DST_POS+2),HL
    LD HL,NS32_RANGE
    CALL namespace32_copy_range
    CALL buf_copy
    JP C,namespace32_failed_buffer
    LD HL,NS32_RANGE+8
    LD DE,BF_DST_POS
    LD BC,4
    LDIR
    LD HL,2
    LD (BF_COUNT),HL
    LD HL,0
    LD (BF_COUNT+2),HL
    LD A,58
    LD (BF_FILL),A
    CALL buf_fill
    JP C,namespace32_failed_buffer
    CALL namespace32_publish_buffer
    RET C
    LD (NS32_PREFIX),HL
    LD (NS32_PREFIX+2),DE
    XOR A
    RET
namespace32_package_token:
    LD HL,(NS32_PACKAGE)
    LD DE,(NS32_PACKAGE+2)
    LD A,H
    OR L
    OR D
    OR E
    JR NZ,namespace32_package_value
    CALL lexer32_clear
    LD A,109
    CALL lexer32_append
    LD A,97
    CALL lexer32_append
    LD A,105
    CALL lexer32_append
    LD A,110
    CALL lexer32_append
    CALL lexer32_text_value
    JP C,parser32_failed
    JR namespace32_package_emit
namespace32_package_value:
    LD (CC32_TOKEN_VALUE),HL
    LD (CC32_TOKEN_VALUE+2),DE
namespace32_package_emit:
    LD A,TOK_STRING
    JP lexer32_emit

namespace32_unsupported:
    LD A,MM_E_UNSUPPORTED
    SCF
    RET
