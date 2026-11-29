import preparedTalk from '../build/web/deck-accessor.gz';
import hello from './deck-examples/hello.pl';
import talk from './deck-examples/talk.pl';
import greet from './deck-examples/greet.pl';
import {opName} from './op-name.mjs';
import {opTreeRows} from './op-tree.mjs';

const programs = {hello: hello.trimEnd(), talk: talk.trimEnd(), greet: greet.trimEnd()};
const examples = {hello:'hello', optree:'hello', runops:'hello', speaker:'talk', method:'talk',
  greet:'greet', call:'greet', lexical:'greet', return:'greet'};
const prepareOn = {accessor:'talk', source:'hello', method:'greet'};
const stops = {runops:['CONST','PRINT'], call:['ENTERSUB','ENTER'], lexical:['DECLARE','PADSV'], return:['RETURN','PRINT']};

function populateListings(root, sources) {
  for (const pre of root.querySelectorAll('pre[data-source]')) {
    const source = sources[pre.dataset.source];
    const lines = source.split('\n');
    const [first, last = first] = pre.dataset.lines.split('-').map(Number);
    const focus = pre.dataset.focus.split(',').map(Number);
    pre.replaceChildren();
    lines.forEach((line, i) => {
      if (first && (i + 1 < first || i + 1 > last)) return;
      const span = document.createElement('span');
      span.className = 'source-line';
      span.textContent = line || ' ';
      span.classList.toggle('focus', source === programs[pre.dataset.source] && focus.includes(i + 1));
      pre.append(span);
    });
  }
}

