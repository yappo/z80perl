import {embedFrame} from './embed-frame.mjs';

export function consoleFrame(sample) {
  const url = new URL('https://yappo.github.io/z80perl/');
  let title = 'Z80Perl Web console';
  if (sample !== undefined) {
    url.search = sample === 'print' ? '?stage' : '?stage&sample=' + encodeURIComponent(sample);
    title = 'Z80Perl 発表用コンソール';
  }
  return embedFrame(url.href, title, 1200, 760, 'height:760px');
}

function showManualCopy(button, code) {
  const doc = button.ownerDocument;
  const dialog = doc.createElement('dialog');
  dialog.className = 'embed-copy-dialog';
  dialog.setAttribute('aria-label', '埋め込みコード');
  const label = doc.createElement('label');
  label.textContent = '選択した埋め込みコードをコピーしてください。';
  const input = doc.createElement('textarea');
  input.readOnly = true;
  input.spellcheck = false;
  input.value = code;
  label.append(input);
  const close = doc.createElement('button');
  close.type = 'button';
  close.textContent = '閉じる';
  close.onclick = () => dialog.close();
  dialog.append(label, close);
  (button.closest('main') ?? doc.body).append(dialog);
  dialog.addEventListener('close', () => {
    dialog.remove();
    button.focus();
  }, {once:true});
  dialog.addEventListener('keydown', event => event.stopPropagation());
  dialog.showModal();
  input.focus();
  input.select();
}

export function bindEmbedCopy(button, getCode) {
  const label = button.textContent;
  let reset;
  button.addEventListener('click', async () => {
    const code = getCode();
    try {
      await navigator.clipboard.writeText(code);
    } catch {
      showManualCopy(button, code);
      return;
    }
    button.textContent = 'コピーしました';
    clearTimeout(reset);
    reset = setTimeout(() => { button.textContent = label; }, 2000);
  });
}
