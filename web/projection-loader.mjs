import {fixedPlayer, receiveEmbeddedNavigation, showEmbeddedProjection} from './projection-viewport.mjs';

if (window !== window.parent && !fixedPlayer) {
  showEmbeddedProjection();
} else {
  if (fixedPlayer) receiveEmbeddedNavigation();
  await import('./projection-app.js');
}
