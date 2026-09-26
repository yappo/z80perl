; M11 compiler and runtime: independent SV ownership and reusable pool.
; m2_ helper names are retained for direct comparison with M2.
; The source compiler owns the reset vector.
ORG 0
    JP m2_boot
INCLUDE "m17-runtime.asm"
ORG 0x2000
ENTRY m2_boot
INCLUDE "shared/source-parser.inc"
INCLUDE "shared/expression-actions.inc"
INCLUDE "m4-actions.inc"
INCLUDE "m5-actions.inc"
INCLUDE "m6-actions.inc"
INCLUDE "shared/string-actions.inc"
INCLUDE "shared/sub-actions.inc"
INCLUDE "shared/closure-actions.inc"
INCLUDE "shared/general-expressions-actions.inc"
INCLUDE "shared/array-actions.inc"
INCLUDE "shared/compiler-support.inc"

ORG 0x4000
INCLUDE "../build/m17/parser-tables.inc"
INCLUDE "shared/array-lexer.inc"
m14_table_region_end:
m17_loop_code_start:
INCLUDE "shared/loop-runtime.inc"
INCLUDE "shared/loop-actions.inc"
INCLUDE "shared/hash-runtime.inc"
INCLUDE "shared/hash-actions.inc"
INCLUDE "shared/hash-lexer.inc"
m17_loop_code_end:
ORG 0x00C0
    DW 0x505A,ABI_VERSION,0,0,0,0

ORG 0xF000
m17_extension_start:
INCLUDE "shared/argument-runtime.inc"
INCLUDE "shared/argument-actions.inc"
INCLUDE "shared/array-sigil-lexer.inc"
m17_extension_end:
