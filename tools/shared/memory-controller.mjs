// Byte latches and RAM/ROM only. All software policy belongs to the Z80.
export const MEMORY_VERSION = 1;
export const PAGE_BYTES = 4096;
export const WINDOW_COUNT = 16;
export const SELECTOR_BASE = 0x80;

const unsigned = (n, maximum, label) => {
  if (!Number.isInteger(n) || n < 0 || n > maximum) throw Error(`Invalid ${label}`);
  return n;
};

export function standardMemoryProfile(ramPages = 256) {
  unsigned(ramPages, 0x8000, 'RAM page count');
  if (ramPages < 16) throw Error('Standard profile requires 16 RAM pages');
  return { version: MEMORY_VERSION, pageBytes: PAGE_BYTES,
    ranges: [{ first: 0, count: ramPages, kind: 'ram' }, { first: 0x8000, count: 64, kind: 'rom' }],
    reset: [0x8000, 0x8001, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15] };
}

function validateProfile(profile) {
  if (profile?.version !== MEMORY_VERSION || profile.pageBytes !== PAGE_BYTES ||
      !Array.isArray(profile.ranges) || !Array.isArray(profile.reset) || profile.reset.length !== WINDOW_COUNT) {
    throw Error('Invalid memory profile/version');
  }
  const occupied = new Uint8Array(65536);
  for (const r of profile.ranges) {
    unsigned(r.first, 65535, 'range start'); unsigned(r.count, 65536, 'range count');
    if (!r.count || r.first + r.count > 65536 || !['ram', 'rom'].includes(r.kind)) throw Error('Invalid physical range');
    for (let p = r.first; p < r.first + r.count; p++) {
      if (occupied[p]) throw Error('Overlapping physical ranges');
      occupied[p] = 1;
    }
  }
  profile.reset.forEach(p => unsigned(p, 65535, 'reset selector'));
  return structuredClone(profile);
}

export class MemoryController {
  #pages = new Map();
  #profile;
  #mapping;
  #readWindows;
  #writeWindows;
  constructor(profile = standardMemoryProfile()) {
    this.#profile = validateProfile(profile);
    for (const r of this.#profile.ranges) for (let p = r.first; p < r.first + r.count; p++) {
      this.#pages.set(p, { kind: r.kind, bytes: new Uint8Array(PAGE_BYTES).fill(r.kind === 'rom' ? 255 : 0) });
    }
    this.reset();
  }
  get profile() { return structuredClone(this.#profile); }
  get mapping() { return [...this.#mapping]; }
  reset() {
    this.#mapping = Uint16Array.from(this.#profile.reset);
    this.#readWindows = new Array(WINDOW_COUNT);
    this.#writeWindows = new Array(WINDOW_COUNT);
    for (let w=0;w<WINDOW_COUNT;w++) this.#resolveWindow(w);
  }
  #resolveWindow(window) {
    const page = this.#pages.get(this.#mapping[window]);
    this.#readWindows[window] = page?.bytes;
    this.#writeWindows[window] = page?.kind === 'ram' ? page.bytes : undefined;
  }
  physicalAddress(address) { return this.#mapping[address >>> 12] * PAGE_BYTES + (address & 4095); }
  locate(address) {
    unsigned(address, 65535, 'CPU address');
    return { page: this.#mapping[address >>> 12], offset: address & 4095 };
  }
  read(address) {
    return this.#readWindows[address >>> 12]?.[address & 4095] ?? 255;
  }
  write(address, value) {
    const bytes = this.#writeWindows[address >>> 12];
    if (bytes) bytes[address & 4095] = value;
  }
  ownsPort(address) { return (address & 255) >= SELECTOR_BASE && (address & 255) < SELECTOR_BASE + 32; }
  input(address) {
    if (!this.ownsPort(address)) return 255;
    const register = (address & 255) - SELECTOR_BASE;
    return (this.#mapping[register >>> 1] >>> ((register & 1) * 8)) & 255;
  }
  output(address, value) {
    if (!this.ownsPort(address)) return false;
    const register = (address & 255) - SELECTOR_BASE, shift = (register & 1) * 8;
    this.#mapping[register >>> 1] = (this.#mapping[register >>> 1] & (65535 ^ (255 << shift))) | ((value & 255) << shift);
    this.#resolveWindow(register >>> 1);
    return true;
  }
  // Host image loading is distinct from a CPU bus write, including for ROM.
  load(page, offset, bytes) {
    unsigned(page, 65535, 'physical page'); unsigned(offset, 4095, 'physical offset');
    const target = this.#pages.get(page);
    if (!target || !(bytes instanceof Uint8Array) || offset + bytes.length > PAGE_BYTES) throw Error('Image outside installed page');
    target.bytes.set(bytes, offset);
  }
  peekPhysical(page, offset = 0, length = PAGE_BYTES - offset) {
    unsigned(page, 65535, 'physical page'); unsigned(offset, PAGE_BYTES, 'physical offset');
    unsigned(length, PAGE_BYTES - offset, 'physical length');
    return this.#pages.get(page)?.bytes.slice(offset, offset + length) ?? new Uint8Array(length).fill(255);
  }
  peekCpu(address = 0, length = 65536 - address) {
    unsigned(address, 65535, 'CPU address'); unsigned(length, 65536 - address, 'CPU length');
    return Uint8Array.from({ length }, (_, i) => this.read(address + i));
  }
  snapshot() {
    return { version: MEMORY_VERSION, profile: this.profile, mapping: this.mapping,
      pages: [...this.#pages].map(([id, p]) => ({ id, bytes: p.bytes.slice() })) };
  }
  static restore(saved) {
    if (saved?.version !== MEMORY_VERSION || !Array.isArray(saved.mapping) || saved.mapping.length !== WINDOW_COUNT || !Array.isArray(saved.pages)) throw Error('Invalid memory snapshot');
    const memory = new MemoryController(saved.profile), seen = new Set();
    if (saved.pages.length !== memory.#pages.size) throw Error('Incomplete memory snapshot');
    saved.mapping.forEach(p => unsigned(p, 65535, 'snapshot selector'));
    for (const p of saved.pages) {
      if (seen.has(p.id) || !memory.#pages.has(p.id) || !(p.bytes instanceof Uint8Array) || p.bytes.length !== PAGE_BYTES) throw Error('Invalid snapshot page');
      seen.add(p.id); memory.load(p.id, 0, p.bytes);
    }
    memory.#mapping = Uint16Array.from(saved.mapping);
    for (let w=0;w<WINDOW_COUNT;w++) memory.#resolveWindow(w);
    return memory;
  }
}
