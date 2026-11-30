import {machineWorker} from './machine-worker.mjs';

// A presenter can edit projection.pl on stage. In that case ask a separate
// instance of the edited controller, so its preview output never queues ahead
// of a keypress on the projector.
export function livePreviews(receive,failed) {
  let worker, current, wanted, jumpingTo, busy;
  function close() {
    worker?.terminate();
    worker = null;
    current = wanted = jumpingTo = null;
  }
  function advance() {
    if (busy || wanted == null) return;
    busy = true;
    if (current !== wanted) {
      jumpingTo = wanted;
      worker.postMessage({type:'jump',page:wanted});
    } else {
      worker.postMessage({type:'preview'});
      wanted = null;
    }
  }
  return {
    close,
    request(page,source,storageBytes) {
      wanted = page;
      if (worker) { advance(); return; }
      const instance = machineWorker('projection-worker.js');
      worker = instance;
      busy = true;
      function fail() {
        if (worker !== instance) return;
        close();
        failed();
      }
      worker.onerror = fail;
      worker.onmessage = ({data}) => {
        if (worker !== instance) return;
        if (data.type === 'error') { fail(); return; }
        if (data.type === 'preview') { receive(data); return; }
        if (data.type === 'slide') {
          current = Number(data.line.split('\t',1)[0]);
          if (!Number.isInteger(current) || (jumpingTo != null && current !== jumpingTo)) { fail(); return; }
          jumpingTo = null;
        } else if (data.type !== 'preview-end') return;
        busy = false;
        advance();
      };
      worker.postMessage({type:'start',previewOnly:true,source:new TextEncoder().encode(source),storageBytes});
    }
  };
}
