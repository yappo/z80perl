import { assembleFile, symbolsOf } from '../m1/assemble.mjs';
import { runMachine } from '../m1/machine.mjs';
import { m16Options } from '../shared/m16-input.mjs';
export { inspectResult } from '../shared/m16-inspect.mjs';
export function runSource(source, { image = assembleFile('runtime/m16.asm'), prepareMemory, ...options } = {}) {
  const bytes = Buffer.from(source), s = symbolsOf(image), defaults = m16Options(bytes, s);
  const result = runMachine(image, { ...defaults, ...options,
    prepareMemory(memory) { defaults.prepareMemory(memory); prepareMemory?.(memory, s); } });
  return { ...result, symbols: s, source: bytes };
}
