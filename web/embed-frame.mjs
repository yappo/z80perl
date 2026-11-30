export function escapeMarkup(text) {
  return String(text).replaceAll('&', '&amp;').replaceAll('"', '&quot;')
    .replaceAll('<', '&lt;').replaceAll('>', '&gt;');
}

export function embedFrame(url, title, width, height, heightStyle) {
  return `<iframe src="${escapeMarkup(url)}" title="${escapeMarkup(title)}" width="${width}" height="${height}" style="display:block;width:100%;max-width:${width}px;${heightStyle};border:0" allow="clipboard-write" allowfullscreen="allowfullscreen"></iframe>`;
}

export function slideFrame(url, title) {
  return embedFrame(url, title, 800, 450, 'height:auto;aspect-ratio:16/9');
}
