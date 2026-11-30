import {bindEmbedCopy, consoleFrame} from './embed-copy.mjs';

// Only the selected console connects to the machine.
const params = new URLSearchParams(location.search);
if (params.has('deck')) {
  // Compatibility for static servers that always serve index.html at /.
  const presentation = new URL(document.getElementById('presentation-url').href);
  presentation.search = location.search;
  presentation.hash = location.hash;
  location.replace(presentation);
} else if (params.has('stage')) {
  const {mountStage} = await import('./stage.mjs');
  document.title = 'Perl on Z80 · 発表用コンソール';
  document.querySelector('link[rel="stylesheet"]').disabled = true;
  mountStage(document, {sample: params.get('sample')});
} else {
  bindEmbedCopy(document.getElementById('copy-embed'), () => consoleFrame());
  await import('./app.mjs');
}
