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
const decoder = new TextDecoder();
let keyWait;
let sampleTree;
let instructions, frameClock = false, waitingForKey = false;

function isKeyWait(op) {
  return Boolean(keyWait && op && op.sourceOffset !== null &&
    op.sourceOffset >= keyWait.start && op.sourceOffset < keyWait.end &&
    session.associations.some(unit => unit.inputIndex === 0 && unit.unitId === op.unit));
}

// OP locations are byte offsets in the executing unit's source. Restrict the
// display filter to the annotated block, including its compiler-generated OPs.
function keyWaitRange(bytes) {
  const source = decoder.decode(bytes);
  const block = /^[ \t]*# begin key wait[ \t]*\r?\n([\s\S]*?)^[ \t]*# end key wait[ \t]*\r?$/m.exec(source);
  if (!block) return null;
  const encoder = new TextEncoder();
  const start = encoder.encode(source.slice(0,source.indexOf('\n',block.index) + 1)).length;
  return {start, end:start + encoder.encode(block[1]).length};
}

function sendLines(output) {
  let end;
  while ((end = output.indexOf(10, scanFrom)) >= 0) {
    const line = decoder.decode(Uint8Array.from(output.splice(0, end + 1)));
    scanFrom = 0;
    if (line === 'ready\n') continue;
    postMessage({type:'slide', line});
    awaitingSlide = false;
  }
  // Keep partial UTF-8 sequences as bytes until the guest completes the line.
  scanFrom = output.length;
}

function fail(error) {
  clearTimeout(timer);
  postMessage({type:'error', message:String(error?.message ?? error)});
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
    } while (awaitingSlide && performance.now() - started < 12);

    const cpu = instructions.frame();
    if (started - lastSample >= 125) {
      const {activeOp,selectedUnit} = observeBank(machine,session.image,{activeOnly:true});
      const tree = sampleTree(selectedUnit?.id);
      waitingForKey = isKeyWait(activeOp);
      postMessage({type:'snapshot', result:{...cpu,
        activeOp,tree,waitingForKey,traceCount:machine.traceCount,phase:machine.phase}});
      lastSample = started;
    }
    const paced = frameClock && waitingForKey && !awaitingSlide;
    postMessage({type:'cpu',cpu,paced});
    timer = paced ? null : setTimeout(tick, awaitingSlide ? 0 : 16);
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
      keyWait = keyWaitRange(session.inputs[0].bytes);
      sampleTree = treeSampler(session, op => !isKeyWait(op));
      session.stdin.closed = false;
      session.machine.stdout.length = 0; // Discard the build checkpoint's greeting.
      instructions = instructionTrace(session.machine);
      session.machine.instructionObserver = instructions;
      frameClock = !!data.frameClock;
      session.start('run');
      tick();
    } else if (data.type === 'key' && ['<','>'].includes(data.key) && session && !awaitingSlide) {
      session.stdin.bytes = Uint8Array.of(data.key.charCodeAt(0));
      session.stdin.position = 0;
      awaitingSlide = true;
      waitingForKey = false;
      clearTimeout(timer);
      tick();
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
