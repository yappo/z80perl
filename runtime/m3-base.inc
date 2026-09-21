; M3 ABI v3, forked from the frozen M1/M2 ABI. All words are little-endian. IDs are 1-based, not addresses.
ABI_VERSION       EQU 3
IMAGE_HEADER      EQU 0x00C0
IMAGE_MAGIC       EQU IMAGE_HEADER
IMAGE_VERSION     EQU IMAGE_HEADER+2
IMAGE_ENTRY       EQU IMAGE_HEADER+4
IMAGE_OP_COUNT    EQU IMAGE_HEADER+6
IMAGE_SV_COUNT    EQU IMAGE_HEADER+8
SOURCE_BASE       EQU 0x5800
SOURCE_END        EQU 0x6800
CONST_BASE        EQU 0x6800
CONST_END         EQU 0x7800
OP_BASE           EQU 0x7800
OP_END            EQU 0x9800
OP_SIZE           EQU 16
OP_CAPACITY       EQU 512
SV_BASE           EQU 0xA800
SV_END            EQU 0xB000
SV_SIZE           EQU 8
SV_CAPACITY       EQU 256
VALUE_BASE        EQU 0xB800
VALUE_END         EQU 0xC000
VALUE_CAPACITY    EQU 1024
CPU_STACK_MIN     EQU 0xF000
CPU_STACK_TOP     EQU 0xFFFE

; OP: kind:u8 flags:u8 handler:u16 next:id16 first_child:id16
;     sibling:id16 operand:u16 line:u16 reserved:u16
OP_CONST          EQU 1
OP_PRINT          EQU 2
; SV: tag:u8 bank:u8 payload:u16 length:u16 reserved:u16
SV_UNDEF          EQU 0
SV_IV             EQU 1
SV_PV             EQU 2
; bank=0 means resident address; other banks are rejected in M1.

PORT_STDOUT       EQU 0xF0
PORT_STDERR       EQU 0xF1
PORT_EXIT         EQU 0xF2
PORT_TRACE_LOW    EQU 0xF3
PORT_TRACE_HIGH   EQU 0xF4
PORT_PHASE        EQU 0xF5

E_UNDERFLOW       EQU 1
E_OVERFLOW        EQU 2
E_OP              EQU 3
E_SV              EQU 4
E_TYPE            EQU 5
E_BANK            EQU 6
E_STRING          EQU 7
E_CPU_STACK       EQU 8
E_STACK_REMAINS   EQU 9
E_ARGUMENTS       EQU 10
E_IMAGE           EQU 11

; Fixed resident state, outside the value stack and CPU stack.
VALUE_SP          EQU 0xC800
VALUE_HIGH_WATER  EQU 0xC802
CURRENT_OP        EQU 0xC804
ERROR_CODE        EQU 0xC806
PRINT_CURSOR      EQU 0xC808
PRINT_END         EQU 0xC80A
STATE_END         EQU 0xC80C
