import checkpoint from '../build/web/projection-start.gz';
import controller from './projection.pl';
import {populateDiagrams} from './deck-diagrams.mjs';
import {mountProjectionCpu, mountProjectionMonitor} from './deck-monitor.mjs';
import {mountExamples} from './deck-examples.mjs';
import {mountStage} from './stage.mjs';

const byId = id => document.getElementById(id);
const screen = document.querySelector('.screen');
const back = byId('back');
const next = byId('next');
const editor = byId('editor');
const consoleDialog = byId('live-demo');
const consoleRoot = byId('demo-host').attachShadow({mode:'open'});
const displayMonitor = mountProjectionMonitor();
const cpuMonitor = mountProjectionCpu(() => worker?.postMessage({type:'cpu-history'}));
const examples = mountExamples(redraw);
const cache = new Map();
let source = controller;
let worker;
let waiting = true;
let page = -1;
let reveal = Infinity;
let result;
let controllerTree, controllerFocus;
let closeConsole;
let storageBytes;
let paintFrame, pendingCpu, paced;
const clock = document.querySelector('footer .talk-clock');
const clocks = document.querySelectorAll('.talk-clock');
const clockArrow = byId('clock-arrow');

function positionClockArrow() {
  const sample = byId('inline-talk-time');
  if (!sample) {
    clockArrow.setAttribute('hidden','');
    return;
  }
  const origin = sample.getBoundingClientRect(), target = clock.getBoundingClientRect();
  const x = origin.left + origin.width / 2, y = origin.bottom + 3;
  const endX = target.left + target.width / 2, endY = target.top - 3;
  const midY = (y + endY) / 2;
  clockArrow.toggleAttribute('hidden', !sample.textContent || y < 0 || y >= endY);
  byId('clock-arrow-line').setAttribute('d', `M ${x} ${y} C ${x} ${midY}, ${endX} ${midY}, ${endX} ${endY}`);
}

const clockLayout = new ResizeObserver(positionClockArrow);
clockLayout.observe(screen);
clockLayout.observe(clock);
window.addEventListener('scroll',positionClockArrow,{passive:true});
window.addEventListener('resize',positionClockArrow);

function redraw() {
  const program = page >= reveal ? 'projection.pl' : '';
  const vm = examples.monitor() ?? {program,tree:controllerTree,focus:controllerFocus,
    state:result?.waitingForKey ? '入力待ち' : result?.phase >= 3 ? '実行中' : '解析中'};
  displayMonitor(vm,program);
}

function queueCpu(cpu, nextPaced) {
  cpu.changes |= pendingCpu?.changes ?? 0;
  pendingCpu = cpu;
  paced = nextPaced;
  if (paintFrame != null) return;
  paintFrame = requestAnimationFrame(() => {
    paintFrame = null;
    cpuMonitor.live(pendingCpu);
    pendingCpu = null;
    if (paced && !document.hidden) worker.postMessage({type:'cpu-frame'});
  });
}

document.addEventListener('visibilitychange', () => {
  worker?.postMessage({type:'frame-clock',visible:!document.hidden});
});

// Only inert slide markup can cross from the guest's stdout into the page.
function parseSlide(html, name) {
  const template = document.createElement('template');
  template.innerHTML = html;
  const root = template.content.firstElementChild;
  if (template.content.childElementCount !== 1 || root?.localName !== 'section' || root.dataset.scene !== name) {
    throw Error('スライドの HTML を読み込めませんでした。');
  }
  const tags = new Set('section h1 p i b br span small code pre samp figure figcaption div strong table thead tbody tr th td'.split(' '));
  const attributes = new Set('class id scope data-scene data-source data-lines data-focus aria-label aria-live aria-hidden'.split(' '));
  for (const node of [root, ...root.querySelectorAll('*')]) {
    if (!tags.has(node.localName) || [...node.attributes].some(attr => !attributes.has(attr.name))) {
      throw Error('スライドに使えない HTML が含まれています。');
    }
  }
  return root;
}

function draw(line) {
  const fields = line.replace(/\r?\n$/, '').split('\t');
  if (fields.length !== 7) throw Error('projection.pl の出力をスライドとして読み込めませんでした。');
  const [index, last, name, example, prepare, trace, html] = fields;
  if (!/^\d+$/.test(index) || !/^\d+$/.test(last) || Number(index) > Number(last) || !/^[\w-]+$/.test(name)) {
    throw Error('スライドの番号か名前が正しくありません。');
  }
  page = Number(index);
  byId('page-number').textContent = (page + 1) + ' / ' + (Number(last) + 1);
  if (html) cache.set(name,parseSlide(html,name));
  const slide = cache.get(name)?.cloneNode(true);
  if (!slide) throw Error('スライドの本文が届いていません。');
  screen.replaceChildren(slide);
  populateDiagrams(slide);
  if (name === 'source') {
    reveal = Math.min(reveal,page);
    const listing = byId('running-source');
    if (listing) {
      listing.setAttribute('aria-label','projection.pl');
      listing.textContent = inputExcerpt();
    }
    const sample = byId('inline-talk-time');
    if (sample) sample.textContent = clock.textContent;
  }
  positionClockArrow();
  const closing = byId('closing-source');
  if (closing) {
    closing.setAttribute('aria-label','projection.pl');
    closing.textContent = source.split('\n').find(line => line.trimStart().startsWith('print $view['))?.trim() ?? inputExcerpt();
  }
  examples.show(name,{example,prepare,trace:trace === 'tree' ? trace : trace ? trace.split(',') : null});
  back.disabled = page === 0;
  next.disabled = page === Number(last);
  waiting = false;
  redraw();
}

