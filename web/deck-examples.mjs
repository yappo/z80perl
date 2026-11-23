import preparedTalk from '../build/web/deck-accessor.gz';
import hello from './deck-examples/hello.pl';
import talk from './deck-examples/talk.pl';
import greet from './deck-examples/greet.pl';
import {opName} from './op-name.mjs';

const programs = {hello, talk, greet};
const examples = {hello:'hello', optree:'hello', runops:'hello', speaker:'talk', method:'talk',
  greet:'greet', call:'greet', lexical:'greet', return:'greet'};
const prepareOn = {accessor:'talk', source:'hello', method:'greet'};
const stops = {runops:['CONST','PRINT'], call:['ENTERSUB','ENTER'], lexical:['DECLARE','PADSV'], return:['RETURN','PRINT']};

export function populateListings(root = document) {
  for (const pre of root.querySelectorAll('pre[data-source]')) {
    const lines = programs[pre.dataset.source].trimEnd().split('\n');
    const [first, last = first] = pre.dataset.lines.split('-').map(Number);
    const focus = pre.dataset.focus.split(',').map(Number);
    lines.forEach((line, i) => {
      if (first && (i + 1 < first || i + 1 > last)) return;
      const span = document.createElement('span');
      span.className = 'source-line';
      span.textContent = line || ' ';
      span.classList.toggle('focus', focus.includes(i + 1));
      pre.append(span);
    });
  }
}

export function mountExamples(redraw) {
  populateListings();
  const runs = new Map();
  let scene, program, trace, selected, replayButton;
  function reset() {
    replayButton?.remove();
    replayButton = null;
    for (const run of runs.values()) stop(run);
    runs.clear();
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
      const child = parent && run.ops.find(op => op.id === parent.child);
      if (child) {
        const tree = document.getElementById('op-tree');
        tree?.replaceChildren(...[parent, child].map(op => {
          const code = document.createElement('code');
          code.textContent = opName(op);
          return code;
        }));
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
    if (program !== run.name) return;
    const output = document.querySelector('[data-scene="' + scene + '"] .guest-output');
    const finished = run.latest?.status === 'normal' || Boolean(run.error);
    if (output) {
      const pending = !finished && !run.stdout;
      output.textContent = pending ? '実行中…' : run.error || run.stdout;
      output.classList.toggle('pending', pending);
    }
    if (replayButton) replayButton.hidden = !finished;
    renderStops(run);
    redraw?.();
  }
  function fail(run, message) {
    if (runs.get(run.name) !== run) return;
    run.error = '実行エラー：' + message;
    stop(run);
    if (program === run.name && !replayButton) {
      const problem = document.getElementById('problem');
      problem.textContent = run.error;
      problem.hidden = false;
    }
    render(run);
  }
  function start(run) {
    if (!run.ready || !run.requested || run.started || run.error) return;
    run.started = true;
    if (run.name === 'talk') {
      run.worker.postMessage({type:'resume', job:1, mode:'run'});
    } else {
      run.worker.postMessage({type:'new', job:1, mode:'compile', deck:true, withTree:true,
        sources:[{name:run.name + '.pl', bytes:new TextEncoder().encode(programs[run.name])}]});
    }
  }
  function prepare(name) {
    if (runs.has(name)) return runs.get(name);
    const worker = new Worker('./worker.js', {type:'module'});
    const run = {name, worker, trees:new Map(), trace:[], stdout:'', latest:null, ready:false, requested:false, started:false};
    runs.set(name, run);
    worker.onerror = event => fail(run, event.message);
    worker.onmessage = async ({data}) => {
      if (runs.get(name) !== run) return;
      try {
        if (data.type === 'ready') {
          if (name === 'talk') {
            const stream = new Blob([preparedTalk]).stream().pipeThrough(new DecompressionStream('gzip'));
            const saved = await new Response(stream).text();
            if (runs.get(name) === run) worker.postMessage({type:'restore', deck:true, withTree:true, job:1, saved});
          } else { run.ready = true; start(run); }
        } else if (data.type === 'restored') {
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
          if (r.status === 'paused' && name !== 'talk') {
            const advance = () => worker.postMessage({type:'resume', job:1, mode:'op'});
            // Let the audience see each actual stop on a projected short example.
            if (r.pauseReason === 'op' && program === name && replayButton) run.stepTimer = setTimeout(advance,240);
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
  function play(fresh) {
    const previous = runs.get(program);
    if (fresh && previous && (previous.requested || previous.error)) {
      stop(previous);
      runs.delete(program);
    }
    const run = prepare(program);
    run.requested = true;
    start(run);
    render(run);
  }
  function show(next, view) {
    if (next === scene && !view) return;
    replayButton?.remove();
    replayButton = null;
    const problem = document.getElementById('problem');
    if (runs.get(program)?.error === problem.textContent) problem.hidden = true;
    selected = null;
    scene = next;
    program = view ? view.example : examples[scene];
    trace = view ? view.trace : (scene === 'optree' ? 'tree' : stops[scene]);
    const upcoming = view ? view.prepare : prepareOn[scene];
    if (upcoming) prepare(upcoming);
    if (program) {
      const slide = document.querySelector('[data-scene="' + scene + '"]');
      slide.querySelectorAll('#op-tree, #op-order, .op-follow').forEach(node => node.replaceChildren());
      const result = slide.querySelector('.demo-result');
      if (result) {
        replayButton = document.createElement('button');
        replayButton.type = 'button';
        replayButton.textContent = '再実行';
        replayButton.hidden = true;
        replayButton.onclick = () => play(true);
        result.append(replayButton);
      }
      play(Boolean(result));
    }
  }
  function monitor() {
    const run = runs.get(program);
    if (!run) return null;
    const result = selected ?? run.latest;
    const tree = run.trees.get(result?.unit);
    const op = result?.activeOp;
    const focus = result?.status === 'normal' ? null : op && op.unit === tree?.id ? op.id : tree?.latest;
    return {program:tree?.name ?? run.name + '.pl', tree, focus, result,
      state:run.error ? 'エラー' : selected ? '' : result?.status === 'normal' ? '実行終了' :
        result?.phase >= 3 ? '実行中' : '解析中'};
  }
  return {show, monitor, reset};
}
