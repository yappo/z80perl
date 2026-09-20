import { assembleFile, symbolsOf } from '../m1/assemble.mjs';
import { runMachine } from '../m1/machine.mjs';

// Host responsibility: load the original bytes and length, drive pins, observe.
// The source is not tokenized or compiled here.
export function runSource(source, { image = assembleFile('runtime/m2.asm'),
  maxTstates = 20_000_000, prepareMemory, ...options } = {}) {
  const bytes = Buffer.from(source);
  if (bytes.length > 65535) throw new Error('Source length exceeds the 16-bit input protocol');
  const s = symbolsOf(image);
  const wordFields = { kind: s.TOKEN_KIND, sv: s.TOKEN_VALUE, line: s.TOKEN_LINE,
    offset: s.TOKEN_OFFSET, endAddress: s.LEX_PTR };
  const result = runMachine(image, { maxTstates, memoryFill: 0xa5, stackPhases: [2, 4],
    writableRanges: [[s.IMAGE_HEADER, s.SOURCE_LENGTH + 2], [s.CONST_BASE, s.CONST_END],
      [s.OP_BASE, s.OP_END], [s.SV_BASE, s.SV_END], [s.PARSER_BASE, s.PARSER_END],
      [s.VALUE_BASE, s.VALUE_END], [s.VALUE_SP, s.STATE_END],
      [s.M2_STATE_BASE, s.M2_STATE_END], [s.CPU_STACK_MIN, 65536]],
    probePorts: { [s.PORT_TOKEN]: wordFields,
      [s.PORT_REDUCE]: { rule: s.REDUCE_RULE, state: s.PARSE_STATE, line: s.TOKEN_LINE } },
    ...options,
    prepareMemory(memory) {
      memory.set(bytes.subarray(0, s.SOURCE_END - s.SOURCE_BASE), s.SOURCE_BASE);
      memory[s.SOURCE_LENGTH] = bytes.length & 255;
      memory[s.SOURCE_LENGTH + 1] = bytes.length >>> 8;
      prepareMemory?.(memory, s);
    } });
  return { ...result, symbols: s, source: bytes };
}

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
  return { stdout: r.stdout.toString('utf8'), stderr: r.stderr.toString('utf8'),
    termination: r.termination, exitCode: r.exitCode, fault: r.fault,
    tstates: r.state.tstates, phases: r.phases, trace: r.trace,
    traceCount: r.traceCount, traceTruncated: r.traceTruncated,
    probeCount: r.probeCount, probesTruncated: r.probeCount > r.probes.length,
    tokens: r.probes.filter(p => p.port === s.PORT_TOKEN).map(p => ({ tstates: p.tstates,
      ...p.fields, lexeme: r.source.subarray(p.fields.offset, p.fields.endAddress - s.SOURCE_BASE).toString('utf8') })),
    reductions: r.probes.filter(p => p.port === s.PORT_REDUCE),
    entry: word(s.IMAGE_ENTRY), root: word(s.ROOT_PRINT), opCount, svCount, ops, svs,
    constantBytes: word(s.CONST_PTR) - s.CONST_BASE,
    parserHighWaterBytes: word(s.PARSER_HIGH_WATER) ? word(s.PARSER_HIGH_WATER) - s.PARSER_BASE : null,
    valueHighWaterBytes: r.phases.some(p => p.phase === 2) ? word(s.VALUE_HIGH_WATER) - s.VALUE_BASE : null,
    cpuHighWaterBytes: r.minSp === null ? null : s.CPU_STACK_TOP - r.minSp };
}
