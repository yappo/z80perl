import {mountStage} from './stage.mjs';
import {mountMonitor} from './deck-monitor.mjs';
import markup from './deck.html';
import css from './deck.css';
import initialSource from './deck.pl';
import {mountExamples} from './deck-examples.mjs';
import {populateDiagrams} from './deck-diagrams.mjs';

document.title = 'Yet Another Perl Computer · YAPC::Tokyo 2026';
const sheet = new CSSStyleSheet();
sheet.replaceSync(css);
document.adoptedStyleSheets = [sheet];
document.querySelector('link[rel="stylesheet"]').disabled = true;
document.body.innerHTML = markup;

const element = id => document.getElementById(id);
const examples = mountExamples(queueMonitor);
populateDiagrams(document);
const scenes = new Map(Array.from(document.querySelectorAll('[data-scene]'), node => [node.dataset.scene, node]));
// The classic player executes deck.pl, while the default player executes projection.pl.
const closing = scenes.get('closing');
closing.querySelector('figcaption').textContent = 'スライドの順番を指定する deck.pl の一行';
closing.querySelector('#closing-source').setAttribute('aria-label', 'deck.pl');
closing.querySelector('.remark').textContent = 'Z80 上の deck.pl が出力したスライド名を使って、ブラウザが本文を表示します。';
element('scene-names').textContent = [...scenes.keys()].join(' ');
const dialog = element('editor');
const demo = element('live-demo');
const demoRoot = element('demo-host').attachShadow({mode:'open'});
let closeStage;
element('open-demo').addEventListener('click', () => {
  closeStage = mountStage(demoRoot, {onReturn:() => demo.close()});
  demo.showModal();
  const main = demoRoot.querySelector('main');
  main.tabIndex = -1;
  main.focus();
});
demo.addEventListener('close', () => {
  closeStage?.();
  demoRoot.replaceChildren();
});
const worker = new Worker('./worker.js', {type: 'module'});
const next = element('next');
let job = 0;
let source = initialSource;
let state = 'loading';
// Indices refer to occurrences: deck.pl may emit the same scene more than once.
const frames = [];
const pages = [];
let cursor = -1;
let revealPage = Infinity;
let waitingFor = null;
let inFlight = false;

const displayMonitor = mountMonitor();
let latest = null;
let followLive = true;
let paintRequest = 0;
function paintMonitor() {
  paintRequest = 0;
  // While speaking, leave the audience at the projected page's own stop.
  const example = examples.monitor();
  const page = frames[cursor]?.page ?? -1;
  const program = example?.program ?? (page >= revealPage ? 'deck.pl' : '');
  const result = example ? example.result : followLive && (waitingFor !== null || cursor < 0) ? latest : frames[cursor]?.result;
  displayMonitor(program, result);
}

function queueMonitor() {
  if (!paintRequest) paintRequest = requestAnimationFrame(paintMonitor);
}

function showState(value) {
  state = value;
  next.textContent = value === 'ended' ? '↻' : '→';
  next.setAttribute('aria-label', value === 'ended' ? '最初から再演' : '次のページ');
  element('back').disabled = previousFrame() < 0;
  element('step').disabled = value !== 'paused';
  next.disabled = value !== 'paused' && value !== 'ended';
  element('apply').disabled = value === 'loading' || value === 'unavailable';
}

