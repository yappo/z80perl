import test, { after } from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { createHash } from 'node:crypto';
import { ExecutionSession } from '../../build/web/session.mjs';
import { runSource, inspectResult } from '../../build/m2/tools.mjs';

const metadata = JSON.parse(fs.readFileSync('build/web/runtime.json'));
const binary = new Uint8Array(fs.readFileSync('build/web/interpreter.bin'));
const records = [];
function finish(session) { let n = 0; while (session.status === 'running') { session.advance(); assert.ok(++n < 2_000_000); } return session.snapshot(); }
function record(name, r) { records.push({ name, status: r.status, exitCode: r.exitCode, tstates: r.tstates,
  stdout: r.stdout, stderr: r.stderr, currentOp: r.currentOp, stack: r.valueStack,
  trace: r.trace.map(t => t.id), binarySha256: r.build.binarySha256 }); }
function compare(source, sliceTstates = 25000) {
  const session = new ExecutionSession(metadata, binary, source, { sliceTstates });
  session.start('run'); const r = finish(session), cli = inspectResult(runSource(source));
  for (const key of ['stdout', 'stderr', 'exitCode', 'termination', 'tstates', 'phases', 'trace', 'tokens', 'reductions', 'ops', 'svs',
    'parserHighWaterBytes', 'valueHighWaterBytes', 'cpuHighWaterBytes']) assert.deepEqual(r[key], cli[key], key);
  return r;
}
test('web image matches the committed M2 machine code byte for byte', () => {
  const historical = new Uint8Array(fs.readFileSync('docs/development/results/m2/interpreter.bin'));
  assert.deepEqual(binary, historical);
  assert.equal(createHash('sha256').update(binary).digest('hex'), metadata.binarySha256);
});
test('one-T-state slices cannot duplicate bus writes or OUT events', () => {
  record('single-tick-slices', compare("print 'A', 'A'; print 'A';", 1));
});
test('browser path matches CLI execution and tree observations', () => {
  for (const [name, source] of [
    ['hello', metadata.example], ['empty', ''], ['error', "print 'before';\nprint;"],
    ['utf8', "print '日本語';"], ['capacity', '#'.repeat(4097)],
    ['parentheses', "print 'a', ((('b')));"], ['html-as-text', `print '<img src=x onerror=alert(1)>';`]
  ]) record(name, compare(source));
});
test('compile-only pauses with the complete tree and no executed OP', () => {
  const session = new ExecutionSession(metadata, binary, "print 'A', 'B'; print 'C';");
  session.start('compile'); const r = finish(session);
  assert.equal(r.status, 'paused'); assert.equal(r.pauseReason, 'compiled');
  assert.equal(r.compiled, true); assert.equal(r.traceCount, 0); assert.equal(r.stdout, '');
  assert.equal(r.opCount, 5); assert.equal(r.root, 3); assert.deepEqual(r.valueStack, []);
  record('compile-only', r);
});
test('next-OP stepping pauses before handlers and consumes PRINT arguments exactly once', () => {
  const source = "print 'A', 'B'; print 'C';";
  const session = new ExecutionSession(metadata, binary, source);
  const expected = [
    [1, '', []], [2, '', [1]], [3, '', [1, 2]], [4, 'AB', []], [5, 'AB', [3]]
  ];
  for (const [id, stdout, stack] of expected) {
    session.start('op'); const r = finish(session);
    assert.equal(r.status, 'paused'); assert.equal(r.pauseReason, 'op');
    assert.equal(r.currentOp, id); assert.equal(r.stdout, stdout); assert.deepEqual(r.valueStack, stack);
    record(`before-op-${id}`, r);
  }
  session.start('op'); const r = finish(session);
  assert.equal(r.status, 'normal'); assert.equal(r.stdout, 'ABC'); assert.deepEqual(r.valueStack, []);
  assert.equal(r.tstates, inspectResult(runSource(source)).tstates);
  assert.deepEqual(r.trace.map(t => t.id), [1, 2, 3, 4, 5]); record('stepped-finish', r);
});
test('manual pause preserves state and run resumes the same machine', () => {
  const source = "print 'one'; print 'two';", session = new ExecutionSession(metadata, binary, source, { sliceTstates: 113 });
  session.start('run'); session.advance(); session.pause();
  const paused = session.snapshot(); session.advance();
  assert.equal(session.snapshot().tstates, paused.tstates);
  session.start('run'); const r = finish(session);
  assert.equal(r.stdout, 'onetwo'); assert.equal(r.tstates, inspectResult(runSource(source)).tstates);
  record('pause-resume', r);
});
test('stop is a host action, has no forged exit status, and prevents resumption', () => {
  const session = new ExecutionSession(metadata, binary, "print 'later';", { sliceTstates: 100 });
  session.start(); session.advance(); session.stop();
  const r = session.snapshot(); assert.equal(r.status, 'stopped'); assert.equal(r.exitCode, null); assert.equal(r.stdout, '');
  session.start(); session.advance(); assert.equal(session.snapshot().tstates, r.tstates); record('stopped', r);
});
test('total T-state budget survives repeated slices and yields a distinct timeout', () => {
  const session = new ExecutionSession(metadata, binary, "print 'later';", { maxTstates: 12345, sliceTstates: 101 });
  session.start(); const r = finish(session);
  assert.equal(r.status, 'timeout'); assert.equal(r.tstates, 12345); assert.equal(r.exitCode, null); record('timeout', r);
});
test('a new session cannot retain previous output or runtime state', () => {
  const old = new ExecutionSession(metadata, binary, "print 'old';"); old.start(); finish(old);
  const fresh = new ExecutionSession(metadata, binary, "print 'new';"); fresh.start();
  const r = finish(fresh); assert.equal(r.stdout, 'new'); assert.equal(r.opCount, 2); record('fresh-session', r);
});
test('compile failure never enters runops even in step mode', () => {
  const session = new ExecutionSession(metadata, binary, "print 'before';\nprint;"); session.start('op');
  const r = finish(session); assert.equal(r.status, 'abnormal'); assert.equal(r.traceCount, 0);
  assert.equal(r.stdout, ''); assert.equal(r.currentLine, 2); assert.equal(r.compiled, false); record('step-error', r);
});
after(() => fs.writeFileSync('build/web/session-observations.json', JSON.stringify({
  note: 'Browser session module tested under Node; actual browser UI checks are recorded separately.', records
}, null, 2) + '\n'));
