; The caller walker stays in its own module page. Parent frame vectors and
; executions are borrowed from the suspended callback snapshot; no parent
; runtime scratch or current machine root is replaced while inspecting it.
ML59_CALL_FRAMES EQU 0xC250
ML59_CALL_PARENT EQU 0xC254
ML59_CALL_MAGIC EQU 0xC256
caller59_ensure:
    LD A,(DT59_CALLBACK)
    OR A
    RET Z
    CALL exec32_mapping
    PUSH HL
    CALL module32_ensure
    PUSH AF
    POP BC
    POP HL
    CALL exec32_map
    PUSH BC
    POP AF
    RET C
    LD A,1
    OR A
    RET
caller59_init:
    LD HL,ML32_FRAMES
    LD DE,ML59_CALL_FRAMES
    LD BC,4
    LDIR
    LD HL,(DT35_ROOT)
    LD (ML59_CALL_PARENT),HL
    LD A,(DT59_CALLBACK)
    LD (ML59_CALL_MAGIC),A
    RET
caller59_parent:
    LD A,(ML59_CALL_MAGIC)
    OR A
    RET Z
    LD HL,(ML59_CALL_PARENT)
    LD A,H
    OR L
    RET Z
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD798
    LD DE,ML32_CALL_EXEC
    LD BC,4
    LDIR
    LD HL,(0xDA00)
    LD (ML59_CALL_PARENT),HL
    LD A,(0xDA3C)
    LD (ML59_CALL_MAGIC),A
    LD HL,(0xD7BE)
    LD A,H
    OR L
    JR Z,caller59_no_modules
    LD A,L
    OUT (0x9A),A
    LD A,H
    OUT (0x9B),A
    LD HL,0xD004
    LD DE,ML59_CALL_FRAMES
    LD BC,4
    LDIR
    LD HL,(ML59_CALL_FRAMES)
    LD DE,(ML59_CALL_FRAMES+2)
    LD A,H
    OR L
    OR D
    OR E
    CALL NZ,vec_length
    RET C
    JR caller59_depth
caller59_no_modules:
    LD HL,0
    LD DE,0
    LD (ML59_CALL_FRAMES),HL
    LD (ML59_CALL_FRAMES+2),HL
caller59_depth:
    LD (ML32_CALL_MODULE),HL
    LD (ML32_CALL_MODULE+2),DE
    LD HL,(ML32_CALL_EXEC)
    LD DE,(ML32_CALL_EXEC+2)
    LD A,H
    OR L
    OR D
    OR E
    RET
