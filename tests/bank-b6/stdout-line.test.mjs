import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession, metadata, imageText, source, run, observeBank} from './fixture.mjs';

test('stdout-line stops twice inside one print, ignores stderr, and resumes the same guest', async () => {
  const code = 'my $n=2; warn "warning\\n"; print "one\\ntwo\\n"; print ++$n;';
  const session = await ExecutionSession.create(metadata, imageText, [source(code)]);
  const one = run(session, 'stdout-line');
  assert.equal(one.pauseReason, 'stdout-line');
  assert.equal(one.stdout, 'one\n');
  assert.equal(one.stderr, 'warning\n');
  const two = run(session, 'stdout-line');
  assert.equal(two.pauseReason, 'stdout-line');
  assert.equal(two.stdout, 'one\ntwo\n');
  assert.ok(two.tstates > one.tstates);
  const end = run(session, 'stdout-line');
  assert.equal(end.status, 'normal');
  assert.equal(end.stdout, 'one\ntwo\n3');
});

test('audience stepping pauses on OP starts and individual bytes without skipping a slide', async () => {
  const session = await ExecutionSession.create(metadata, imageText, [source('print "one\\n"; print "two\\nthree\\n";')]);
  assert.equal(run(session, 'stdout-line').stdout, 'one\n');
  const bytes = [];
  let sawOp = false;
  for (let i = 0; i < 30; i++) {
    const r = run(session, 'op-or-stdout');
    assert.equal(r.status, 'paused');
    const projection = observeBank(session.machine, session.image, {activeOnly:true});
    assert.deepEqual(projection.activeOp, r.activeOp);
    assert.equal(projection.selectedUnit?.name, r.selectedUnit?.name);
    assert.deepEqual(projection.pc, r.pc);
    if (r.pauseReason === 'op') {
      assert.ok(r.activeOp);
      sawOp = true;
    } else {
      bytes.push(session.machine.pins.dataOut);
      assert.equal(session.machine.pins.addr & 255, 0xf0);
      if (r.pauseReason === 'stdout-line') break;
      assert.equal(r.pauseReason, 'stdout-byte');
    }
  }
  assert.ok(sawOp);
  assert.equal(Buffer.from(bytes).toString(), 'two\n');
  assert.equal(run(session, 'op-or-stdout').stdout, 'one\ntwo\nt');
  assert.equal(run(session, 'stdout-line').stdout, 'one\ntwo\nthree\n');
  assert.equal(run(session, 'op-or-stdout').stdout, 'one\ntwo\nthree\n');
  assert.equal(run(session, 'run').status, 'normal');
});
