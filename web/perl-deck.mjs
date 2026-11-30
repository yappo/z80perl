import checkpoint from '../build/web/projection-start.gz';
import {machineWorker} from './machine-worker.mjs';
import previews from '../build/web/deck-previews.json';
import controller from './projection.pl';
import {populateDiagrams} from './deck-diagrams.mjs';
import {mountProjectionCpu, mountProjectionMonitor} from './deck-monitor.mjs';
import {mountExamples} from './deck-examples.mjs';
import {mountStage} from './stage.mjs';
import {mountPresenter} from './deck-presenter.mjs';
import {livePreviews} from './deck-live-previews.mjs';

const byId = id => document.getElementById(id);
const screen = document.querySelector('.screen');
const back = byId('back');
const next = byId('next');
const pagePicker = byId('page-number');
let firstSlide = true;
let dismissPageTurnHint;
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
let lastPage = -1, revealPage = Infinity, revealed = false, halted = false, directInput = false;
let pendingHash, replaceHash;
let closingDraft = "die 'hello!'", closingResult = '';
let result;
let controllerTree, controllerFocus;
let closeConsole;
let storageBytes;
let paintFrame, pendingCpu, paced;
const clock = document.querySelector('footer .talk-clock');
const clocks = document.querySelectorAll('.talk-clock');
const budgets = document.querySelectorAll('.page-budget');
const clockArrow = byId('clock-arrow');

function layoutClock(doc) {
  const clockArrow = doc.getElementById('clock-arrow');
  const sample = doc.getElementById('inline-talk-time');
  if (!sample) {
    clockArrow.setAttribute('hidden','');
    return;
  }
  const origin = sample.getBoundingClientRect(), target = doc.querySelector('footer .talk-clock').getBoundingClientRect();
  clockArrow.toggleAttribute('hidden', !sample.textContent || origin.bottom < 0 || origin.bottom >= target.top);
  if (clockArrow.hasAttribute('hidden')) return;
  const inverse = clockArrow.getScreenCTM().inverse();
  const start = new DOMPoint(origin.left + origin.width / 2,origin.bottom + 3).matrixTransform(inverse);
  const end = new DOMPoint(target.left + target.width / 2,target.top - 3).matrixTransform(inverse);
  const mid = (start.y + end.y) / 2;
  doc.getElementById('clock-arrow-line').setAttribute('d', `M ${start.x} ${start.y} C ${start.x} ${mid}, ${end.x} ${mid}, ${end.x} ${end.y}`);
}
const positionClockArrow = () => layoutClock(document);
const editedPreviews = livePreviews(data => {
  if (!waiting && data.page === page) presenter.preview(page,data.index,() => renderPreview(data.name,data.html));
},() => presenter.previewFailed());
const presenter = mountPresenter({
  layoutClock,
  getPreparedPreview(index) {
    // After a live edit only the running controller knows the upcoming pages.
    if (source !== controller) return null;
    const name = previews.order[index];
    return renderPreview(name,previews.bodies[name]);
  },
  requestPreviews:() => editedPreviews.request(page,source,storageBytes),
  closePreviews:() => editedPreviews.close()
});

const clockLayout = new ResizeObserver(positionClockArrow);
clockLayout.observe(screen);
clockLayout.observe(clock);
window.addEventListener('scroll',positionClockArrow,{passive:true});
window.addEventListener('resize',positionClockArrow);

