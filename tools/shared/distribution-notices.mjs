// Build-time inputs. The same bytes accompany Web downloads, snapshots and ZPFS media.
import fs from 'node:fs';
import path from 'node:path';

const projectFiles = {
  'z80perl-LICENSE.txt': 'LICENSE',
  'Copying': 'licenses/Copying',
  'Artistic.txt': 'examples/m40/Artistic',
};
const perlFiles = {
  ...projectFiles,
  'Perl-README.txt': 'licenses/Perl-README.txt',
};
const sampleFiles = {
  'module-sources.txt': 'licenses/module-sources.txt',
  ...perlFiles,
  'Config-Tiny-LICENSE.txt': 'examples/m53/Config-Tiny-LICENSE',
};

function readFiles(paths) {
  return Object.fromEntries(Object.entries(paths).map(([name, source]) => [name, fs.readFileSync(source, 'utf8')]));
}

export function mediaLicenseFiles(notices) {
  return Object.entries(notices).map(([name, text]) => ({
    name: 'licenses/' + name, bytes: Buffer.from(text),
  }));
}

export function sampleLicenseFiles(withModules = true) {
  return mediaLicenseFiles(readFiles(withModules ? sampleFiles : projectFiles));
}

export function distributionNotices(sourceDirectory) {
  return readFiles({
    ...sampleFiles,
    'rom-sources.txt': 'licenses/rom-sources.txt',
    'Unicode-3.0.txt': 'licenses/Unicode-3.0.txt',
    'sort-perl.inc': path.join(sourceDirectory, 'sort-perl.inc'),
    'generate-perl-sort.mjs': 'tools/bank/generate-perl-sort.mjs',
  });
}

export function writeNotices(directory, notices) {
  fs.mkdirSync(directory, {recursive: true});
  for (const [name, text] of Object.entries(notices)) fs.writeFileSync(path.join(directory, name), text);
}
