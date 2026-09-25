import { defineConfig } from 'vitest/config';

// Run the dependency's own CPU tests (including bus timing) and assembler tests.
// Do not need to install/build the unrelated browser and BASIC packages.
export default defineConfig({ test: { include: [
  'z80emuweb/packages/core-z80/tests/*.test.ts',
  'z80emuweb/packages/assembler-z80/tests/assembler.test.ts',
  'z80emuweb/packages/assembler-z80/tests/validation.test.ts'
] } });
