// Synchronous Node adapter for the shared, incrementally driven pin bus.
import { PinMachine } from '../shared/pin-machine.mjs';
export { PORT } from '../shared/pin-machine.mjs';

export function runMachine(image, options = {}) {
  const machine = new PinMachine(image, options);
  while (!machine.done) machine.advance(options.maxTstates ?? 1_000_000);
  const result = machine.result();
  return { ...result, stdout: Buffer.from(result.stdout), stderr: Buffer.from(result.stderr) };
}
