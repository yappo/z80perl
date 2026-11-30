// Use the same 1280 × 720 viewport as the projector stylesheet and presenter
// thumbnails. The browser scales the interactive frame, including hit testing.
const player = new URL(location.href);
const embedded = window !== window.parent;
export const fixedPlayer = embedded && player.searchParams.get('layout') === 'projector';
const targetOrigin = self.origin === 'null' ? '*' : self.origin;

export function writePageHash(hash, replace) {
  if (fixedPlayer) {
    if (location.hash !== hash) history.replaceState(null, '', hash);
    parent.postMessage({type:'deck-page', hash, replace}, targetOrigin);
  } else if (location.hash !== hash) {
    if (replace) history.replaceState(null, '', hash);
    else history.pushState(null, '', hash);
  }
}

export function showEmbeddedProjection() {
  const frame = document.createElement('iframe');
  frame.title = document.title;
  frame.width = '1280';
  frame.height = '720';
  frame.allow = 'clipboard-write';
  frame.allowFullscreen = true;
  player.searchParams.set('layout', 'projector');
  frame.src = player.href;
  document.documentElement.classList.add('projection-viewport');
  document.body.replaceChildren(frame);

  function fit() {
    const scale = Math.min(innerWidth / frame.width, innerHeight / frame.height);
    frame.style.setProperty('--projection-scale', scale);
  }
  fit();
  window.addEventListener('resize', fit);

  // Keep the published permalink and its Back/Forward history on the outer
  // frame. Both frames can have opaque origins inside an article preview.
  function requestPage() {
    frame.contentWindow.postMessage({type:'deck-seek', hash:location.hash}, targetOrigin);
  }
  window.addEventListener('hashchange', requestPage);
  frame.addEventListener('load', requestPage);
  window.addEventListener('message', event => {
    if (event.source !== frame.contentWindow || event.origin !== self.origin) return;
    const data = event.data;
    if (data?.type === 'deck-page' && /^#[1-9]\d*$/.test(data.hash)) {
      writePageHash(data.hash, data.replace);
    }
  });
}

export function receiveEmbeddedNavigation() {
  window.addEventListener('message', event => {
    if (event.source !== parent || event.origin !== self.origin || event.data?.type !== 'deck-seek') return;
    const hash = /^#[1-9]\d*$/.test(event.data.hash) ? event.data.hash : '#1';
    if (location.hash !== hash) location.replace(hash);
  });
}
