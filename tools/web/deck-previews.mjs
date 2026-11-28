import fs from 'node:fs';
import {gunzipSync} from 'node:zlib';

// Use the same guest output as the projector, including pages that the
// controller constructs itself. Advance a private copy of the checkpoint.
export async function preparePreviews() {
  const checkpoint = 'build/web/projection-start';
  const key = fs.readFileSync(checkpoint + '.key','utf8');
  const target = 'build/web/deck-previews.json';
  if (fs.existsSync(target) && JSON.parse(fs.readFileSync(target,'utf8')).checkpoint === key) return;
  const {ExecutionSession} = await import('../../build/bank/tools.mjs');
  const runtime = JSON.parse(fs.readFileSync('build/bank/runtime/runtime.json','utf8'));
  const image = fs.readFileSync('build/bank/runtime/image.json','utf8');
  const saved = gunzipSync(fs.readFileSync(checkpoint + '.gz')).toString();
  const session = await ExecutionSession.restore(runtime,image,saved);
  session.stdin.closed = false;
  function line() {
    session.machine.stdout.length = 0;
    session.start('stdout-line');
    while (session.status === 'running') session.advance();
    if (session.status !== 'paused') throw Error('Preparing slide previews: ' + session.status);
    return Buffer.from(session.machine.stdout).toString().trimEnd();
  }
  const order = [], bodies = Object.create(null);
  for (;;) {
    if (!line().startsWith('page-clock\t')) throw Error('Expected the next projection page');
    // The HTML field is empty when the controller visits the same scene again.
    const fields = line().split('\t');
    const [index,last,name] = fields;
    if (Number(index) !== order.length || !/^\d+$/.test(last) || !name) throw Error('Invalid projection order');
    if (fields[7]) bodies[name] = fields[7];
    if (!bodies[name]) throw Error('Missing preview for ' + name);
    order.push(name);
    if (Number(index) === Number(last)) break;
    session.stdin.bytes = Uint8Array.of(62); // '>' advances the projection.
    session.stdin.position = 0;
  }
  const tmp = target + '.' + process.pid + '.tmp';
  fs.writeFileSync(tmp,JSON.stringify({checkpoint:key,order,bodies}));
  fs.renameSync(tmp,target);
}
