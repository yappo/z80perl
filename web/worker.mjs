import { ExecutionSession } from './session.mjs';
let metadata, binary, session = null, job = 0, timer = null, lastUpdate = 0;
function cancelTimer() { clearTimeout(timer); timer = null; }
function send(type, extra = {}) { postMessage({ type, job, ...extra }); }
function snapshot() { send('snapshot', { result: session.snapshot() }); lastUpdate = performance.now(); }
function pump() {
  timer = null;
  if (session?.status !== 'running') return;
  session.advance();
  if (session.status !== 'running' || performance.now() - lastUpdate >= 60) snapshot();
  if (session.status === 'running') timer = setTimeout(pump, 0);
}
onmessage = async ({ data }) => {
  try {
    if (data.type === 'init') {
      const response = await fetch('./runtime.json');
      if (!response.ok) throw new Error(`runtime.json: HTTP ${response.status}`);
      metadata = await response.json();
      const image = await fetch('./interpreter.bin');
      if (!image.ok) throw new Error(`interpreter.bin: HTTP ${image.status}`);
      binary = new Uint8Array(await image.arrayBuffer());
      const digest = [...new Uint8Array(await crypto.subtle.digest('SHA-256', binary))].map(x => x.toString(16).padStart(2, '0')).join('');
      if (digest !== metadata.binarySha256) throw new Error('Runtime image hash mismatch. Rebuild the console.');
      send('ready', { metadata }); return;
    }
    if (!metadata || !binary) throw new Error('Runtime is not ready');
    if (data.type === 'new') {
      cancelTimer(); job = data.job; session = null;
      session = new ExecutionSession(metadata, binary, data.source, {maxTstates:data.maxTstates});
      session.start(data.mode); snapshot(); timer = setTimeout(pump, 0); return;
    }
    if (data.type === 'reset') { cancelTimer(); job = data.job; session = null; send('reset'); return; }
    if (data.job !== job || !session) return;
    if (data.type === 'resume') { cancelTimer(); session.start(data.mode); snapshot(); timer = setTimeout(pump, 0); }
    else if (data.type === 'pause') { cancelTimer(); session.pause(); snapshot(); }
    else if (data.type === 'stop') { cancelTimer(); session.stop(); snapshot(); }
  } catch (error) { cancelTimer(); send('error', { message: String(error.message ?? error) }); }
};
