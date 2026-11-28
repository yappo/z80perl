import {mirrorProjection} from './deck-mirror.mjs';

const byId = id => document.getElementById(id);
function addStyles(doc) {
  doc.documentElement.lang = 'ja';
  const css = doc.createElement('link');
  css.rel = 'stylesheet';
  css.href = document.querySelector('link[rel="stylesheet"]').href;
  doc.head.append(css);
}

// Render previews at slide size, then scale the entire viewport. Diagram
// labels, line breaks and media queries use the same units as the live slide.
function thumbnail(host) {
  const frame = host.ownerDocument.createElement('iframe');
  frame.title = host.parentElement.querySelector('figcaption').textContent.trim();
  frame.tabIndex = -1;
  frame.inert = true;
  host.append(frame);
  const doc = frame.contentDocument;
  addStyles(doc);
  doc.body.className = 'preview-sheet';
  const main = doc.createElement('main');
  main.className = 'screen';
  doc.body.append(main);
  const resize = new ResizeObserver(() => {
    const scale = Math.min(host.clientWidth / frame.offsetWidth, host.clientHeight / frame.offsetHeight);
    frame.style.transform = 'translate(-50%,-50%) scale(' + scale + ')';
  });
  resize.observe(host);
  return {
    show(slide) { main.replaceChildren(slide); },
    clear() { main.replaceChildren(); },
    close() { resize.disconnect(); frame.remove(); }
  };
}

function dashboard(win,{stage,layoutClock,getPreparedPreview,requestPreviews,stop}) {
  const doc = win.document;
  const local = id => doc.getElementById(id);
  const surface = local('current-surface'), frame = local('current-frame');
  const controls = local('presenter-monitor');
  const remotePicker = local('presenter-page'), picker = byId('page-number');
  const cards = Array.from(doc.querySelectorAll('#upcoming figure'));
  const sizeButtons = Array.from(byId('monitor-size').querySelectorAll('button'));
  const events = new AbortController(), options = {signal:events.signal};
  doc.body.classList.add('presenting');
  const disconnect = mirrorProjection(stage,surface,layoutClock);
  const thumbs = cards.map(card => thumbnail(card.querySelector('.thumbnail')));
  for (const button of sizeButtons) {
    const copy = button.cloneNode(true);
    copy.onclick = () => button.click();
    controls.append(copy);
  }
  const syncSizes = () => controls.querySelectorAll('button').forEach((copy,i) => {
    copy.setAttribute('aria-pressed',sizeButtons[i].getAttribute('aria-pressed'));
  });
  byId('monitor-size').addEventListener('click',syncSizes,options);
  local('stop-presenter').onclick = stop;
  local('presenter-back').onclick = () => byId('back').click();
  local('presenter-next').onclick = () => byId('next').click();
  remotePicker.onchange = () => {
    picker.value = remotePicker.value;
    picker.dispatchEvent(new Event('change'));
  };
  doc.addEventListener('keydown',event => {
    if (event.defaultPrevented || surface.contains(event.target) ||
        event.target.closest('input,textarea,select') ||
        (event.key === ' ' && event.target.closest('button,a,summary'))) return;
    if (!document.body.dispatchEvent(new KeyboardEvent('keydown',event))) event.preventDefault();
  },options);
  function syncControls() {
    if (remotePicker.length !== picker.length) {
      remotePicker.replaceChildren(...Array.from(picker.options,option => option.cloneNode(true)));
    }
    remotePicker.value = local('page-number').value = picker.value;
    remotePicker.disabled = picker.disabled;
    local('presenter-back').disabled = byId('back').disabled;
    local('presenter-next').disabled = byId('next').disabled;
  }
  const timing = local('presenter-controls').querySelector('.presenter-timing');
  const footer = stage.querySelector('footer .clock-pair');
  function syncTime() {
    for (const name of ['talk-clock','page-budget']) {
      const source = footer.querySelector('.' + name), copy = timing.querySelector('.' + name);
      copy.textContent = source.textContent;
      copy.className = source.className;
    }
  }
  const clockObserver = new MutationObserver(syncTime);
  clockObserver.observe(footer,{childList:true,subtree:true,attributes:true});
  const mirrored = surface.querySelector('main');
  function fit() {
    const scale = Math.min(frame.clientWidth / mirrored.offsetWidth,frame.clientHeight / mirrored.offsetHeight);
    surface.style.transform = 'translate(-50%,-50%) scale(' + scale + ')';
    layoutClock(doc);
  }
  const resize = new win.ResizeObserver(fit);
  resize.observe(frame);
  resize.observe(mirrored);
  fit();
  syncTime();
  syncSizes();
  syncControls();
  return {
    syncControls,
    showPage(page,last) {
      let needsPreviews = false;
      cards.forEach((card,i) => {
        const index = page + i + 1, exists = page >= 0 && index <= last;
        card.querySelector('figcaption span').textContent = exists ? String(index + 1) : '';
        const slide = exists && getPreparedPreview(index);
        if (slide) {
          card.querySelector('.thumbnail').dataset.message = '';
          thumbs[i].show(slide);
          return;
        }
        card.querySelector('.thumbnail').dataset.message = exists ? '読み込み中' : '次のスライドはありません';
        thumbs[i].clear();
        if (exists) needsPreviews = true;
      });
      if (needsPreviews) requestPreviews();
    },
    preview(slot,slide) {
      cards[slot].querySelector('.thumbnail').dataset.message = '';
      thumbs[slot].show(slide);
    },
    previewFailed() {
      for (const card of cards) {
        const host = card.querySelector('.thumbnail');
        if (host.dataset.message === '読み込み中') host.dataset.message = 'プレビューを表示できません';
      }
    },
    close() {
      events.abort();
      resize.disconnect();
      clockObserver.disconnect();
      disconnect();
      for (const thumb of thumbs) thumb.close();
    }
  };
}

