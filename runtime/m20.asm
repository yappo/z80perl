; M11 compiler and runtime: independent SV ownership and reusable pool.
; m2_ helper names are retained for direct comparison with M2.
; The source compiler owns the reset vector.
ORG 0
    JP m2_boot
INCLUDE "m20-runtime.asm"
ORG 0x2000
ENTRY m2_boot
INCLUDE "shared/source-parser.inc"
INCLUDE "shared/expression-actions.inc"
INCLUDE "m4-actions.inc"
INCLUDE "m5-actions.inc"
INCLUDE "m6-actions.inc"
INCLUDE "shared/string-actions.inc"
INCLUDE "shared/sub-actions.inc"

INCLUDE "shared/general-expressions-actions.inc"
INCLUDE "shared/array-actions.inc"
INCLUDE "shared/string-builtins-lexer.inc"
INCLUDE "shared/list-operators-tail.inc"
INCLUDE "shared/substr-alias-create.inc"
INCLUDE "shared/compiler-support.inc"

ORG 0x4000
m20_compile_extension_start:
INCLUDE "m20-table-readers.inc"
INCLUDE "shared/closure-actions.inc"
INCLUDE "shared/array-lexer.inc"
INCLUDE "shared/reference-actions.inc"
INCLUDE "shared/reference-lexer.inc"
INCLUDE "shared/loop-actions.inc"
INCLUDE "shared/hash-actions.inc"
INCLUDE "shared/argument-actions.inc"
INCLUDE "shared/string-builtins-actions.inc"
INCLUDE "shared/list-operators-actions.inc"
INCLUDE "../build/m20/parser-actions.inc"
INCLUDE "shared/constant-selection.inc"
m20_compile_extension_end:
ORG 0xD000
INCLUDE "../build/m20/parser-tables.inc"
INCLUDE "shared/constant-subroutines.inc"
INCLUDE "shared/packed-table-readers.inc"
INCLUDE "shared/compile-collection.inc"
m14_table_region_end:
ORG 0x5000
m20_loop_code_start:
INCLUDE "shared/loop-runtime.inc"
INCLUDE "shared/hash-runtime.inc"
INCLUDE "shared/hash-lexer.inc"
INCLUDE "shared/reference-runtime.inc"
INCLUDE "shared/string-builtins-runtime.inc"
INCLUDE "shared/list-operators-unwind.inc"
INCLUDE "shared/constant-folding.inc"
INCLUDE "shared/substr-alias-range.inc"
m20_loop_code_end:
ORG 0x00C0
    DW 0x505A,ABI_VERSION,0,0,0,0

ORG 0xF000
m20_extension_start:
INCLUDE "shared/argument-runtime.inc"
INCLUDE "shared/array-sigil-lexer.inc"
INCLUDE "shared/list-operators-runtime.inc"
INCLUDE "shared/substr-alias-state.inc"
m20_extension_end:
