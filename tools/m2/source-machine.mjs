import { assembleFile, symbolsOf } from '../m1/assemble.mjs';
import { runMachine } from '../m1/machine.mjs';
import { m2Options } from '../shared/m2-input.mjs';
export { inspectResult } from '../shared/m2-inspect.mjs';

// Only place original source bytes, drive the CPU, and observe.
export function runSource(source, { image = assembleFile('runtime/m2.asm'), prepareMemory, ...options } = {}) {
  const bytes = Buffer.from(source), s = symbolsOf(image), defaults = m2Options(bytes, s);
  const result = runMachine(image, { ...defaults, ...options,
    prepareMemory(memory) { defaults.prepareMemory(memory); prepareMemory?.(memory, s); } });
  return { ...result, symbols: s, source: bytes };
}
