// Compare each guest process with both the same require wrapper and the test
// run as a standalone program. Let Perl's TAP parser validate its own protocol.
import fs from 'node:fs';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {spawnSync} from 'node:child_process';

const [batchDir, snapshotManifest, directFile, destination] = process.argv.slice(2);
if (!destination) throw Error('Usage: compare-distributions.mjs BATCH SNAPSHOT_MANIFEST DIRECT_RESULTS OUTPUT');
const json = file => JSON.parse(fs.readFileSync(file));
const batch = json(path.join(batchDir, 'batch.json'));
const base = json(snapshotManifest);
const direct = json(directFile);
const perl = path.resolve('build/m0/reference/perl-5.44.0');
const parseTap = `use TAP::Parser; use JSON::PP;
my $tap = do { local $/; <STDIN> } // '';
open my $input, '<', \\$tap or die $!;
my $p = TAP::Parser->new({source => $input});
1 while $p->next;
print encode_json({plan=>$p->tests_planned, run=>$p->tests_run, failed=>[$p->failed],
  skipAll=>$p->skip_all, skipped=>[$p->skipped], todo=>[$p->todo], errors=>[$p->parse_errors]});`;
function tap(output) {
  const parsed = spawnSync(path.join(perl, 'perl'), ['-I'+path.join(perl, 'lib'), '-e', parseTap],
    {input: output, encoding: 'utf8'});
  if (parsed.status !== 0) throw Error(parsed.stderr);
  return JSON.parse(parsed.stdout);
}
function differences(before, after) {
  const names = [...new Set([...before.keys(), ...after.keys()])].sort();
  return names.filter(p => before.get(p) !== after.get(p)).map(name => ({name, sha256: after.get(name) ?? null}));
}
const initial = new Map(base.files.map(f => [f.name, f.sha256]));
const omitted = new Set(['lib/Config.pm','lib/Config_heavy.pl','lib/Config_git.pl']);
const hostInitial = new Map([...initial].filter(([name]) => !omitted.has(name)));
const hash = bytes => createHash('sha256').update(bytes).digest('hex');
function hostChanges(directory) {
  const files = fs.readdirSync(directory, {recursive:true, withFileTypes:true}).filter(f => f.isFile());
  const content = new Map();
  for (const file of files) {
    const absolute = path.resolve(file.parentPath, file.name);
    const name = path.relative(directory, absolute);
    if (name === 'runner.pl') continue;
    content.set(name, hash(fs.readFileSync(absolute)));
  }
  return differences(hostInitial, content);
}
const tests = [];
for (const host of direct) {
  const i = batch.selected.indexOf(host.file), row = batch.results[i];
  const reference = {exitCode:host.exitCode,stdout:host.stdout,stderr:host.stderr,tap:tap(host.stdout)};
  const test = {distribution:host.distribution, path:host.file, sha256:host.sha256, directPerl:reference};
  tests.push(test);
  if (!row) { test.outcome='unexecuted'; continue; }
  if (!row.checks) { test.outcome='runner-error'; test.error=row.error ?? row.signal ?? row.processExit; continue; }
  const r = json(path.join(batchDir, row.result));
  if (r.sourceSha256 !== host.sha256 || r.testPath !== host.file || r.snapshotSha256 !== base.snapshotSha256 ||
      r.image !== base.image) throw Error('Result provenance differs: '+host.file);
  const {status, exitCode, stdout, stderr, tstates, afterPreparation, ownership} = r.actual;
  test.guest={status,exitCode,stdout,stderr,tstates,afterPreparation,ownership,tap:tap(stdout)};
  test.wrapperPerl={exitCode:r.reference.status,stdout:r.reference.stdout,stderr:r.reference.stderr};
  test.wrapperChecks = r.checks;
  test.mediaChanges = r.mediaAfter && differences(initial,new Map(r.mediaAfter.map(f=>[f.name,f.sha256])));
  test.hostMediaChanges = hostChanges(r.referenceDirectory);
  const same = r.passed && status === 'normal' && exitCode === 0 && host.exitCode === exitCode &&
    stdout === host.stdout && stderr === host.stderr &&
    !test.guest.tap.errors.length && !test.guest.tap.failed.length &&
    JSON.stringify(test.mediaChanges) === JSON.stringify(test.hostMediaChanges);
  test.outcome = same ? (test.guest.tap.skipAll ? 'skip-all' : 'pass') : 'difference';
}
if (batch.selected.some(name=>!direct.some(t=>t.file===name))) throw Error('Unrecognized test in batch');
fs.mkdirSync(path.dirname(destination), {recursive:true});
fs.writeFileSync(destination, JSON.stringify({image:base.image, snapshotSha256:base.snapshotSha256,
  preparationTstates:base.tstates, tests},null,2)+'\n');