function inputExcerpt() {
  const excerpt = source.replace(/^[ \t]*# begin timer[ \t]*\r?\n[\s\S]*?^[ \t]*# end timer[ \t]*\r?\n/gm,'');
  const start = excerpt.indexOf('    my $key;');
  return start < 0 ? source : excerpt.slice(start).split('\n')
    .filter(line => line.trim() !== '# end key wait').slice(0,4).map(line => line.trimStart()).join('\n');
}

function fail(error) {
  worker?.terminate();
  waiting = true;
  back.disabled = next.disabled = true;
  byId('problem').textContent = String(error?.message ?? error);
  byId('problem').hidden = false;
}

async function start() {
  worker?.terminate();
  cancelAnimationFrame(paintFrame);
  paintFrame = pendingCpu = null;
  cpuMonitor.live(null);
  const current = new Worker('./projection-worker.js',{type:'module'});
  worker = current;
  current.onerror = event => { if (worker === current) fail(event.message); };
  current.onmessage = ({data}) => {
    if (worker !== current) return;
    try {
      if (data.type === 'error') throw Error(data.message);
      if (data.type === 'media') { storageBytes = data.storageBytes; byId('edit').disabled = false; }
      if (data.type === 'slide') draw(data.line);
      if (data.type === 'clock') {
        for (const display of clocks) display.textContent = data.text;
        const sample = byId('inline-talk-time');
        if (sample) sample.textContent = data.text;
      }
      if (data.type === 'cpu') queueCpu(data.cpu, data.paced);
      if (data.type === 'cpu-history') cpuMonitor.history(data.history);
      if (data.type === 'snapshot') {
        result = data.result;
        if (result.tree) {
          controllerTree = result.tree;
          if (controllerTree.latest) controllerFocus = controllerTree.latest;
        }
        if (!result.waitingForKey && result.activeOp?.unit === controllerTree?.id) controllerFocus = result.activeOp?.id;
        redraw();
      }
    } catch (error) { fail(error); }
  };
  waiting = true;
  page = -1;
  byId('page-number').textContent = '';
  for (const display of clocks) display.textContent = '';
  clockArrow.setAttribute('hidden','');
  reveal = Infinity;
  result = null;
  controllerTree = controllerFocus = null;
  cache.clear();
  examples.reset();
  redraw();
  back.disabled = next.disabled = true;
  byId('problem').hidden = true;
  const message = document.createElement('h1');
  message.textContent = '読み込み中';
  screen.replaceChildren(message);
  try {
    if (source === controller) {
      const stream = new Blob([checkpoint]).stream().pipeThrough(new DecompressionStream('gzip'));
      const saved = await new Response(stream).text();
      if (worker === current) current.postMessage({type:'start',saved,frameClock:!document.hidden,withClock:true});
    } else {
      if (!storageBytes) throw Error('原稿を読み込んでいます。');
      current.postMessage({type:'start',storageBytes,source:new TextEncoder().encode(source),frameClock:!document.hidden,withClock:true});
    }
  } catch (error) { if (worker === current) fail(error); }
}

function press(key) {
  if (waiting || (key === '<' ? back.disabled : next.disabled)) return;
  waiting = true;
  back.disabled = next.disabled = true;
  worker.postMessage({type:'key',key});
}

back.onclick = () => press('<');
next.onclick = () => press('>');
const projection = document.querySelector('.live-deck');
const sizeButtons = byId('monitor-size').querySelectorAll('button');
for (const button of sizeButtons) {
  button.onclick = () => {
    projection.dataset.monitorSize = button.dataset.size;
    for (const option of sizeButtons) option.setAttribute('aria-pressed', String(option === button));
  };
}
document.addEventListener('keydown', event => {
  if (editor.open || consoleDialog.open || event.target.id === 'cpu-cursor' || event.repeat || event.isComposing ||
      event.metaKey || event.ctrlKey || event.altKey || event.shiftKey) return;
  if (event.key === ' ' && event.target.closest('button, a, summary')) return;
  if (['ArrowRight','PageDown',' ','ArrowLeft','PageUp'].includes(event.key)) {
    event.preventDefault();
    press(['ArrowLeft','PageUp'].includes(event.key) ? '<' : '>');
  }
});

byId('edit').onclick = () => {
  byId('source').value = source;
  editor.returnValue = 'cancel';
  editor.showModal();
};
editor.addEventListener('close', () => {
  if (editor.returnValue === 'run') { source = byId('source').value; start(); }
});
byId('open-demo').onclick = () => {
  closeConsole = mountStage(consoleRoot,{onReturn:() => consoleDialog.close()});
  consoleDialog.showModal();
};
consoleDialog.addEventListener('close', () => { closeConsole?.(); consoleRoot.replaceChildren(); });
start();
