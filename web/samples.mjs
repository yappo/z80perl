// Text and base64 assets are supplied by the build. Decode only the selected sample.
const moduleSamples = {
  modules: 'moduleExample',
  accessors: 'accessorExample',
  strict: 'strictExample',
  warnings: 'warningsExample',
  unicode: 'unicodeExample',
};
const storageSamples = {
  configModules: ['settings.pl', 'configExample'],
  fileModules: ['file-modules.pl', 'fileModuleExample'],
  records: ['records.pl', 'recordIoExample'],
  files: ['files.pl', 'fileIoExample'],
};
const encoder = new TextEncoder();
const decode = data => Uint8Array.from(atob(data ?? ''), c => c.charCodeAt(0));

export function loadSample(name, metadata, singleFileSamples) {
  let files, storage, stdin;
  if (storageSamples[name]) {
    const [filename, key] = storageSamples[name];
    const example = metadata[key];
    files = [{name: filename, text: example.text}];
    storage = example.storage;
    stdin = example.stdin;
  } else if (moduleSamples[name]) {
    files = metadata[moduleSamples[name]];
  } else {
    files = [{name: 'case.pl', text: singleFileSamples[name]}];
  }
  return {
    sources: files.map(({name, kind = 'run', text}) => ({name, kind, bytes: encoder.encode(text)})),
    storageBytes: decode(storage),
    stdinBytes: decode(stdin),
    minRamPages: name === 'configModules' ? 512 : 0,
    minTstates: name === 'configModules' ? 5_000_000_000 : name === 'warnings' ? 2_000_000_000 : 0,
  };
}
