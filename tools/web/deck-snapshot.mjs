import fs from 'node:fs';
import {gzipSync} from 'node:zlib';
import {createHash} from 'node:crypto';
import {ExecutionSession} from '../../build/bank/tools.mjs';
import {exampleFiles} from '../m53/example-files.mjs';
import {formatMedia} from '../m45/media.mjs';

// Stop after import, before the example constructs the object. The audience
// watches the guest execute the constructor, setter, getter and print.
export async function prepareAccessor() {
  const image = fs.readFileSync('build/bank/runtime/image.json', 'utf8');
  const metadata = fs.readFileSync('build/bank/runtime/runtime.json', 'utf8');
  const source = fs.readFileSync('web/deck-examples/talk.pl');
  const media = formatMedia(exampleFiles(), {bytes:131072});
  const hash = createHash('sha256');
  for (const bytes of [image, metadata, media, source, fs.readFileSync(new URL(import.meta.url)), fs.readFileSync('build/bank/tools.mjs')]) hash.update(bytes);
  const target = 'build/web/deck-accessor.gz';
  const key = hash.digest('hex');
  const cache = 'build/web/deck-accessor.key';
  if (fs.existsSync(target) && fs.existsSync(cache) && fs.readFileSync(cache,'utf8') === key) return;
  const session = await ExecutionSession.create(JSON.parse(metadata), image,
    [{name:'talk.pl', bytes:source}], {storageBytes:media, maxTstates:1_000_000_000});
  const stopLine = source.toString().split('\n').findIndex(line => line.startsWith('my $talk')) + 1;
  function step(mode) {
    session.start(mode);
    while (session.status === 'running') session.advance();
    if (session.status !== 'paused') throw Error('Could not prepare talk.pl: ' + session.status);
  }
  step('compile');
  for (;;) {
    step('op');
    const {activeOp} = session.observe({activeOnly:true});
    if (activeOp?.unit === session.associations.find(a => a.inputIndex === 0)?.unitId && activeOp?.line === stopLine) break;
  }
  step('boundary');
  if (session.machine.stdout.length) throw Error('The example printed before the checkpoint');
  const payload = gzipSync(await session.save());
  fs.writeFileSync(target + '.tmp', payload);
  fs.renameSync(target + '.tmp', target);
  fs.writeFileSync(cache, key);
}
