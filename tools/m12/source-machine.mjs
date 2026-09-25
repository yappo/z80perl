import { assembleFile, symbolsOf } from '../m1/assemble.mjs';
import { runMachine } from '../m1/machine.mjs';
import { m12Options } from '../shared/m12-input.mjs';
export { inspectResult } from '../shared/m12-inspect.mjs';
export function runSource(source, { image = assembleFile('runtime/m12.asm'), prepareMemory, ...options } = {}) {
  const bytes = Buffer.from(source), s = symbolsOf(image), defaults = m12Options(bytes, s);
  const result = runMachine(image, { ...defaults, ...options,
    prepareMemory(memory) { defaults.prepareMemory(memory); prepareMemory?.(memory, s); } });
  return { ...result, symbols: s, source: bytes };
}
