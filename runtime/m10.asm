; M10 compiler and runtime: independent SV ownership and reusable pool.
; m2_ helper names are retained for direct comparison with M2.
; The source compiler owns the reset vector.
ORG 0
    JP m2_boot
INCLUDE "m10-runtime.asm"
ORG 0x1800
ENTRY m2_boot
INCLUDE "shared/source-parser.inc"
INCLUDE "shared/expression-actions.inc"
INCLUDE "m4-actions.inc"
INCLUDE "m5-actions.inc"
INCLUDE "m6-actions.inc"
INCLUDE "shared/string-actions.inc"
INCLUDE "shared/compiler-support.inc"

ORG 0x4800
INCLUDE "../build/m10/parser-tables.inc"
ORG 0x00C0
    DW 0x505A,ABI_VERSION,0,0,0,0
