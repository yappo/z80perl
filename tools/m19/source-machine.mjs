import { assembleFile, symbolsOf } from '../m1/assemble.mjs';
import { runMachine } from '../m1/machine.mjs';
import { m19Options } from '../shared/m19-input.mjs';
export { inspectResult } from '../shared/m19-inspect.mjs';
export function runSource(source, { image = assembleFile('runtime/m19.asm'), prepareMemory, ...options } = {}) {
  const bytes = Buffer.from(source), s = symbolsOf(image), defaults = m19Options(bytes, s);
  const result = runMachine(image, { ...defaults, ...options,
    prepareMemory(memory) { defaults.prepareMemory(memory); prepareMemory?.(memory, s); } });
  return { ...result, symbols: s, source: bytes };
}
