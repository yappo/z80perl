const mode = new URLSearchParams(location.search).get('deck');
if (mode === 'presenter' && window.opener) {
  document.title = '発表者画面 · YAPC::Tokyo 2026';
  window.opener.postMessage('presenter-ready',location.origin);
} else if (mode === 'classic') {
  await import('./classic.js');
} else {
  await import('./perl-deck.mjs');
}
