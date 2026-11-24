import {ExecutionSession} from './session.mjs';
import {observeBank} from '../tools/shared/bank-observation.mjs';
import {treeSampler} from './deck-tree-sampler.mjs';
import {instructionTrace} from './deck-cpu-trace.mjs';

// One worker owns one machine for the lifetime of the projection.
let session;
let awaitingSlide = true;
let scanFrom = 0;
let lastSample = -Infinity;
let timer;
let clockWake, clockEnabled = false, hasClock = false, clockRequests = 0;
const decoder = new TextDecoder();
let monitorRanges;
let sampleTree;
let instructions, frameClock = false, waitingForKey = false;
const workTurns = new MessageChannel();
let workQueued = false;
workTurns.port1.onmessage = () => {
  workQueued = false;
  if (timer === undefined && (awaitingSlide || clockRequests)) tick();
};

function monitorBlock(op) {
  if (!op || op.sourceOffset == null || !session.associations.some(unit => unit.inputIndex === 0 && unit.unitId === op.unit)) return;
  return monitorRanges.find(range => op.sourceOffset >= range.start && op.sourceOffset < range.end)?.name;
}

// OP locations are byte offsets in the executing unit's source. Restrict the
// display filter to the annotated block, including its compiler-generated OPs.
function monitorBlocks(bytes) {
  const source = decoder.decode(bytes);
  const blocks = /^[ \t]*# begin (key wait|timer)[ \t]*\r?\n([\s\S]*?)^[ \t]*# end \1[ \t]*\r?$/gm;
  const encoder = new TextEncoder();
  return Array.from(source.matchAll(blocks), block => {
    const start = encoder.encode(source.slice(0,source.indexOf('\n',block.index) + 1)).length;
    return {name:block[1],start,end:start + encoder.encode(block[2]).length};
  });
}

function sendLines(output) {
  let end;
  while ((end = output.indexOf(10, scanFrom)) >= 0) {
    const line = decoder.decode(Uint8Array.from(output.splice(0, end + 1)));
    scanFrom = 0;
    if (line === 'ready\n') continue;
    if (line.startsWith('clock\t')) {
      hasClock = true;
      if (clockRequests) --clockRequests;
      postMessage({type:'clock', text:line.slice(6,-1)});
      continue;
    }
    postMessage({type:'slide', line});
    awaitingSlide = false;
    if (clockEnabled && hasClock && !clockWake) scheduleClock();
  }
  // Keep partial UTF-8 sequences as bytes until the guest completes the line.
  scanFrom = output.length;
}

function fail(error) {
  clearTimeout(timer);
  timer = null;
  clearTimeout(clockWake);
  postMessage({type:'error', message:String(error?.message ?? error)});
}

function sendInput(key) {
  const input = session.stdin;
  input.bytes = Uint8Array.of(...input.bytes.subarray(input.position),key.charCodeAt(0));
  input.position = 0;
  clearTimeout(timer);
  tick();
}

function scheduleClock() {
  // Wake the guest each wall-clock second, independently of the previous
  // reply. The guest reads the clock and computes the displayed time.
  clockWake = setTimeout(() => {
    scheduleClock();
    if (clockRequests < 2) {
      ++clockRequests;
      sendInput('T');
    }
  },1025 - Date.now() % 1000);
}

function tick(singleInstruction = false) {
  try {
    const started = performance.now();
    const machine = session.machine;
    do {
      if (singleInstruction) {
        // A slice can start partway through an instruction. Stop exactly once
        // the observer has seen its final T-state.
        const target = instructions.count + 1;
        machine.advanceObserved(session.options.sliceTstates, () => instructions.count >= target);
      } else session.advance();
      sendLines(machine.stdout);
      if (machine.done || session.status !== 'running') {
        throw Error(decoder.decode(Uint8Array.from(machine.stderr)) || machine.fault || '上映を終了しました。');
      }
    } while ((awaitingSlide || clockRequests) && performance.now() - started < 12);

    const cpu = instructions.frame();
    if (started - lastSample >= 125) {
      const {activeOp,selectedUnit} = observeBank(machine,session.image,{activeOnly:true});
      const tree = sampleTree(selectedUnit?.id);
      const block = monitorBlock(activeOp);
      waitingForKey = block === 'key wait';
      const clockOnly = block === 'timer' || (clockRequests > 0 && !awaitingSlide);
      postMessage({type:'snapshot', result:{...cpu,
        activeOp:clockOnly ? null : activeOp,tree,waitingForKey:waitingForKey || clockOnly,traceCount:machine.traceCount,phase:machine.phase}});
      lastSample = started;
    }
    const paced = frameClock && waitingForKey && !awaitingSlide && !clockRequests;
    postMessage({type:'cpu',cpu,paced});
    if (awaitingSlide || clockRequests) {
      timer = undefined;
      if (!workQueued) {
        workQueued = true;
        workTurns.port2.postMessage(0);
      }
    } else timer = paced ? null : setTimeout(tick,16);
  } catch (error) { fail(error); }
}

onmessage = async ({data}) => {
  try {
    if (data.type === 'start') {
      const [meta,image] = await Promise.all([fetch('./runtime.json'),fetch('./image.json')]);
      if (!meta.ok || !image.ok) throw Error('Z80Perl を読み込めませんでした。');
      const metadata = await meta.json();
      const imageText = await image.text();
      if (data.saved !== undefined) {
        session = await ExecutionSession.restore(metadata,imageText,data.saved);
        postMessage({type:'media', storageBytes:session.storage.bytes.slice()});
      } else {
        session = await ExecutionSession.create(metadata,imageText,[{name:'projection.pl',bytes:data.source}],
          {storageBytes:data.storageBytes,storageReadOnly:true,maxTstates:Number.MAX_SAFE_INTEGER});
      }
      monitorRanges = monitorBlocks(session.inputs[0].bytes);
      sampleTree = treeSampler(session, op => !monitorBlock(op));
      session.stdin.closed = false;
      session.machine.stdout.length = 0; // Discard the build checkpoint's greeting.
      instructions = instructionTrace(session.machine);
      session.machine.instructionObserver = instructions;
      frameClock = !!data.frameClock;
      clockEnabled = !!data.withClock;
      session.start('run');
      tick();
    } else if (data.type === 'key' && ['<','>'].includes(data.key) && session && !awaitingSlide) {
      awaitingSlide = true;
      waitingForKey = false;
      sendInput(data.key);
    } else if (data.type === 'cpu-frame' && session && frameClock && timer === null && !awaitingSlide) {
      tick(true);
    } else if (data.type === 'frame-clock') {
      frameClock = !!data.visible;
      if (!frameClock && session && timer === null) tick();
    } else if (data.type === 'cpu-history' && instructions) {
      const history = instructions.history();
      postMessage({type:'cpu-history',history}, [history.rows.buffer]);
    }
  } catch (error) { fail(error); }
};
