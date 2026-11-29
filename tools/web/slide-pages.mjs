import {mkdirSync, readFileSync, writeFileSync} from 'node:fs';
import {join} from 'node:path';

function escapeXml(text) {
  return String(text).replaceAll('&', '&amp;').replaceAll('"', '&quot;')
    .replaceAll('<', '&lt;').replaceAll('>', '&gt;');
}

export function writeSlidePages(outputDirectory) {
  const source = readFileSync('web/projection.html', 'utf8');
  const title = source.match(/<title>([^<]+)<\/title>/)[1];
  const url = new URL(source.match(/<link rel="canonical" href="([^"]+)"/)[1]);
  const slideDirectory = join(outputDirectory, 'yapcjapan2026-slide');
  mkdirSync(slideDirectory, {recursive:true});

  const width = 800, height = 450;
  const data = {
    version:'1.0', type:'rich', title, author_name:'Yappo',
    width, height,
    html:`<iframe src="${escapeXml(url.href)}" title="${escapeXml(title)}" width="${width}" height="${height}" style="display:block;width:100%;max-width:${width}px;height:auto;aspect-ratio:16/9;border:0" allowfullscreen="allowfullscreen"></iframe>`,
  };
  writeFileSync(join(slideDirectory, 'oembed.json'), JSON.stringify(data, null, 2) + '\n');
  const fields = Object.entries(data).map(([key, value]) =>
    `  <${key}>${escapeXml(value)}</${key}>`);
  writeFileSync(join(slideDirectory, 'oembed.xml'),
    ['<?xml version="1.0" encoding="UTF-8"?>', '<oembed>', ...fields, '</oembed>', ''].join('\n'));

  const discovery = ['json', 'xml'].map(format => {
    const endpoint = new URL('oembed.' + format, url);
    endpoint.searchParams.set('url', url.href);
    const type = format === 'json' ? 'application/json+oembed' : 'text/xml+oembed';
    return `  <link rel="alternate" type="${type}" href="${escapeXml(endpoint.href)}">\n`;
  }).join('');
  const page = source.replace('</head>', discovery + '</head>');
  writeFileSync(join(outputDirectory, 'projection.html'), page);
  // Both entry points use the same scripts, workers and ROM.
  writeFileSync(join(slideDirectory, 'index.html'), page.replace(/(href|src)="\.\//g, '$1="../'));
}
