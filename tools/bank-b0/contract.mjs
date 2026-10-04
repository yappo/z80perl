// Reviewable B0 contract. Only the probes consume it; ABI21 is still current.
export const machineContract = Object.freeze({
  format: 'perl-computer-memory', version: 1, status: 'B0-proposal-with-probes',
  cpuAddressBits: 16, pageBytes: 4096, pageNumberBits: 16, windows: 16,
  selectorPorts: { first: 0x80, last: 0x9f, decodeBits: 8, bytesPerWindow: 2, order: 'little-endian',
    write: 'Each byte immediately changes the mapping; no transaction or rollback.', read: 'Current byte; no side effect.' },
  profile: { ram: { firstPage: 0, pages: 256 }, rom: { firstPage: 0x8000, pages: 64 } },
  resetMapping: [0x8000, 0x8001, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15],
  uninstalledRead: 255, uninstalledWrite: 'ignored', romWrite: 'ignored', resetRam: 'preserved',
  cpuWindows: [
    [0, 2, 'resident-code'], [2, 2, 'code'], [4, 1, 'table'], [5, 1, 'directory'],
    [6, 1, 'source-A'], [7, 1, 'source-B'], [8, 1, 'output'], [9, 1, 'OP'],
    [10, 1, 'SV'], [11, 1, 'working-data'], [12, 1, 'context'], [13, 1, 'language-stack'],
    [14, 1, 'resident-roots'], [15, 1, 'CPU-stack'],
  ],
  hardwareProtection: false, interrupts: 'No external interrupt input in B0 probes; CPU code begins with DI.',
});

const record = fields => {
  let bytes = 0;
  return { fields: fields.map(([name, width, meaning]) => {
    const field = { name, offset: bytes, bytes: width, meaning }; bytes += width; return field;
  }), get bytes() { return bytes; } };
};
export const abiProposal = {
  format: 'perl-computer-record-layout', version: 'B0-draft-1', implementedPerlAbi: 21,
  endian: 'little', idBits: 32, idNull: 0, idAllocation: 'monotonic; do not wrap or reuse live identity',
  physicalPointer: { pageBits: 16, offsetBits: 16, offsetMaximum: 4095, absentPage: 65535 },
  directory: { digitBits: 8, levels: 4, entryBytes: 4, blockBytes: 1024, residentRootBytes: 4,
    absent: 'page=FFFF; no CPU pointer is a persistent ID',
    lifetime: 'Lazy blocks. Free empty blocks and physical object storage; ID exhaustion is an explicit error.' },
  arithmetic: 'Language IV remains signed 16-bit; internal sizes, counters and IDs never silently wrap.',
  records: {
    sv: record([['tag', 1, 'value kind'], ['flags', 1, 'readonly and value attributes'], ['reserved', 2, 'zero'],
      ['refcount', 4, 'checked owner count'], ['payload', 4, 'IV low word, buffer ID, referent ID or descriptor ID'],
      ['position', 4, 'buffer byte offset or type-specific metadata'], ['length', 4, 'byte length'], ['aux', 4, 'type-specific descriptor ID']]),
    op: record([['kind', 2, 'handler table index'], ['flags', 2, 'context and OP flags'], ['next', 4, 'OP ID'],
      ['child', 4, 'OP ID'], ['sibling', 4, 'OP ID'], ['operand', 4, 'typed operand ID'],
      ['location', 4, 'source-location ID'], ['aux', 4, 'typed extra operand'], ['reserved', 4, 'zero']]),
    location: record([['unit', 4, 'compilation-unit ID'], ['line', 4, 'line number'], ['byte', 4, 'source byte position'], ['column', 4, 'byte column, not UTF-8 character count']]),
    binding: record([['name', 4, 'persistent name ID'], ['value', 4, 'owned SV ID'], ['scope', 4, 'scope ID'], ['flags', 4, 'binding attributes']]),
    name: record([['buffer', 4, 'owned immutable byte buffer ID'], ['start', 4, 'byte offset'], ['length', 4, 'byte length'], ['hash', 4, 'optional cached hash; zero if unused']]),
    parserFrame: record([['state', 2, 'LALR state'], ['flags', 2, 'semantic flags'], ['first', 4, 'OP ID'], ['last', 4, 'OP ID'],
      ['root', 4, 'OP ID'], ['count', 4, 'checked count'], ['location', 4, 'location ID'], ['binding', 4, 'binding ID'], ['spare', 4, 'semantic descriptor ID']]),
    callFrame: record([['returnOp', 4, 'OP ID'], ['cv', 4, 'owned CODE ID'], ['parent', 4, 'call-frame ID'],
      ['arguments', 4, 'AV ID'], ['pad', 4, 'pad ID'], ['scope', 4, 'scope-stack position'], ['valueBase', 4, 'value-stack position'],
      ['markBase', 4, 'MARK position'], ['context', 4, 'scalar/list/void'], ['savedDefault', 4, 'SV ID'], ['savedLoop', 4, 'loop-frame ID'],
      ['unit', 4, 'unit ID'], ['location', 4, 'location ID'], ['savedPad', 4, 'saved-pad stack position'], ['flags', 4, 'control flags'], ['aux', 4, 'control descriptor ID']]),
    buffer: record([['refcount', 4, 'checked owner count'], ['length', 4, 'byte length'], ['capacity', 4, 'allocated bytes'],
      ['pageIndexRoot', 4, 'physical directory pointer'], ['pageCount', 4, 'checked count'], ['flags', 4, 'buffer flags'], ['owner', 4, 'optional owner ID'], ['reserved', 4, 'zero']]),
    // Exact subfields are migration contracts for B4/B5, not implemented records.
    unit: record([['headerAndRoots', 64, 'refcount, source/name/OP/constant roots and flags; B5 assigns subfields']]),
    loopFrame: record([['controlAndOwners', 64, 'B4 widens the existing 32-byte loop record without dropping fields']]),
    compileContext: record([['header', 64, 'unit, parent, state and roots'], ['lexer', 128, 'input cursor, token, quote state'],
      ['parser', 64, 'parser stack descriptors'], ['fold', 128, 'constant-evaluation state'], ['symbols', 128, 'name/pad/scope roots'],
      ['compilerScratch', 1536, 'compiler scratch by B5 field audit'], ['runtimeScratch', 1024, 'nested evaluation working state'], ['reserve', 1024, 'must remain within page']]),
  },
  residentRamBudget: { gate: 64, rootsAndCounters: 256, bootProfile: 256, diagnostics: 128, scratch: 512, resolvedViews: 128 },
  // Preserve current logical capacities, with wider records and extra payload room.
  initialReservations: [
    ['source-bytes', 8192], ['constant-bytes', 4096], ['SV-768', 768 * 24], ['OP-512', 512 * 32],
    ['locations-512', 512 * 16], ['names-256', 256 * 16], ['pads-128', 128 * 16], ['globals-128', 128 * 16],
    ['parser-128', 128 * 32], ['values-1024', 1024 * 4], ['calls-32', 32 * 64], ['saved-pads-512', 512 * 4],
    ['units-64', 64 * 64], ['functions-64', 64 * 16], ['captures-128', 128 * 8], ['seeds', 1024],
    ['scope', 1024], ['compile-scope', 1024], ['MARK-64', 64 * 4], ['loops-14', 14 * 64],
    ['compile-context', 4096], ['PV-AV-HV-payload', 65536], ['ID-directories', 65536], ['allocator-metadata', 8192],
  ],
};
