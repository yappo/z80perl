// A byte FIFO on ports E0 (consume one byte) and E1 (0/1 available).
// It knows nothing about filenames, Perl, buffer IDs or memory allocation.
export class ByteInput {
  constructor(bytes = new Uint8Array()) {
    if (!(bytes instanceof Uint8Array)) throw Error('Byte input requires Uint8Array');
    this.bytes = bytes.slice();
    this.position = 0;
  }
  ownsPort(address) { return (address & 255) === 0xe0 || (address & 255) === 0xe1; }
  input(address) {
    const port = address & 255;
    if (port === 0xe1) return Number(this.position < this.bytes.length);
    if (port !== 0xe0) throw Error('Port does not belong to byte input');
    return this.position < this.bytes.length ? this.bytes[this.position++] : 255;
  }
  reset() { this.position = 0; }
  snapshot() { return { version: 1, bytes: this.bytes.slice(), position: this.position }; }
  static restore(saved) {
    if (saved?.version !== 1 || !(saved.bytes instanceof Uint8Array) || !Number.isSafeInteger(saved.position) || saved.position < 0 || saved.position > saved.bytes.length) throw Error('Invalid byte input snapshot');
    const input = new ByteInput(saved.bytes); input.position = saved.position; return input;
  }
}

// Software framing consumed by the Z80 loader, not by the FIFO device:
// kind u8 (0=run, 1=module), u32 LE name/source lengths, then both byte strings.
export function encodeSources(sources) {
  if (!Array.isArray(sources)) throw Error('Expected named byte sources');
  const frames = sources.map(source => {
    if (typeof source?.name !== 'string' || !(source.bytes instanceof Uint8Array)) throw Error('Source requires a name and Uint8Array');
    const kind=source.kind??'run';
    if(!['run','module'].includes(kind))throw Error('Unknown source kind');
    const name = new TextEncoder().encode(source.name), bytes = source.bytes;
    if (name.length > 0xffffffff || bytes.length > 0xffffffff) throw Error('Source length exceeds u32');
    const frame = new Uint8Array(9 + name.length + bytes.length), view = new DataView(frame.buffer);
    frame[0]=Number(kind==='module');
    view.setUint32(1, name.length, true); view.setUint32(5, bytes.length, true);
    frame.set(name, 9); frame.set(bytes, 9 + name.length); return frame;
  });
  const result = new Uint8Array(frames.reduce((n, frame) => n + frame.length, 0));
  let at = 0; for (const frame of frames) { result.set(frame, at); at += frame.length; }
  return result;
}
