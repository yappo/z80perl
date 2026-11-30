import {ExecutionSession} from './session.mjs';
import {observeBank} from '../tools/shared/bank-observation.mjs';
import {treeSampler} from './deck-tree-sampler.mjs';
import {instructionTrace} from './deck-cpu-trace.mjs';
import {sampleCpuBus} from './deck-bus.mjs';

// One worker owns one machine for the lifetime of the projection.
let session;
let previewOnly = false;
let awaitingSlide = true, awaitingPreview = false;
let scanFrom = 0;
let lastSample = -Infinity;
let timer;
let clockWake, clockEnabled = false, hasClock = false, clockRequests = 0;
const decoder = new TextDecoder();
let monitorRanges;
let sampleTree;
let instructions, frameClock = false, waitingForKey = false;
let closing, stopped = false;
let scene;
const workTurns = new MessageChannel();
let workQueued = false;
workTurns.port1.onmessage = () => {
  workQueued = false;
  if (!stopped && timer === undefined && needsWork()) tick();
};

function needsWork() {
  return awaitingSlide || awaitingPreview || clockRequests || closing;
}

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
    if (closing?.started) {
      if (line === closing.tag + '\n') {
        // The guest adds one newline before its completion marker, including
        // when the editor printed nothing or left its last line unterminated.
        postMessage({type:'closing-result', text:closing.text.slice(0,-1) + closingStderr()});
        closing = null;
        if (clockEnabled && hasClock) scheduleClock();
      } else closing.text += line;
      continue;
    }
    if (closing && line === 'closing\t' + closing.tag + '\n') {
      closing.started = true;
      continue;
    }
    if (line === 'ready\n') continue;
    if (line === 'preview-end\n') {
      awaitingPreview = false;
      if (previewOnly) postMessage({type:'preview-end'});
      continue;
    }
    if (line.startsWith('preview\t')) {
      const [,page,index,name,html] = line.trimEnd().split('\t');
      postMessage({type:'preview',page:Number(page),index:Number(index),name,html});
      continue;
    }
    if (line.startsWith('clock\t') || line.startsWith('page-clock\t')) {
      hasClock = true;
      const [event,text,remaining] = line.trimEnd().split('\t');
      if (event === 'clock' && clockRequests) --clockRequests;
      postMessage({type:'clock', text, remaining});
      continue;
    }
    scene = line.split('\t',3)[2];
    postMessage({type:'slide', line});
    awaitingSlide = false;
    if (clockEnabled && hasClock && !clockWake) scheduleClock();
  }
  // Keep partial UTF-8 sequences as bytes until the guest completes the line.
  scanFrom = output.length;
}

function fail(error) {
  stopped = true;
  clearTimeout(timer);
  timer = null;
  clearTimeout(clockWake);
  postMessage({type:'error', message:String(error?.message ?? error)});
}

function closingStderr() {
  return decoder.decode(Uint8Array.from(session.machine.stderr.slice(closing.stderrOffset)));
}

function sendInput(bytes) {
  const input = session.stdin;
  const pending = input.bytes.subarray(input.position);
  input.bytes = new Uint8Array(pending.length + bytes.length);
  input.bytes.set(pending);
  input.bytes.set(bytes,pending.length);
  input.position = 0;
  clearTimeout(timer);
  tick();
}

function scheduleClock() {
  // Each slide already prints its own page-clock. While idle one request
  // suffices: the guest reads the current time when it handles that request.
  clockWake = setTimeout(() => {
    scheduleClock();
    if (!awaitingSlide && !closing && !clockRequests) {
      ++clockRequests;
      sendInput([84]);
    }
  },1025 - Date.now() % 1000);
}

function navigate(bytes) {
  const input = session.stdin;
  // A tick the guest has not read yet is superseded by the new page-clock.
  if (clockRequests && input.bytes.length - input.position === 1 && input.bytes[input.position] === 84) {
    input.position++;
    clockRequests--;
  }
  awaitingSlide = true;
  waitingForKey = false;
  sendInput(bytes);
}

function tick(singleInstruction = false) {
  if (stopped) return;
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
      if (closing?.started && machine.stderr.at(-1) === 10 && machine.stderr.length !== closing.reported) {
        closing.reported = machine.stderr.length;
        postMessage({type:'closing-output',text:closing.text + closingStderr()});
      }
      if (machine.done || session.status !== 'running') {
        const state = machine.cpu.getState();
        if (closing?.started && state.halted) {
          stopped = true;
          clearTimeout(timer);
          clearTimeout(clockWake);
          const cpu = {...instructions.frame(), halted:state.halted, registers:state.registers, shadowRegisters:state.shadowRegisters,
            tstates:state.tstates, bus:sampleCpuBus(machine)};
          const text = closing.text + decoder.decode(Uint8Array.from(machine.stdout)) + closingStderr();
          postMessage({type:'halt', cpu, exitCode:machine.exitCode, text});
          return;
        }
        throw Error(decoder.decode(Uint8Array.from(machine.stderr)) || machine.fault || '上映を終了しました。');
      }
    } while (needsWork() && performance.now() - started < 12);

    if (previewOnly) {
      timer = needsWork() ? setTimeout(tick,0) : null;
      return;
    }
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
    const paced = frameClock && waitingForKey && !needsWork();
    postMessage({type:'cpu',cpu,paced});
    if (needsWork()) {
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
      previewOnly = !!data.previewOnly;
      const [meta,image] = await Promise.all([
        fetch(new URL('./runtime.json', import.meta.url)),
        fetch(new URL('./image.json', import.meta.url)),
      ]);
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
      if (!previewOnly) {
        monitorRanges = monitorBlocks(session.inputs[0].bytes);
        sampleTree = treeSampler(session, op => !monitorBlock(op));
        instructions = instructionTrace(session.machine);
        session.machine.instructionObserver = instructions;
      }
      session.stdin.closed = false;
      session.machine.stdout.length = 0; // Discard the build checkpoint's greeting.
      frameClock = !!data.frameClock;
      clockEnabled = !!data.withClock;
      session.start('run');
      tick();
    } else if (data.type === 'preview' && session && !awaitingSlide && !closing && !stopped) {
      awaitingPreview = true;
      sendInput([80]);
    } else if (data.type === 'key' && ['<','>'].includes(data.key) && session && !awaitingSlide && !closing && !stopped) {
      navigate([data.key.charCodeAt(0)]);
    } else if (data.type === 'jump' && session && !awaitingSlide && !closing && !stopped &&
               Number.isInteger(data.page) && data.page >= 0 && data.page <= 65535) {
      navigate(['J'.charCodeAt(0), data.page & 255, data.page >> 8]);
    } else if (data.type === 'closing' && scene === 'closing' && session && !awaitingSlide && !closing && !stopped) {
      const code = new TextEncoder().encode(data.code);
      if (code.length > 65535) throw Error('実行できるコードは 65,535 バイトまでです。');
      const tag = crypto.randomUUID().replaceAll('-','').slice(0,16);
      closing = {tag, started:false, text:'', stderrOffset:session.machine.stderr.length};
      clearTimeout(clockWake);
      clockWake = null;
      waitingForKey = false;
      const packet = new Uint8Array(19 + code.length);
      packet.set([33, code.length & 255, code.length >> 8]);
      packet.set(new TextEncoder().encode(tag),3);
      packet.set(code,19);
      sendInput(packet);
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
