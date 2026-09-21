// Observations of Z80-produced records; no source parsing. Works in Node and browsers.
const decoder = new TextDecoder();

export function inspectResult(r) {
  const s = r.symbols, m = r.memory, word = a => m[a] | (m[a + 1] << 8);
  const opCount = word(s.IMAGE_OP_COUNT), svCount = word(s.IMAGE_SV_COUNT);
  const ops = Array.from({ length: Math.min(opCount, s.OP_CAPACITY) }, (_, i) => {
    const a = s.OP_BASE + i * s.OP_SIZE;
    return { id: i + 1, kind: m[a], handler: word(a + 2), next: word(a + 4),
      child: word(a + 6), sibling: word(a + 8), operand: word(a + 10), line: word(a + 12) };
  });
  const svs = Array.from({ length: Math.min(svCount, s.SV_CAPACITY) }, (_, i) => {
    const a = s.SV_BASE + i * s.SV_SIZE, address = word(a + 2), length = word(a + 4);
    return { id: i + 1, tag: m[a], bank: m[a + 1], address, length,
      bytes: [...m.slice(address, address + length)] };
  });
  return { stdout: decoder.decode(r.stdout), stderr: decoder.decode(r.stderr),
    termination: r.termination, exitCode: r.exitCode, fault: r.fault,
    tstates: r.state.tstates, phases: r.phases, trace: r.trace,
    traceCount: r.traceCount, traceTruncated: r.traceTruncated,
    probeCount: r.probeCount, probesTruncated: r.probeCount > r.probes.length,
    tokens: r.probes.filter(p => p.port === s.PORT_TOKEN).map(p => ({ tstates: p.tstates,
      ...p.fields, lexeme: decoder.decode(r.source.subarray(p.fields.offset, p.fields.endAddress - s.SOURCE_BASE)) })),
    reductions: r.probes.filter(p => p.port === s.PORT_REDUCE),
    entry: word(s.IMAGE_ENTRY), root: word(s.ROOT_PRINT), opCount, svCount, ops, svs,
    constantBytes: word(s.CONST_PTR) - s.CONST_BASE,
    parserHighWaterBytes: word(s.PARSER_HIGH_WATER) ? word(s.PARSER_HIGH_WATER) - s.PARSER_BASE : null,
    valueHighWaterBytes: r.phases.some(p => p.phase === 2) ? word(s.VALUE_HIGH_WATER) - s.VALUE_BASE : null,
    cpuHighWaterBytes: r.minSp === null ? null : s.CPU_STACK_TOP - r.minSp };
}
