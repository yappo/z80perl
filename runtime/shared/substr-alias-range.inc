; IY=alias SV; return IX=descriptor and clipped range in saved string scratch.
m19_alias_range:
    LD L,(IY+2)
    LD H,(IY+3)
    PUSH HL
    POP IX
    LD L,(IX+0)
    LD H,(IX+1)
    CALL m19_source_id_view
    LD L,(IX+2)
    LD H,(IX+3)
    LD (STR_OFFSET),HL
    LD L,(IX+4)
    LD H,(IX+5)
    LD (STR_LIMIT),HL
    LD L,(IX+6)
    LD H,(IX+7)
    LD (STR_ARG_COUNT),HL
    JP m19_slice_range

m19_release_alias:
    PUSH HL
    LD DE,4
    ADD HL,DE
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL sv_release
    POP HL
    PUSH HL
    CALL m18_payload
    LD E,(HL)
    INC HL
    LD D,(HL)
    EX DE,HL
    CALL sv_release
    POP HL
    LD (HL),SV_PV
    CALL pv_release_value
    JP pv_owner_done
