export function machineWorker(filename = 'worker.js') {
  const entry = new URL(filename, import.meta.url);
  if (self.origin !== 'null') return new Worker(entry, {type:'module'});

  // A sandboxed preview has an opaque origin. A data URL can start a module
  // worker there, and its import of the public bundle is subject to CORS.
  const script = 'import ' + JSON.stringify(entry.href) + ';';
  return new Worker('data:text/javascript,' + encodeURIComponent(script), {type:'module'});
}
