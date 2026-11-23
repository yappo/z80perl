import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {gzipSync} from 'node:zlib';
import {formatMedia} from '../m45/media.mjs';

// Keep each transmitted page on a single line. Line breaks inside code are
// part of the slide, so preserve them as HTML character references.
function oneLine(html) {
  return html.trim().split(/(<pre\b[^>]*>[\s\S]*?<\/pre>)/g).map(part =>
    part.startsWith('<pre') ? part.replaceAll('\n', '&#10;') : part.replace(/\n[ \t]*/g, ' ')
  ).join('');
}

function runTo(session, mode, expectedStatus) {
  session.start(mode);
  while (session.status === 'running') session.advance();
  if (session.status !== expectedStatus) throw Error('Deck build: ' + session.status + ' ' + Buffer.from(session.machine.stderr).toString());
}

export async function prepareProjection() {
  const {ExecutionSession} = await import('../../build/bank/tools.mjs');
  const document = fs.readFileSync('web/deck.html','utf8');
  const orderSource = fs.readFileSync('web/deck.pl');
  const source = fs.readFileSync('web/projection.pl');
  const image = fs.readFileSync('build/bank/runtime/image.json','utf8');
  const metadata = fs.readFileSync('build/bank/runtime/runtime.json','utf8');
  const digest = createHash('sha256');
  for (const value of [document,orderSource,source,image,metadata,fs.readFileSync('build/bank/tools.mjs'),fs.readFileSync(new URL(import.meta.url))]) digest.update(value);
  const hash = digest.digest('hex');
  const base = 'build/web/projection-start';
  if (fs.existsSync(base+'.gz') && fs.existsSync(base+'.key') && fs.readFileSync(base+'.key','utf8') === hash) return;

  const pages = new Map();
  const slidePattern = /<section class="(slide(?: [^"]*)?)" data-scene="([\w-]+)" hidden>([\s\S]*?)<\/section>/g;
  for (const [,classes,name,content] of document.matchAll(slidePattern)) {
    if (pages.has(name)) throw Error('Duplicate slide: '+name);
    pages.set(name,oneLine(`<section class="${classes}" data-scene="${name}">${content}</section>`));
  }

  const runtime = JSON.parse(metadata);
  const orderRun = await ExecutionSession.create(runtime,image,[{name:'deck.pl',bytes:orderSource}]);
  runTo(orderRun,'run','normal');
  const order = Buffer.from(orderRun.machine.stdout).toString().trimEnd().split('\n');
  if (order.some(name => !pages.has(name))) throw Error('Unknown slide in deck.pl output');
  const files = Array.from(pages,([name,html]) => ({name:name+'.html',bytes:Buffer.from(html)}));
  files.push({name:'slides.txt',bytes:Buffer.from(order.join(' ')+'\n')});

  // Warm the Perl process with its slide text. Each key still runs the controller;
  // the browser only receives a slide's HTML when that slide is first requested.
  const session = await ExecutionSession.create(runtime,image,[{name:'projection.pl',bytes:source}],
    {storageBytes:formatMedia(files,{bytes:131072}),storageReadOnly:true,stdinBytes:Uint8Array.of(42),maxTstates:Number.MAX_SAFE_INTEGER});
  runTo(session,'stdout-line','paused');
  runTo(session,'boundary','paused');
  if (Buffer.from(session.machine.stdout).toString() !== 'ready\n') throw Error('Could not prepare projection.pl');
  fs.writeFileSync(base+'.gz.tmp',gzipSync(await session.save()));
  fs.renameSync(base+'.gz.tmp',base+'.gz');
  fs.writeFileSync(base+'.key',hash);
}
