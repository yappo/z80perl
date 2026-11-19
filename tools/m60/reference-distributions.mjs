// Run the distribution files as programs as well as comparing the require wrapper.
// The pinned Perl and its libraries must be from the same build.
import fs from 'node:fs';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {spawnSync} from 'node:child_process';

const directory = process.argv[2];
if (!directory) throw Error('Usage: reference-distributions.mjs OUTPUT_DIRECTORY');
const output = path.resolve(directory);
const perl = path.resolve('build/m0/reference/perl-5.44.0');
const medium = JSON.parse(fs.readFileSync('docs/development/results/m59/prepared-extra-files.json'));
const distributions = [
  ['Class::Accessor::Lite', 'build/m42/distribution/Class-Accessor-Lite-0.08'],
  ['Config::Tiny', 'build/m53/reference/Config-Tiny-2.30'],
];
fs.mkdirSync(output, {recursive: true});
const results = [];
for (const [distribution, root] of distributions) {
  const files = fs.readdirSync(root, {recursive: true}).filter(name => name.endsWith('.t')).sort();
  const manifest = fs.readFileSync(path.join(root, 'MANIFEST'), 'utf8')
    .split(/\r?\n/).map(line => line.trim().split(/\s+/)[0]).filter(name => name.endsWith('.t')).sort();
  if (JSON.stringify(files) !== JSON.stringify(manifest)) throw Error('Distribution and MANIFEST differ: ' + root);
  for (const file of files) {
    const sha256 = createHash('sha256').update(fs.readFileSync(path.join(root, file))).digest('hex');
    const entry = medium.find(f => f.source === path.join(root, file));
    if (entry?.sha256 !== sha256 || entry.name !== file) throw Error('Prepared test differs: ' + file);
    const cwd = fs.mkdtempSync(path.join(output, 'reference-'));
    fs.cpSync(root, cwd, {recursive: true});
    fs.mkdirSync(path.join(cwd, 'tmp'), {recursive: true});
    const run = spawnSync(path.join(perl, 'perl'), ['-I'+path.join(perl, 'lib'), '-Ilib', file], {
      cwd, encoding: 'utf8', timeout: 30000, env: {PATH: process.env.PATH, TMPDIR: path.join(cwd, 'tmp')},
    });
    if (run.error || run.signal) throw Error('Reference did not complete: ' + file, {cause: run.error});
    results.push({distribution, file, sha256, exitCode: run.status, stdout: run.stdout, stderr: run.stderr});
  }
}
fs.writeFileSync(path.join(output, 'direct.json'), JSON.stringify(results, null, 2) + '\n');
