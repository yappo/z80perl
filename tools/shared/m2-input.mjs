// Input protocol and device wiring shared by CLI tests and the browser.
export function m2Options(bytes, s) {
  if (bytes.length > 65535) throw new Error('Source length exceeds the 16-bit input protocol');
  return { maxTstates: 20_000_000, memoryFill: 0xa5, stackPhases: [2, 4],
    writableRanges: [[s.IMAGE_HEADER, s.SOURCE_LENGTH + 2], [s.CONST_BASE, s.CONST_END],
      [s.OP_BASE, s.OP_END], [s.SV_BASE, s.SV_END], [s.PARSER_BASE, s.PARSER_END],
      [s.VALUE_BASE, s.VALUE_END], [s.VALUE_SP, s.STATE_END],
      [s.M2_STATE_BASE, s.M2_STATE_END], [s.CPU_STACK_MIN, 65536]],
    probePorts: { [s.PORT_TOKEN]: { kind: s.TOKEN_KIND, sv: s.TOKEN_VALUE, line: s.TOKEN_LINE,
      offset: s.TOKEN_OFFSET, endAddress: s.LEX_PTR },
      [s.PORT_REDUCE]: { rule: s.REDUCE_RULE, state: s.PARSE_STATE, line: s.TOKEN_LINE } },
    prepareMemory(memory) {
      memory.set(bytes.subarray(0, s.SOURCE_END - s.SOURCE_BASE), s.SOURCE_BASE);
      memory[s.SOURCE_LENGTH] = bytes.length & 255;
      memory[s.SOURCE_LENGTH + 1] = bytes.length >>> 8;
    } };
}
