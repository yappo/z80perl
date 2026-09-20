import fs from 'node:fs';
import path from 'node:path';
import { assemble } from '../../z80emuweb/packages/assembler-z80/src/assembler.ts';

// Paths in listing/symbol artifacts are repository-relative, not machine-specific.
export function assembleSource(source, filename = 'test.asm', root = process.cwd()) {
  const result = assemble(source, { filename, addressRange: { start: 0, end: 0xffff },
    includeResolver(from, includePath) {
      const filename = path.posix.normalize(path.posix.join(path.posix.dirname(from), includePath));
      const full = path.resolve(root, filename);
      if (!full.startsWith(path.resolve(root) + path.sep)) throw new Error('Include outside project');
      return { filename, source: fs.readFileSync(full, 'utf8') };
    }
  });
  if (!result.ok) throw new Error(JSON.stringify(result.diagnostics, null, 2));
  return result;
}

export function assembleFile(filename, root = process.cwd()) {
  return assembleSource(fs.readFileSync(path.join(root, filename), 'utf8'), filename, root);
}

export function symbolsOf(image) {
  return Object.fromEntries(image.symbols.map(s => [s.name.toUpperCase(), s.value]));
}

export function writeArtifacts(image, stem) {
  fs.mkdirSync(path.dirname(stem), { recursive: true });
  fs.writeFileSync(stem + '.bin', image.binary);
  fs.writeFileSync(stem + '.lst', image.lst);
  fs.writeFileSync(stem + '.sym', image.sym);
  fs.writeFileSync(stem + '.hex.txt', image.dump);
  fs.writeFileSync(stem + '.listing.json', JSON.stringify(image.listing, null, 2) + '\n');
}