function restart() {
  frames.length = 0;
  pages.length = 0;
  cursor = -1;
  revealPage = Infinity;
  waitingFor = 'page';
  inFlight = true;
  examples.reset();
  element('running-source').textContent = source === initialSource
    ? [source.split('\n\n')[0], source.split('\n').find(line => /^pages\(.*\bsource\b/.test(line))].join('\n\n')
    : source;
  element('closing-source').textContent = source.trimEnd().split('\n').at(-1);
  element('problem').hidden = true;
  latest = null;
  followLive = true;
  queueMonitor();
  for (const scene of scenes.values()) scene.hidden = true;
  element('waiting').hidden = false;
  element('waiting').firstElementChild.textContent = '読み込み中';
  showState('running');
  worker.postMessage({type: 'new', deck: true, job: ++job, mode: 'stdout-line',
    sources: [{name: 'deck.pl', bytes: new TextEncoder().encode(source)}]});
}

function fail(message, fatal = false) {
  element('waiting').firstElementChild.textContent = '上映を停止しました';
  element('problem').textContent = message;
  element('problem').hidden = false;
  showState(fatal ? 'unavailable' : 'error');
}

function previousFrame() {
  const page = frames[cursor]?.page;
  if (page == null || page < 0) return -1;
  if (frames[cursor].result?.status === 'normal' && !frames[cursor].error) return pages[page - 1] ?? pages[page];
  return pages[page] < cursor ? pages[page] : pages[page - 1] ?? -1;
}

function project(index) {
  cursor = index;
  waitingFor = null;
  const {page, error, terminal} = frames[index];
  element('problem').hidden = true;
  if (page >= 0) {
    const name = frames[pages[page]].name;
    element('waiting').hidden = true;
    for (const [id, scene] of scenes) scene.hidden = id !== name;
    if (name === 'source') element('deck-output').textContent = frames[pages[page]].result.line.trimEnd();
    examples.show(name);
  }
  queueMonitor();
  if (error) { fail(error, frames[index].fatal); return; }
  if (terminal) { showState('ended'); return; }
  showState('paused');
}

function update() {
  const page = frames[cursor]?.page ?? -1;
  const last = frames.at(-1);
  if (waitingFor) {
    const target = waitingFor === 'step' ? cursor + 1 : pages[page + 1] ?? (last?.terminal ? frames.length - 1 : -1);
    if (target > cursor && target < frames.length) project(target);
  }
  // Prepare at most one unseen page and only a bounded number of OP stops
  // while the speaker is idle. Explicit input can request the rest.
  if (inFlight || !last || last.terminal || pages.length > (frames[cursor]?.page ?? -1) + 1) return;
  if (!waitingFor && frames.length - 1 - cursor >= 64) return;
  inFlight = true;
  worker.postMessage({type:'resume', job, mode:'op-or-stdout'});
}

function back() {
  const target = previousFrame();
  if (target < 0) return;
  followLive = false;
  project(target);
  update();
}

function advance(target = 'page') {
  if (state === 'ended') { restart(); return; }
  if (state !== 'paused') return;
  const nextPage = (frames[cursor]?.page ?? -1) + 1;
  followLive = target === 'page' && nextPage >= pages.length - 1;
  waitingFor = target;
  update();
  if (waitingFor) showState('running');
}

worker.onmessage = ({data}) => {
  if (data.type === 'ready') { restart(); return; }
  if (data.job !== job) return;
  if (data.type === 'error') { recordFailure(data.message, state === 'loading'); return; }
  if (data.type !== 'snapshot') return;
  const result = data.result;
  latest = result;
  if (followLive) queueMonitor();
  if (result.status === 'running') return;
  inFlight = false;
  const frame = {result, page:pages.length - 1, terminal:result.status !== 'paused'};
  if (result.pauseReason === 'stdout-line') {
    frame.name = result.line.replace(/\r?\n$/, '');
    if (scenes.has(frame.name)) {
      frame.page = pages.length;
      if (frame.name === 'source') revealPage = Math.min(revealPage, frame.page);
      pages.push(frames.length);
    } else {
      frame.error = 'この名前のスライドはありません。' + JSON.stringify(frame.name);
      frame.terminal = true;
    }
  } else if (frame.terminal && (result.status !== 'normal' || result.line || !pages.length)) {
    frame.error = result.stderr || result.fault || (result.line ? '最後のスライド名の後に改行が必要です。'
      : result.status === 'normal' ? 'スライド名が出力されませんでした。' : result.status);
  }
  frames.push(frame);
  update();
};
function recordFailure(error, fatal) {
  inFlight = false;
  queueMonitor();
  if (!frames.length) { fail(error, fatal); return; }
  frames.push({page:pages.length - 1, terminal:true, error, fatal});
  update();
}
worker.onerror = event => recordFailure(event.message, true);
element('back').addEventListener('click', back);
next.addEventListener('click', () => advance());
element('step').addEventListener('click', () => advance('step'));
element('edit').addEventListener('click', () => {
  element('source').value = source;
  dialog.returnValue = 'cancel';
  dialog.showModal();
});
dialog.addEventListener('close', () => {
  if (dialog.returnValue === 'run') {
    source = element('source').value;
    restart();
  }
});
document.addEventListener('keydown', event => {
  if (dialog.open || demo.open || event.repeat || event.isComposing || event.metaKey || event.ctrlKey || event.altKey || event.shiftKey) return;
  if (event.key.toLowerCase() === 'n' && state === 'paused') {
    event.preventDefault();
    advance('step');
    return;
  }
  if (event.key === 'ArrowLeft' || event.key === 'PageUp') {
    event.preventDefault();
    back();
    return;
  }
  if (!['ArrowRight', 'PageDown', ' '].includes(event.key)) return;
  if (event.key === ' ' && event.target.closest('button, a, summary')) return;
  event.preventDefault();
  if (state === 'paused') advance();
});
showState('loading');
worker.postMessage({type: 'init', deck: true});
