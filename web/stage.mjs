import {opTreeRows} from './op-tree.mjs';
import {explainOp} from './op-guide.mjs';
import {opName} from './op-name.mjs';
import {bindEmbedCopy, consoleFrame} from './embed-copy.mjs';

import markup from './stage.html';
import css from './stage.css';

const samples = {
  print: 'print "hello, YAPC!\\n";',
  add: 'my $n = 2;\nprint $n + 3;',
  begin: 'print "RUN\\n";\nBEGIN { print "BEGIN\\n" }',
  die: "die 'hello'",
};
export function mountStage(root, {sample, onReturn} = {}) {
  const sheet = new CSSStyleSheet();
  sheet.replaceSync(css);
  root.adoptedStyleSheets = [sheet];
  const host = root === document ? document.body : root;
  host.innerHTML = markup;

  const phases = ['入力を準備中', 'Perl を解析中', '解析完了', 'OP を実行中', '本文の実行完了'];
  const endings = {normal: '実行終了', abnormal: '異常終了', 'machine-fault': '機械エラー', fault: '機械エラー', timeout: '実行上限に到達', stopped: '停止'};
  const element = id => root.getElementById(id);
  bindEmbedCopy(element('copy-embed'), () => consoleFrame(element('sample').value));
  const worker = new Worker(new URL('./worker.js', import.meta.url), {type: 'module'});
  const source = element('source');
  const advance = element('advance');
  const step = element('step');
  const reset = element('reset');
  let ready = false;
  let result = null;
  let job = 0;
  let pending = false;
  let compiledOrder = [];
  let compiledTree = null;
  let shownTree = null;
  let selectedOp = null;
  let inspectionTicket = 0;

  const opList = element('op-list');
  const opValues = element('op-values');

  function displayValues(detail) {
    opValues.replaceChildren();
    if (!detail) {
      opValues.textContent = 'この時点の値は読み取れません。';
      return;
    }
    function row(label, value) {
      const p = document.createElement('p');
      const strong = document.createElement('strong');
      strong.textContent = value;
      p.append(label ? label + '　' : '', strong);
      opValues.append(p);
    }
    for (const [label, value] of detail.fields) row(label, value);
    if (detail.inputs.length || detail.expressions.length) {
      const title = document.createElement('h4');
      title.textContent = detail.inputs.length ? '実行直前の値' : 'この OP に含まれる式';
      opValues.append(title);
      if (detail.inputs.length) {
        for (const [label, value] of detail.inputs) row(label, value);
      } else {
        for (const expression of detail.expressions) row('', expression);
      }
    }
  }

  function selectOp(op, follow = false) {
    selectedOp = op;
    renderOrder();
    for (const button of opList.children) {
      const selected = Number(button.dataset.id) === op.id;
      button.setAttribute('aria-pressed', String(selected));
      if (selected && follow) {
        const top = button.getBoundingClientRect().top - opList.getBoundingClientRect().top;
        if (top < 0) opList.scrollTop += top;
        else if (top + button.offsetHeight > opList.clientHeight)
          opList.scrollTop += top + button.offsetHeight - opList.clientHeight;
      }
    }
    const name = opName(op);
    element('op-name').textContent = name;
    element('op-location').textContent = '#' + op.id + (op.line ? ' · ' + op.line + ' 行目' : '');
    element('op-explanation').textContent = explainOp(name, op.flags);
    element('op-name').parentElement.scrollTop = 0;
    opValues.replaceChildren();
    const ticket = ++inspectionTicket;
    if (shownTree === result && result.status === 'paused' && !pending) {
      worker.postMessage({type: 'inspect-op', job, ticket, op, tstates: result.tstates});
    }
  }

  function showTree(snapshot, preferred, origin) {
    const scrollTop = shownTree?.selectedUnit?.id === snapshot?.selectedUnit?.id ? opList.scrollTop : 0;
    shownTree = snapshot;
    selectedOp = null;
    inspectionTicket++;
    opList.replaceChildren();
    opValues.replaceChildren();
    const hasOps = !!snapshot?.ops.length;
    element('guide-body').hidden = !hasOps;
    element('tree-empty').hidden = hasOps;
    element('tree-origin').textContent = hasOps ? origin : '';
    if (!hasOps) return;
    const active = snapshot === result && result.pauseReason === 'op' ? result.activeOp : null;
    for (const {o, depth} of opTreeRows(snapshot.ops, snapshot.selectedUnit?.root)) {
      const button = document.createElement('button');
      button.dataset.id = o.id;
      button.dataset.label = '#' + o.id;
      button.style.setProperty('--depth', Math.min(depth, 5));
      button.textContent = opName(o);
      button.setAttribute('aria-label', opName(o) + ' #' + o.id);
      if (o.id === active?.id && o.unit === active.unit) button.setAttribute('aria-current', 'step');
      button.addEventListener('click', () => selectOp(o));
      opList.append(button);
    }
    opList.scrollTop = scrollTop;
    const chosen = snapshot.ops.find(o => o.id === preferred?.id && o.unit === preferred.unit)
      ?? snapshot.ops.find(o => o.id === snapshot.selectedUnit?.entry) ?? snapshot.ops[0];
    selectOp(chosen, true);
  }

  function executionOrder(observation) {
    const ops = new Map(observation.ops.map(op => [op.id, op]));
    const seen = new Set();
    const order = [];
    let id = observation.selectedUnit?.entry;
    while (ops.has(id) && !seen.has(id)) {
      seen.add(id);
      const op = ops.get(id);
      order.push(op);
      id = op.next;
    }
    return order;
  }

  function renderOrder() {
    const host = element('ops');
    if (!compiledOrder.length) {
      host.textContent = '解析後に OP の実行順を表示';
      return;
    }
    const index = compiledOrder.findIndex(op => op.unit === selectedOp?.unit && op.id === selectedOp.id);
    const start = Math.max(0, Math.min(index - 2, compiledOrder.length - 5));
    const visible = compiledOrder.slice(start, start + 5);
    host.replaceChildren('解析時の OP　' + (start ? '… → ' : ''));
    for (const [i, op] of visible.entries()) {
      if (i) host.append(' → ');
      if (i + start === index) {
        const emphasis = document.createElement('strong');
        emphasis.textContent = opName(op);
        host.append(emphasis);
      } else {
        host.append(opName(op));
      }
    }
    if (visible.at(-1).next) host.append(' → …');
  }

  function render() {
    const running = pending || result?.status === 'running';
    const paused = result?.status === 'paused';
    const done = result && !running && !paused;
    const name = opName(result?.activeOp);
    const label = paused && result.pauseReason === 'op'
      ? name + ' を開始'
      : endings[result?.status] ?? phases[result?.phase] ?? (ready ? '解析待ち' : '準備中');
    element('status').textContent = pending ? (result ? '実行を再開中' : 'Z80 を起動中') : label;
    const op = result?.phase === 1 || result?.phase === 2 ? result.latestCompiledOp : result?.activeOp;
    const vm = op ? (result.phase <= 2 ? '生成 OP ' : '実行 OP ') + opName(op) + ' #' + op.id
      + (op.line ? ' · ' + op.line + ' 行目' : '') : '';
    const cpu = result?.registers;
    const word = n => n.toString(16).toUpperCase().padStart(4,'0');
    element('live-op').textContent = cpu ? [vm, 'SP ' + word(cpu.sp), 'HL ' + word((cpu.h << 8) | cpu.l)].filter(Boolean).join(' ／ ') : '';
    renderOrder();
    element('cycles').textContent = (result?.tstates ?? 0).toLocaleString('ja-JP');
    element('pc').textContent = result ? '0x' + result.registers.pc.toString(16).toUpperCase().padStart(4, '0') : '—';
    element('exit').textContent = result?.exitCode == null ? '' : '終了通知 ' + result.exitCode;
    element('stdout').textContent = result?.stdout ?? '';
    element('stderr').textContent = result?.stderr ?? '';
    element('out-stream').hidden = !result?.stdout;
    element('err-stream').hidden = !result?.stderr;
    element('empty').hidden = !!(result?.stdout || result?.stderr);
    element('sample').disabled = running || paused;
    source.readOnly = running || paused;
    advance.firstChild.textContent = paused ? '最後まで実行 ' : done ? 'もう一度解析 ' : '解析まで進む ';
    advance.disabled = !ready || running;
    step.disabled = !ready || !paused || pending;
    reset.disabled = !ready || (!result && !pending);
  }

  function clearRun() {
    if (pending || result?.status === 'running' || result?.status === 'paused') {
      worker.postMessage({type: 'stop', job});
    }
    job++;
    result = null;
    compiledOrder = [];
    compiledTree = null;
    showTree(null);
    pending = false;
    element('error').hidden = true;
    render();
  }

  function execute(mode) {
    const resume = result?.status === 'paused';
    if (!resume) clearRun();
    pending = true;
    inspectionTicket++;
    opValues.replaceChildren();
    render();
    if (resume) {
      worker.postMessage({type: 'resume', job, mode});
    } else {
      const bytes = new TextEncoder().encode(source.value);
      worker.postMessage({type: 'new', job, mode: 'compile', sources: [{name: 'stage.pl', kind: 'run', bytes}],
        ramPages: 256, maxTstates: 1_000_000_000});
    }
  }

  function showError(message) {
    clearRun();
    element('error').textContent = message;
    element('error').hidden = false;
    element('status').textContent = '実行エラー';
  }

  worker.onmessage = ({data}) => {
    if (data.type === 'ready') {
      ready = true;
      render();
    } else if (data.job === job && data.type === 'snapshot') {
      pending = false;
      result = data.result;
      if (result.status === 'paused') {
        if (result.pauseReason === 'compile') {
          compiledTree = result;
          compiledOrder = executionOrder(result);
        }
        showTree(result, result.activeOp, result.pauseReason === 'op' ? 'OP 開始時' : '解析完了時');
      } else if (result.status !== 'running') {
        showTree(compiledTree, selectedOp, '解析完了時の記録');
      }
      render();
    } else if (data.job === job && data.type === 'op-detail' && data.ticket === inspectionTicket) {
      displayValues(data.detail);
    } else if (data.job === job && data.type === 'error') {
      showError(data.message);
    }
  };
  worker.onerror = event => {
    ready = false;
    showError(event.message);
  };

  advance.addEventListener('click', () => execute('run'));
  step.addEventListener('click', () => execute('op'));
  reset.addEventListener('click', clearRun);
  element('sample').addEventListener('change', event => {
    clearRun();
    source.value = samples[event.target.value];
  });
  source.addEventListener('input', () => { if (result) clearRun(); });
  const onKey = event => {
    if (event.repeat || event.isComposing || event.metaKey || event.altKey || event.ctrlKey ||
        event.shiftKey || event.target.matches('textarea, select, input')) return;
    const button = event.key === 'ArrowRight' ? advance : event.key.toLowerCase() === 'n' ? step : null;
    if (button && !button.disabled) {
      event.preventDefault();
      button.click();
    }
  };
  root.addEventListener('keydown', onKey);

  if (Object.hasOwn(samples, sample)) element('sample').value = sample;
  source.value = samples[element('sample').value];
  if (onReturn) {
    const close = document.createElement('button');
    close.textContent = 'スライドに戻る';
    close.addEventListener('click', onReturn);
    root.querySelector('footer nav').replaceChildren(close);
  }
  worker.postMessage({type: 'init'});
  render();
  return () => {
    root.removeEventListener('keydown', onKey);
    worker.terminate();
  };
}
