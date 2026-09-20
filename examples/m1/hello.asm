; Hand-built OP tree for the intent: print 'Hello', ' from Z80 Perl!', "\n";
; No Perl source is parsed at M1. CONST nodes are children of PRINT.
INCLUDE "../../runtime/m1.asm"

; This assembler resolves EQU after the ORG layout pass. Use checked literals.
ORG 0x00C0
image_header_start:
    DW 0x505A,ABI_VERSION,1,4,3

ORG 0x6800
hello: DB "Hello"
hello_end:
rest: DB " from Z80 Perl!"
rest_end:
newline: DB 10
constants_end:

ORG 0xA800
sv_start:
    DB SV_PV,0
    DW hello,hello_end-hello,0
    DB SV_PV,0
    DW rest,rest_end-rest,0
    DB SV_PV,0
    DW newline,1,0

ORG 0x7800
op_start:
    DB OP_CONST,0
    DW pp_const,2,0,2,1,1,0
    DB OP_CONST,0
    DW pp_const,3,0,3,2,1,0
    DB OP_CONST,0
    DW pp_const,4,0,0,3,1,0
    DB OP_PRINT,0
    DW pp_print,0,1,0,3,1,0