export function mountPresenter({requestPreviews,closePreviews,getPreparedPreview,layoutClock}) {
  const stage = document.querySelector('main'), error = byId('presenter-error');
  let speaker, panel, displays, closeCheck, opening = false;
  let page = -1, last = -1;
  let previewTask;

  function cancelPreview() {
    previewTask?.abort();
    previewTask = null;
  }

  function schedulePreview(paint) {
    speaker.scheduler.postTask(paint,{priority:'background',signal:previewTask.signal})
      .catch(error => { if (error.name !== 'AbortError') console.error(error); });
  }

  function showPage(index,end) {
    cancelPreview();
    page = index;
    last = end;
    if (!panel) return;
    if (page < 0) { panel.showPage(page,last); return; }
    // Paint thumbnails outside the projection's page-change handler. A new
    // navigation discards the pending update before it touches either frame.
    previewTask = new AbortController();
    schedulePreview(() => panel.showPage(index,end));
  }
  function stop() {
    cancelPreview();
    closePreviews();
    clearInterval(closeCheck);
    const win = speaker;
    speaker = null;
    panel?.close();
    panel = null;
    document.body.classList.remove('audience');
    if (win && !win.closed) win.close();
    if (document.fullscreenElement) document.exitFullscreen().catch(() => {});
  }
  async function open() {
    if (opening) return;
    if (speaker && !speaker.closed) { speaker.focus(); return; }
    if (speaker) stop();
    opening = true;
    error.hidden = true;
    try {
      if (!window.getScreenDetails) throw Error('このブラウザでは外部画面を指定できません。Chromeで本番スライドを開いてください。');
      try { displays ??= await window.getScreenDetails(); }
      catch { throw Error('ブラウザで画面の使用を許可して、もう一度「発表者モード」を押してください。'); }
      const screens = displays.screens;
      const mac = screens.find(s => s.isInternal) ?? displays.currentScreen;
      const projector = screens.find(s => s !== mac && !s.isInternal);
      if (!projector) throw Error('外部モニタを接続して、Macのディスプレイ設定で「拡張ディスプレイ」を選んでください。');

      // Fullscreen must be the first activation-consuming operation. Chrome
      // permits opening a window on the other screen after this request.
      document.querySelector('details.tools').open = false;
      await document.documentElement.requestFullscreen({screen:projector});
      document.body.classList.add('audience');
      const url = new URL(location.href);
      url.hash = '';
      url.searchParams.set('deck','presenter');
      const bounds = ['left='+mac.availLeft,'top='+mac.availTop,'width='+mac.availWidth,'height='+mac.availHeight];
      speaker = window.open(url,'_blank','popup,'+bounds.join(','));
      if (!speaker) throw Error('MacBookに発表者画面を開けませんでした。このサイトのポップアップを許可してください。');
      closeCheck = setInterval(() => { if (speaker?.closed) stop(); },400);
    } catch (reason) {
      stop();
      error.textContent = reason.name === 'TypeError' || reason.name === 'NotAllowedError' ?
        '外部モニタを全画面表示にできませんでした。画面の使用許可を確認してください。' : reason.message;
      error.hidden = false;
    } finally { opening = false; }
  }
  window.addEventListener('message',event => {
    if (!speaker || event.source !== speaker || event.origin !== location.origin || event.data !== 'presenter-ready') return;
    panel?.close();
    panel = dashboard(speaker,{stage,layoutClock,getPreparedPreview,requestPreviews,stop});
    speaker.addEventListener('pagehide',stop,{once:true});
    showPage(page,last);
  });
  document.addEventListener('fullscreenchange',() => {
    if (!document.fullscreenElement && speaker) stop();
  });
  window.addEventListener('pagehide',() => { if (speaker) stop(); });
  byId('open-presenter').onclick = open;
  return {
    showPage,cancelPreview,
    previewFailed() { panel?.previewFailed(); },
    syncControls() { panel?.syncControls(); },
    preview(current,index,render) {
      const slot = index - page - 1;
      if (previewTask && current === page && index <= last && (slot === 0 || slot === 1)) {
        schedulePreview(() => panel.preview(slot,render()));
      }
    }
  };
}