function redraw() {
  const program = revealed ? 'projection.pl' : '';
  const vm = examples.monitor() ?? {program,tree:controllerTree,focus:controllerFocus,
    state:halted ? 'HALT' : result?.waitingForKey ? '入力待ち' : result?.phase >= 3 ? '実行中' : '解析中'};
  displayMonitor(vm,halted ? program + ' · HALT' : program);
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

// Validate slide markup before moving it from the guest's stdout into the page.
function parseSlide(html, name) {
  const template = document.createElement('template');
  template.innerHTML = html;
  const root = template.content.firstElementChild;
  if (template.content.childElementCount !== 1 || root?.localName !== 'section' || root.dataset.scene !== name) {
    throw Error('スライドの HTML を読み込めませんでした。');
  }
  const tags = new Set('section h1 h2 p i b br span small code pre samp figure figcaption div strong table thead tbody tr th td dl dt dd'.split(' '));
  const attributes = new Set('class id scope data-scene data-source data-lines data-focus aria-label aria-live aria-hidden'.split(' '));
  for (const node of [root, ...root.querySelectorAll('*')]) {
    if (node.localName === 'a' && node.protocol === 'https:' && node.target === '_blank' &&
        node.getAttributeNames().every(attr => attr === 'href' || attr === 'target')) {
      node.rel = 'noopener noreferrer';
      continue;
    }
    if (!tags.has(node.localName) || [...node.attributes].some(attr => !attributes.has(attr.name))) {
      throw Error('スライドに使えない HTML が含まれています。');
    }
  }
  return root;
}

function renderPreview(name,html) {
  const slide = parseSlide(html,name);
  populateDiagrams(slide);
  examples.preview(slide);
  if (name === 'closing') mountClosing(slide,true);
  const sample = slide.querySelector('#inline-talk-time');
  if (sample) sample.textContent = clock.textContent;
  return slide;
}

function draw(line) {
  const fields = line.replace(/\r?\n$/, '').split('\t');
  if (![7,8].includes(fields.length)) throw Error('projection.pl の出力をスライドとして読み込めませんでした。');
  const [index, last, name, example, prepare, trace] = fields;
  const html = fields.at(-1);
  if (!/^\d+$/.test(index) || !/^\d+$/.test(last) || Number(index) > Number(last) || !/^[\w-]+$/.test(name)) {
    throw Error('スライドの番号か名前が正しくありません。');
  }
  page = Number(index);
  lastPage = Number(last);
  if (pagePicker.options.length !== lastPage + 1) {
    pagePicker.replaceChildren(...Array.from({length:lastPage + 1}, (_,i) => new Option((i+1)+' / '+(lastPage+1),String(i))));
  }
  pagePicker.value = String(page);
  directInput = fields.length === 8;
  if (name === 'source') revealPage = Math.min(revealPage,page);
  revealed = directInput ? fields[6] === '1' : page >= revealPage;
  if (html) cache.set(name,parseSlide(html,name));
  if (followPendingLink()) return;
  const slide = cache.get(name)?.cloneNode(true);
  if (!slide) throw Error('スライドの本文が届いていません。');
  screen.replaceChildren(slide);
  populateDiagrams(slide);
  if (name === 'source') {
    const listing = byId('running-source');
    if (listing) {
      listing.setAttribute('aria-label','projection.pl');
      listing.textContent = inputExcerpt();
    }
    const sample = byId('inline-talk-time');
    if (sample) sample.textContent = clock.textContent;
  }
  positionClockArrow();
  if (name === 'closing' && directInput) mountClosing(slide);
  examples.show(name,{example,prepare,trace:trace === 'tree' ? trace : trace ? trace.split(',') : null});
  setWaiting(false);
  presenter.showPage(page,lastPage);
  if (directInput) syncHash();
  redraw();
}

function syncHash() {
  const hash = '#' + (page + 1);
  if (location.hash !== hash) {
    if (replaceHash) history.replaceState(null,'',hash);
    else history.pushState(null,'',hash);
  }
  replaceHash = false;
}

// A newer history entry can arrive while the Z80 is still reading a page.
function followPendingLink() {
  if (!directInput || pendingHash == null) return false;
  const number = /^#\d+$/.test(pendingHash) ? Number(pendingHash.slice(1)) : 1;
  const target = number >= 1 && number <= lastPage + 1 ? number - 1 : 0;
  pendingHash = null;
  replaceHash = true;
  if (target === page) return false;
  setWaiting(true);
  worker.postMessage({type:'jump',page:target});
  return true;
}

function followLocation() {
  pendingHash = location.hash;
  if (halted) { start(); return; }
  if (!waiting && directInput && !followPendingLink()) syncHash();
}
window.addEventListener('hashchange',followLocation);

function offerPageTurnHint() {
  const hint = byId('page-turn-hint');
  let inView = false, timer;
  const observer = new IntersectionObserver(([entry]) => {
    inView = entry.intersectionRatio >= 0.5;
    showWhenVisible();
  },{threshold:0.5});
  function showWhenVisible() {
    if (dismissPageTurnHint !== dismiss || !inView || document.hidden || !hint.hidden) return;
    hint.hidden = false;
    timer = setTimeout(dismiss,6000);
  }
  function dismiss() {
    hint.hidden = true;
    clearTimeout(timer);
    observer.disconnect();
    document.removeEventListener('visibilitychange',showWhenVisible);
    dismissPageTurnHint = undefined;
  }
  dismissPageTurnHint = dismiss;
  document.addEventListener('visibilitychange',showWhenVisible);
  observer.observe(next);
}

window.addEventListener('pagehide',() => dismissPageTurnHint?.());
window.addEventListener('pageshow',({persisted}) => {
  if (!persisted) return;
  if (waiting) firstSlide = true;
  else if (!next.disabled) offerPageTurnHint();
});

function setWaiting(value) {
  if (value) presenter.cancelPreview();
  waiting = value;
  pagePicker.disabled = value || !directInput;
  back.disabled = value || page <= 0;
  next.disabled = value || page >= lastPage;
  if (value) dismissPageTurnHint?.();
  else if (firstSlide) {
    firstSlide = false;
    if (!next.disabled) offerPageTurnHint();
  }
  presenter.syncControls();
}

function mountClosing(slide, preview = false) {
  const host = slide.querySelector('#closing-demo');
  if (!host) return;
  const label = document.createElement('label');
  label.className = 'demo-editor';
  label.append('編集できる Perl コード');
  const input = document.createElement('textarea');
  input.rows = 1;
  input.spellcheck = false;
  input.autocapitalize = 'off';
  input.value = closingDraft;
  label.append(input);
  const button = document.createElement('button');
  button.type = 'button';
  button.textContent = '実行';
  host.querySelector('.closing-controls').replaceChildren(label,button);
  host.querySelector('#closing-output').textContent = closingResult;
  if (preview) return;
  input.oninput = () => { closingDraft = input.value; };
  button.onclick = () => {
    if (waiting || halted) return;
    if (new TextEncoder().encode(input.value).length > 65535) {
      byId('closing-output').textContent = '実行できるコードは 65,535 バイトまでです。';
      return;
    }
    setWaiting(true);
    input.readOnly = button.disabled = true;
    button.textContent = '実行中…';
    worker.postMessage({type:'closing',code:input.value});
  };
}

function inputExcerpt() {
  const excerpt = source.replace(/^[ \t]*# begin timer[ \t]*\r?\n[\s\S]*?^[ \t]*# end timer[ \t]*\r?\n/gm,'');
  const start = excerpt.indexOf('    my $key;');
  return start < 0 ? source : excerpt.slice(start).split('\n')
    .filter(line => line.trim() !== '# end key wait').slice(0,4).map(line => line.trimStart()).join('\n');
}

function fail(error) {
  worker?.terminate();
  setWaiting(true);
  byId('problem').textContent = String(error?.message ?? error);
  byId('problem').hidden = false;
}

async function start(hash = location.hash) {
  editedPreviews.close();
  worker?.terminate();
  cancelAnimationFrame(paintFrame);
  paintFrame = pendingCpu = null;
  cpuMonitor.live(null);
  const current = machineWorker('projection-worker.js');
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
        for (const display of budgets) {
          display.textContent = data.remaining == null ? '' : 'このページ　' + data.remaining + '秒';
          display.classList.toggle('overdue', Number(data.remaining) < 0);
        }
        const sample = byId('inline-talk-time');
        if (sample) sample.textContent = data.text;
      }
      if (data.type === 'cpu') queueCpu(data.cpu, data.paced);
      if (data.type === 'closing-output') byId('closing-output').textContent = data.text;
      if (data.type === 'halt' || data.type === 'closing-result') {
        halted = data.type === 'halt';
        closingResult = data.text;
        if (halted) {
          cancelAnimationFrame(paintFrame);
          paintFrame = pendingCpu = null;
          cpuMonitor.live(data.cpu);
          closingResult += (closingResult && !closingResult.endsWith('\n') ? '\n' : '') + 'Z80 HALT（終了コード ' + data.exitCode + '）';
        }
        setWaiting(halted);
        const controls = byId('closing-demo');
        controls.querySelector('textarea').readOnly = halted;
        const button = controls.querySelector('button');
        button.disabled = halted;
        button.textContent = halted ? '実行終了' : '実行';
        byId('closing-output').textContent = closingResult;
        redraw();
        if (pendingHash != null) followLocation();
      }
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
  page = -1;
  pendingHash = hash;
  replaceHash = true;
  lastPage = -1;
  presenter.showPage(-1,-1);
  setWaiting(true);
  pagePicker.replaceChildren();
  for (const display of clocks) display.textContent = '';
  for (const display of budgets) display.textContent = '';
  clockArrow.setAttribute('hidden','');
  revealed = halted = false;
  revealPage = Infinity;
  directInput = false;
  closingDraft = "die 'hello!'";
  closingResult = '';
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
  setWaiting(true);
  worker.postMessage({type:'key',key});
}

back.onclick = () => press('<');
next.onclick = () => press('>');
pagePicker.onchange = () => {
  const target = Number(pagePicker.value);
  if (waiting || target === page) return;
  setWaiting(true);
  worker.postMessage({type:'jump',page:target});
};
const projection = document.querySelector('.live-deck');
const sizeButtons = byId('monitor-size').querySelectorAll('button');
for (const button of sizeButtons) {
  button.onclick = () => {
    projection.dataset.monitorSize = button.dataset.size;
    for (const option of sizeButtons) option.setAttribute('aria-pressed', String(option === button));
  };
}
document.addEventListener('keydown', event => {
  if (event.key === 'Escape') dismissPageTurnHint?.();
  if (editor.open || consoleDialog.open || event.target.closest('textarea, input, select') || event.repeat || event.isComposing ||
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
  if (editor.returnValue === 'run') { source = byId('source').value; start(''); }
});
byId('open-demo').onclick = () => {
  closeConsole = mountStage(consoleRoot,{onReturn:() => consoleDialog.close()});
  consoleDialog.showModal();
};
consoleDialog.addEventListener('close', () => { closeConsole?.(); consoleRoot.replaceChildren(); });
start();
