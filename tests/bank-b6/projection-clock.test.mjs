import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {gunzipSync} from 'node:zlib';
import {ExecutionSession, imageText, metadata} from './fixture.mjs';

test('the Perl clocks track elapsed time and recalculate the page budget on navigation', async () => {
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

  const opening = nextLine();
  const title = nextLine();
  assert.match(title,/^0\t\d+\ttitle\t/);
  const last = Number(title.split('\t')[1]);
  let deadline;
  function clockLine(event) {
    const minutes = String(Math.floor(elapsed / 60)).padStart(2,'0');
    const seconds = String(elapsed % 60).padStart(2,'0');
    return [event,minutes + ':' + seconds + ' / 20:00',deadline - elapsed].join('\t');
  }
  function enter(page, line) {
    deadline = elapsed + Math.floor((1200 - elapsed) / (last + 1 - page));
    assert.equal(line,clockLine('page-clock'));
  }
  function tick(at) {
    elapsed = at;
    assert.equal(nextLine('T'),clockLine('clock'));
  }
  function jump(page) {
    return nextLine(Buffer.from([74,page & 255,page >> 8]));
  }

  enter(0,opening);
  const firstBudget = deadline;
  tick(0);
  tick(firstBudget);
  tick(firstBudget + 1);
  assert.match(nextLine('P'),/^preview\t0\t1\torigin\t<section /);
  assert.match(nextLine(),/^preview\t0\t2\truntime\t<section /);
  assert.equal(nextLine(),'preview-end');
  tick(firstBudget + 2); // Previewing must not reset this page's deadline.
  elapsed = 59;
  enter(1,nextLine('>'));
  assert.match(nextLine(),/^1\t\d+\torigin\t/);
  tick(60);
  enter(0,nextLine('<'));
  assert.match(nextLine(),/^0\t\d+\ttitle\t/);
  elapsed = 1188;
  enter(last,jump(last));
  assert.match(nextLine(),/\tclosing\t/);
  assert.equal(nextLine('P'),'preview-end');
  tick(1199);
  tick(1200);
  tick(1201);
  enter(0,jump(0));
  assert.match(nextLine(),/^0\t\d+\ttitle\t/);
  tick(1202);
});