export function mountExamples(redraw) {
  const sources = {...programs};
  const drafts = {...programs};
  const runs = new Map();
  let scene, program, trace, selected, replayButton, editorLabel, talkMedia;
  function removeControls() {
    editorLabel?.remove();
    replayButton?.remove();
    editorLabel = replayButton = null;
  }
  function reset() {
    removeControls();
    for (const run of runs.values()) stop(run);
    runs.clear();
    Object.assign(sources, programs);
    Object.assign(drafts, programs);
    scene = program = trace = selected = null;
    for (const node of document.querySelectorAll('.guest-output, #op-tree, #op-order')) node.replaceChildren();
  }
  function stop(run) {
    clearTimeout(run.stepTimer);
    run.worker.terminate();
  }

  function renderStops(run) {
    if (trace === 'tree') {
      const parent = run.ops?.find(op => opName(op) === 'PRINT');
      if (parent) {
        const tree = document.getElementById('op-tree');
        const lines = [];
        for (const {o:op, depth} of opTreeRows(run.ops, parent.id)) {
          if (lines.length && depth === 0) break;
          const code = document.createElement('code');
          const name = opName(op);
          const branch = depth ? '   '.repeat(depth - 1) + (op.sibling ? '├─ ' : '└─ ') : '';
          const value = name === 'CONST' && op.preview != null ? '   ' + op.preview : '';
          code.textContent = branch + name + value;
          lines.push(code);
        }
        tree?.replaceChildren(...lines);
      }
      selected = run.compiled;
      return;
    }
    const names = trace;
    if (!names) return;
    const matches = run.trace.filter(s => names.includes(opName(s.activeOp)));
    if (!matches.length) return;
    if (scene === 'runops') {
      document.getElementById('op-order').textContent = matches.map(stop => opName(stop.activeOp)).join(' → ');
      selected = matches.at(-1);
      return;
    }
    selected = matches[0];
    const following = document.querySelector('[data-scene="' + scene + '"] .op-follow');
    if (!following) return;
    if (matches.length > 1) {
      const adjacent = run.trace.indexOf(matches[1]) === run.trace.indexOf(matches[0]) + 1;
      following.textContent = (adjacent ? ' → ' : ' … ') + opName(matches[1].activeOp);
    } else following.textContent = '';
  }
  function render(run) {
    if (program !== run.name || !run.requested) return;
    const output = document.querySelector('[data-scene="' + scene + '"] .guest-output');
    const finished = run.latest?.status === 'normal' || Boolean(run.error);
    if (output) {
      const pending = !finished && !run.stdout;
      output.textContent = pending ? run.previousOutput || '実行中…' : run.error || run.stdout;
      output.classList.toggle('pending', pending && !run.previousOutput);
    }
    updateRunButton(run);
    renderStops(run);
    redraw?.();
  }
  function fail(run, message) {
    if (runs.get(run.name) !== run) return;
    run.error = '実行エラー：' + message;
    stop(run);
    if (run.requested && program === run.name && !editorLabel) {
      const problem = document.getElementById('problem');
      problem.textContent = run.error;
      problem.hidden = false;
    }
    render(run);
  }
  function start(run) {
    if (!run.ready || !run.requested || run.started || run.error) return;
    run.started = true;
    if (run.name === 'talk' && run.source === programs.talk) {
      run.worker.postMessage({type:'resume', job:1, mode:'run'});
    } else {
      run.worker.postMessage({type:'new', job:1, mode:run.name === 'talk' ? 'run' : 'compile', deck:true, withTree:true,
        storageBytes:run.name === 'talk' ? talkMedia : undefined,
        sources:[{name:run.name + '.pl', bytes:new TextEncoder().encode(run.source)}]});
    }
  }
  function prepare(name) {
    if (runs.has(name)) return runs.get(name);
    const worker = new Worker(new URL('./worker.js', import.meta.url), {type:'module'});
    const run = {name, source:sources[name], worker, trees:new Map(), trace:[], stdout:'', latest:null, ready:false, requested:false, started:false};
    runs.set(name, run);
    worker.onerror = event => fail(run, event.message);
    worker.onmessage = async ({data}) => {
      if (runs.get(name) !== run) return;
      try {
        if (data.type === 'ready') {
          if (name === 'talk' && (run.source === programs.talk || !talkMedia)) {
            const stream = new Blob([preparedTalk]).stream().pipeThrough(new DecompressionStream('gzip'));
            const saved = await new Response(stream).text();
            if (runs.get(name) === run) worker.postMessage({type:'restore', deck:true, withTree:true, job:1, saved});
          } else { run.ready = true; start(run); }
        } else if (data.type === 'restored') {
          talkMedia = data.storageBytes;
          run.ready = true;
          start(run);
        } else if (data.type === 'snapshot') {
          const r = data.result;
          if (r.tree) run.trees.set(r.tree.id,r.tree);
          const unit = r.selectedUnit?.id ?? run.latest?.unit;
          run.latest = {unit,activeOp:r.activeOp, registers:r.registers, status:r.status, phase:r.phase};
          run.stdout = r.stdout ?? r.line;
          if (r.pauseReason === 'compile') {
            run.ops = run.trees.get(unit)?.ops;
            run.compiled = run.latest;
          }
          if (r.status === 'paused' && r.pauseReason === 'op') run.trace.push(run.latest);
          if (r.status === 'paused' && run.requested && name !== 'talk') {
            const advance = () => worker.postMessage({type:'resume', job:1, mode:'op'});
            // Let the audience see each actual stop on a projected short example.
            if (r.pauseReason === 'op' && program === name && editorLabel) run.stepTimer = setTimeout(advance,240);
            else advance();
          }
          if (r.status === 'normal') stop(run);
          else if (!['running','paused','ready'].includes(r.status)) throw Error(r.stderr || r.fault || r.status);
          render(run);
        } else if (data.type === 'error') throw Error(data.message);
      } catch (error) { if (runs.get(name) === run) fail(run, error.message); }
    };
    worker.postMessage({type:'init', deck:true});
    return run;
  }
  function play() {
    if (editorLabel) sources[program] = drafts[program];
    const previous = runs.get(program);
    const problem = document.getElementById('problem');
    if (previous?.error === problem.textContent) problem.hidden = true;
    if (previous && (previous.source !== sources[program] || previous.requested || previous.error)) {
      stop(previous);
      runs.delete(program);
      selected = null;
    }
    const run = prepare(program);
    if (previous && run !== previous) {
      run.previousOutput = previous.error || previous.stdout ||
        (previous.latest?.status === 'normal' ? '' : previous.previousOutput);
    }
    run.requested = true;
    start(run);
    render(run);
  }
  function updateRunButton(run) {
    if (!replayButton) return;
    const canStart = !run?.requested || (editorLabel && drafts[program] !== run.source);
    const finished = run?.latest?.status === 'normal' || Boolean(run?.error);
    replayButton.disabled = !canStart && !finished;
    replayButton.textContent = canStart ? '実行' : finished ? '再実行' : '実行中…';
  }
  function mountEditor(slide) {
    const listing = slide.querySelector('pre[data-source]');
    editorLabel = document.createElement('label');
    editorLabel.className = 'demo-editor';
    editorLabel.append('編集できる Perl コード');
    const input = document.createElement('textarea');
    input.spellcheck = false;
    input.autocapitalize = 'off';
    input.setAttribute('autocorrect','off');
    input.value = drafts[program];
    input.rows = input.value.split('\n').length;
    input.oninput = () => {
      drafts[program] = input.value;
      input.rows = input.value.split('\n').length;
      updateRunButton(runs.get(program));
    };
    input.onkeydown = event => {
      event.stopPropagation();
      if (event.isComposing || event.repeat) return;
      if (event.key === 'Enter' && (event.metaKey || event.ctrlKey)) {
        event.preventDefault();
        replayButton.click();
      } else if (event.key === 'Escape') {
        input.blur();
      }
    };
    editorLabel.append(input);
    listing.hidden = true;
    listing.after(editorLabel);
  }
  function mountRunButton(container) {
    replayButton = document.createElement('button');
    replayButton.type = 'button';
    replayButton.className = 'demo-run';
    replayButton.onclick = play;
    container.append(replayButton);
  }
  function show(next, view) {
    if (next === scene && !view) return;
    removeControls();
    const problem = document.getElementById('problem');
    if (runs.get(program)?.error === problem.textContent) problem.hidden = true;
    selected = null;
    scene = next;
    program = view ? view.example : examples[scene];
    trace = view ? view.trace : (scene === 'optree' ? 'tree' : stops[scene]);
    const upcoming = view ? view.prepare : prepareOn[scene];
    if (upcoming) prepare(upcoming);
    const slide = document.querySelector('[data-scene="' + scene + '"]');
    populateListings(slide, sources);
    if (program) {
      slide.querySelectorAll('#op-tree, #op-order, .op-follow').forEach(node => node.replaceChildren());
      const result = slide.querySelector('.demo-result');
      const run = runs.get(program);
      if (result) {
        mountEditor(slide);
        mountRunButton(result);
      } else if (trace && (!run?.requested || run.error)) {
        mountRunButton(slide.querySelector('pre[data-source]').parentElement);
      }
      if (run?.requested) render(run);
      else updateRunButton(run);
    }
  }
  function monitor() {
    const run = runs.get(program);
    if (!run?.requested) return null;
    const result = selected ?? run.latest;
    const tree = run.trees.get(result?.unit);
    const op = result?.activeOp;
    const focus = result?.status === 'normal' ? null : op && op.unit === tree?.id ? op.id : tree?.latest;
    return {program:tree?.name ?? run.name + '.pl', tree, focus, result,
      state:run.error ? 'エラー' : selected ? '' : result?.status === 'normal' ? '実行終了' :
        result?.phase >= 3 ? '実行中' : '解析中'};
  }
  return {show, monitor, reset, preview:slide => populateListings(slide,sources)};
}
