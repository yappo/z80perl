if (new URLSearchParams(location.search).get('deck') === 'classic') {
  await import('./classic.js');
} else {
  await import('./perl-deck.mjs');
}
