import fs from 'node:fs';
import path from 'node:path';
import {writeNotices} from '../shared/distribution-notices.mjs';

function html(text) {
  return text.replaceAll('&', '&amp;').replaceAll('<', '&lt;').replaceAll('>', '&gt;').replaceAll('"', '&quot;');
}

// Only complete URL lines in the provenance notes become links. License text is verbatim.
function linkedLines(text) {
  return text.split('\n').map(line => /^https:\/\/\S+$/.test(line)
    ? `<a href="${html(line)}">${html(line)}</a>` : html(line)).join('\n');
}

export function writeLicensePage(output, notices) {
  const notes = ['module-sources.txt', 'rom-sources.txt'];
  const sources = ['sort-perl.inc', 'generate-perl-sort.mjs'];
  const sections = notes.map(name => {
    const [title, ...lines] = notices[name].split('\n');
    return `<section><h2>${html(title)}</h2><pre>${linkedLines(lines.join('\n').trim())}</pre></section>`;
  });
  const sourceFiles = Object.fromEntries(sources.map(name => [name, notices[name]]));
  writeNotices(path.join(output, 'licenses'), sourceFiles);
  const links = sources.map(name => `<li><a href="licenses/${name}" download>${name}</a></li>`).join('\n');
  const texts = Object.entries(notices).filter(([name]) => !notes.includes(name) && !sources.includes(name));
  const licenses = texts.map(([name, content]) => `<details><summary>${html(name)}</summary><pre>${html(content)}</pre></details>`).join('\n');
  fs.writeFileSync(path.join(output, 'licenses.html'), `<!doctype html>
<html lang="ja"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>ライセンス・出典 | Z80 Perl</title>
<link rel="stylesheet" href="styles.css"></head><body class="license-page">
<main><h1>ライセンス・出典</h1>
<p>z80perlの独自コードは、利用者がPerl版Artistic LicenseまたはGPL v1以降を選んで利用できます。各部品の出典と条件は以下のとおりです。</p>${sections.join('\n')}
<h2>ROMに含まれるソートの対応ソース</h2><ul>${links}</ul>
<h2>著作権表示と許諾原文</h2>${licenses}</main></body></html>\n`);
}
