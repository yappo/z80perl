import fs from 'node:fs';
import path from 'node:path';
import {createHash} from 'node:crypto';

const hash = bytes => createHash('sha256').update(bytes).digest('hex');

// The host runs a script from disk that the guest receives as source input.
export function referenceFileHashes(directory, driver) {
  const files = new Map();
  for (const entry of fs.readdirSync(directory, {recursive: true, withFileTypes: true})) {
    if (!entry.isFile()) continue;
    const absolute = path.join(entry.parentPath, entry.name);
    const name = path.relative(directory, absolute).split(path.sep).join('/');
    if (name !== driver) files.set(name, hash(fs.readFileSync(absolute)));
  }
  return files;
}

export function compareMediaFiles(directory, driver, mediaFiles) {
  const expected = referenceFileHashes(directory, driver);
  const actual = new Map(mediaFiles.map(file => [file.name, file.bytes]));
  if (actual.size !== mediaFiles.length) throw new Error('Duplicate file name on guest media');
  const names = [...new Set([...expected.keys(), ...actual.keys()])].sort();
  return names.map(name => {
    const bytes = actual.get(name);
    const sha256 = bytes === undefined ? null : hash(bytes);
    const reference = expected.get(name);
    if (sha256 === reference) return {name, equal: true, bytes: bytes.length, sha256};
    const reason = bytes === undefined ? 'missing' : reference === undefined ? 'unexpected' : 'changed';
    return {name, equal: false, reason, bytes: bytes?.length ?? null, sha256, expectedSha256: reference ?? null};
  });
}
