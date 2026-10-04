; Byte-by-byte boundary-check baseline.
INCLUDE "copy-setup.inc"
    LD A,B
    OR C
    JR Z,bank_copy_done
bank_copy_loop:
    LDI
    LD A,B
    OR C
    JR Z,bank_copy_done
    LD A,H
    CP SOURCE_END_HIGH
    CALL Z,bank_copy_next_source
    LD A,D
    CP DEST_END_HIGH
    CALL Z,bank_copy_next_dest
    JR bank_copy_loop
INCLUDE "copy-finish.inc"
