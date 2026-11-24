import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {gunzipSync} from 'node:zlib';
import {ExecutionSession, imageText, metadata} from './fixture.mjs';

test('the projected Perl clock starts on the title and keeps time across page turns and overtime', async () => {
  const saved = gunzipSync(fs.readFileSync('build/web/projection-start.gz')).toString();
  const session = await ExecutionSession.restore(metadata,imageText,saved);
  const start = 1700000000;
  let elapsed = 0;
  session.machine.clock.now = () => (start + elapsed) * 1000;
  session.stdin.closed = false;
  function nextLine(key) {
    if (key) {
      session.stdin.bytes = Buffer.from(key);
      session.stdin.position = 0;
    }
    session.machine.stdout.length = 0;
    session.start('stdout-line');
    while (session.status === 'running') session.advance();
    assert.equal(session.status,'paused',Buffer.from(session.machine.stderr).toString());
    return Buffer.from(session.machine.stdout).toString().trimEnd();
  }

  assert.equal(nextLine(),'clock\t00:00 / 20:00');
  assert.match(nextLine(),/^0\t\d+\ttitle\t/);
  assert.equal(nextLine('T'),'clock\t00:00 / 20:00');
  elapsed = 59;
  assert.equal(nextLine('T'),'clock\t00:59 / 20:00');
  assert.match(nextLine('>'),/^1\t\d+\torigin\t/);
  elapsed = 60;
  assert.equal(nextLine('T'),'clock\t01:00 / 20:00');
  assert.match(nextLine('<'),/^0\t\d+\ttitle/);
  for (const [seconds,expected] of [[1199,'19:59'],[1200,'20:00'],[1201,'20:01']]) {
    elapsed = seconds;
    assert.equal(nextLine('T'),'clock\t'+expected+' / 20:00');
  }
});
