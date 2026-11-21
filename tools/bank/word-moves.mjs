// Work only within one straight-line block. Unknown instructions and labels
// conservatively require the original result registers and flags.
function overwritten(code, at, pair) {
  const parts = [...pair];
  const live = new Set(parts);
  for (let i = at; i < code.length && i < at + 24; ++i) {
    const s = code[i].s.toUpperCase();
    if (pair === 'F' && /^(AND|OR|XOR|SUB|CP)\s|^ADD A,/.test(s)) return true;
    const ld = /^LD ([^,]+),(.+)$/.exec(s);
    if (!ld) return false;
    // LD A,I / LD A,R have special flag semantics. Do not look past them.
    if (/^LD A,[IR]$/.test(s)) return false;
    if (pair === 'F') continue;
    const reads = ld[2] + (ld[1].startsWith('(') ? ' ' + ld[1] : '');
    for (const token of reads.match(/[A-Z_][A-Z0-9_]*/g) ?? []) {
      if (token === pair || live.has(token)) return false;
    }
    if (ld[1] === pair) return true;
    live.delete(ld[1]);
    if (!live.size) return true;
  }
  return false;
}

export function generateWordMoves(lines, constants, room) {
  const addresses = new Map();
  for (const line of constants) {
    const a = /^(\w+) EQU (0x[\da-f]+|\d+)$/i.exec(line);
    if (a) addresses.set(a[1].toUpperCase(), Number(a[2]));
  }
  function address(expr) {
    const m = /^(\w+)(?:\+(\d+))?$/.exec(expr);
    if (!m) return NaN;
    const base = /^(?:0x[\da-f]+|\d+)$/i.test(m[1]) ? Number(m[1]) : addresses.get(m[1].toUpperCase());
    return base + Number(m[2] ?? 0);
  }
  const code = lines.map((line, i) => ({s: line.trim(), i}))
    .filter(row => row.s && !row.s.startsWith(';'));
  let wordMoves = 0;
  let shortMoves = 0;
  for (let i = 0; i < code.length; i++) {
    if (code[i].s !== 'LDIR') continue;
    const load = /^LD BC,(\d+)$/i.exec(code[i - 1]?.s ?? '');
    const count = load ? Number(load[1]) : 0;
    if (count < 2 || count > 7) continue;

    const setup = [code[i - 3], code[i - 2]].filter(Boolean);
    const origin = setup.map(row => /^LD HL,([\w+]+)$/i.exec(row.s)).find(Boolean);
    const target = setup.map(row => /^LD DE,([\w+]+)$/i.exec(row.s)).find(Boolean);
    if (count === 4 && origin && target && overwritten(code, i + 1, 'F')) {
      const from = address(origin[1]);
      const to = address(target[1]);
      // Two windows can map the same physical page. Compare page offsets
      // even when the CPU addresses refer to different windows.
      const fromOffset = from & 4095;
      const toOffset = to & 4095;
      if (from >= 0x4000 && to >= 0x4000 && from <= 65532 && to <= 65532 &&
          fromOffset <= 4092 && toOffset <= 4092 && Math.abs(fromOffset - toOffset) >= 4) {
        const result = [
          'LD HL,(' + from + ')', 'LD (' + to + '),HL',
          'LD HL,(' + (from + 2) + ')', 'LD (' + (to + 2) + '),HL',
        ];
        if (!overwritten(code, i + 1, 'HL')) result.push('LD HL,' + ((from + 4) & 65535));
        if (!overwritten(code, i + 1, 'DE')) result.push('LD DE,' + ((to + 4) & 65535));
        if (!overwritten(code, i + 1, 'BC')) result.push('LD BC,0');
        const growth = 1 + 3 * (result.length - 4);
        if (growth <= room) {
          for (const row of setup) lines[row.i] = '';
          lines[code[i - 1].i] = '';
          lines[code[i].i] = result.join('\n');
          room -= growth;
          wordMoves++;
          continue;
        }
      }
    }
    const growth = 2 * (count - 1);
    if (growth <= room) {
      lines[code[i].i] = Array(count).fill('LDI').join('\n');
      room -= growth;
      shortMoves++;
    }
  }
  // For longer transfers a repeated group of LDI instructions saves the
  // repeat cost without pushing a return address into either memory range.
  let longMoves = 0;
  for (let i = 1; i < code.length; i++) {
    if (code[i].s !== 'LDIR') continue;
    let previous = i - 1;
    if (/^LD \(HL\),(0|255)$/i.test(code[previous].s)) previous--;
    const load = /^LD BC,(\d+)$/i.exec(code[previous]?.s ?? '');
    const count = load ? Number(load[1]) : 0;
    if (count < 8 || count > 65535) continue;
    const block = Math.min(count, 16);
    const repeat = count > block;
    const prefix = count % block;
    const growth = 2 * (prefix + block - 1) + (repeat ? 3 : 0);
    if (growth > room) continue;
    const label = 'kernel_copy_block_' + longMoves++;
    lines[code[i].i] = [
      ...Array(prefix).fill('LDI'),
      ...(repeat ? [label + ':'] : []),
      ...Array(block).fill('LDI'),
      ...(repeat ? ['JP PE,' + label] : []),
    ].join('\n');
    room -= growth;
  }
  return {wordMoves, shortMoves, longMoves};
}
