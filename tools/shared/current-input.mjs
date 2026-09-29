// Input protocol and device wiring shared by CLI tests and the browser.
export function sourceOptions(bytes, s) {
  if (bytes.length > 65535) throw new Error('Source length exceeds the 16-bit input protocol');
  return { maxTstates: 20_000_000, memoryFill: 0xa5, stackPhases: [2, 4],
    writableRanges: [[s.IMAGE_HEADER, s.SOURCE_LENGTH + 2], [s.CONST_BASE, s.CONST_END],
      [s.OP_BASE, s.OP_END], [s.SV_BASE, s.SV_END], [s.PARSER_BASE, s.PARSER_END],
      [s.VALUE_BASE, s.VALUE_END], [s.VALUE_SP, s.STATE_END],
      [s.M2_STATE_BASE, s.M2_STATE_END], [s.CPU_STACK_MIN, 65536],
      [s.M12_STATE_BASE,s.M12_STATE_END],[s.UNIT_BASE,s.UNIT_END],
      [s.CAPTURE_BASE,s.CAPTURE_END],[s.SEED_BASE,s.SEED_END],
      [s.HEAP_BASE,s.HEAP_END],[s.M10_STATE_BASE,s.M10_STATE_END],
      [s.M11_STATE_BASE,s.M11_STATE_END],[s.CALL_BASE,s.CALL_END],
      [s.FUNC_BASE,s.FUNC_END],[s.PAD_SAVE_BASE,s.PAD_SAVE_END],
      [s.NAME_BASE,s.GLOBAL_END],[s.M3_STATE_BASE,s.M3_STATE_END],
      [s.M4_STATE_BASE,s.M4_STATE_END],[s.M6_STATE_BASE,s.M6_STATE_END],
      [s.M9_STATE_BASE,s.M9_STATE_END],[s.POOL_BASE,s.POOL_END],
      [s.SCOPE_BASE,s.SCOPE_END],[s.COMPILE_SCOPE_BASE,s.COMPILE_SCOPE_END],
      [s.M13_STATE_BASE,s.M13_STATE_END],[s.M14_STATE_BASE,s.M14_STATE_END],
      [s.M16_STATE_BASE,s.LOOP_END]],
    compileReadOnlyRanges:[[s.POOL_BASE,s.M14_TABLE_REGION_END],[s.HEAP_BASE,s.HEAP_END]],
    probePorts: { [s.PORT_TOKEN]: { kind: s.TOKEN_KIND, sv: s.TOKEN_VALUE, line: s.TOKEN_LINE,
      offset: s.TOKEN_OFFSET, endAddress: s.LEX_PTR },
      [s.PORT_REDUCE]: { rule: s.REDUCE_RULE, state: s.PARSE_STATE, line: s.TOKEN_LINE } },
    prepareMemory(memory) {
      memory.set(bytes.subarray(0, s.SOURCE_END - s.SOURCE_BASE), s.SOURCE_BASE);
      memory[s.SOURCE_LENGTH] = bytes.length & 255;
      memory[s.SOURCE_LENGTH + 1] = bytes.length >>> 8;
    } };
}
