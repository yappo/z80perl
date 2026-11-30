import {bindEmbedCopy} from './embed-copy.mjs';
import {slideFrame} from './embed-frame.mjs';

const mode = new URLSearchParams(location.search).get('deck');
if (mode === 'presenter' && window.opener) {
  document.title = '発表者画面 · YAPC::Tokyo 2026';
  window.opener.postMessage('presenter-ready',location.origin);
} else {
  if (mode === 'classic') await import('./classic.js');
  else await import('./perl-deck.mjs');
  bindEmbedCopy(document.getElementById('copy-embed'), () => {
    const url = new URL(document.querySelector('link[rel="canonical"]').href);
    if (mode === 'classic') url.search = '?deck=classic';
    else if (/^#[1-9]\d*$/.test(location.hash) && location.hash !== '#1') url.hash = location.hash;
    return slideFrame(url.href, document.querySelector('meta[property="og:title"]').content);
  });
}
