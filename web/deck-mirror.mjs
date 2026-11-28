export function mirrorProjection(stage, surface, layoutClock) {
  const doc = surface.ownerDocument;
  const presenter = doc.defaultView;
  const originals = new WeakMap();
  const copies = new WeakMap();
  const listeners = new AbortController();
  const observer = new MutationObserver(records => {
    if (presenter.closed) return;
    const parents = new Set();
    for (const record of records) {
      const source = record.target, copy = copies.get(source);
      if (!copy) continue;
      if (record.type === 'childList') parents.add(source);
      if (record.type === 'characterData') copy.data = source.data;
      if (record.type === 'attributes') {
        const name = record.attributeName;
        if (name === 'open' && source.localName === 'dialog') syncDialog(source,copy);
        else if (name === 'style') copy.style.cssText = source.style.cssText;
        else if (source.hasAttribute(name)) copy.setAttribute(name, source.getAttribute(name));
        else copy.removeAttribute(name);
        syncValue(source);
      }
    }
    for (const source of parents) {
      const copy = copies.get(source);
      if (!copy.isConnected) continue;
      if (source instanceof ShadowRoot) syncSheets(source,copy);
      copy.replaceChildren(...Array.from(source.childNodes, copyNode).filter(Boolean));
    }
    if (parents.has(screen) || parents.has(document.getElementById('inline-talk-time'))) layoutClock(doc);
  });
  const screen = stage.querySelector('.screen');
  const options = {subtree:true,childList:true,attributes:true,characterData:true};
  const sheets = new WeakMap();
  function syncSheets(root, copy) {
    if (sheets.get(root) === root.adoptedStyleSheets[0]) return;
    copy.adoptedStyleSheets = Array.from(root.adoptedStyleSheets, sheet => {
      const local = new presenter.CSSStyleSheet();
      local.replaceSync(Array.from(sheet.cssRules, rule => rule.cssText).join('\n'));
      return local;
    });
    sheets.set(root,root.adoptedStyleSheets[0]);
  }
  function syncValue(source) {
    const copy = copies.get(source);
    if (copy && /^(INPUT|SELECT|TEXTAREA)$/.test(source.tagName) && copy.value !== source.value) copy.value = source.value;
  }
  function syncDialog(source,copy) {
    if (!copy.isConnected) return;
    if (source.open && !copy.open) copy.showModal();
    if (!source.open && copy.open) copy.close();
    if (source.open) {
      for (const input of source.querySelectorAll('textarea,input,select')) syncValue(input);
    }
  }
  function watch(root) {
    observer.observe(root,options);
    const events = {capture:true,signal:listeners.signal};
    root.addEventListener('input',event => syncValue(event.target),events);
    root.addEventListener('change',() => queueMicrotask(() => {
      for (const input of root.querySelectorAll('input,select,textarea')) syncValue(input);
    }),events);
    root.addEventListener('scroll',({target}) => {
      const copy = copies.get(target);
      if (copy) { copy.scrollTop = target.scrollTop; copy.scrollLeft = target.scrollLeft; }
    },events);
  }
  function copyNode(source) {
    if (copies.has(source)) return copies.get(source);
    // Each display computes the clock arrow in its own coordinate system.
    if (source.id === 'clock-arrow') return doc.importNode(source,true);
    const copy = doc.importNode(source,false);
    copies.set(source,copy);
    if (source.nodeType !== Node.ELEMENT_NODE) return copy;
    originals.set(copy,source);
    if (source.localName === 'dialog') copy.removeAttribute('open');
    copy.append(...Array.from(source.childNodes,copyNode));
    syncValue(source);
    if (source.shadowRoot) {
      const shadow = source.shadowRoot;
      const local = copy.attachShadow({mode:'open'});
      copies.set(shadow,local);
      syncSheets(shadow,local);
      local.append(...Array.from(shadow.childNodes,copyNode));
      watch(shadow);
      forwardControls(local);
    }
    return copy;
  }
  // The projector's document owns all event handlers and the running Z80.
  // Forward actions from the matching control in the presenter's window.
  function forwardControls(root) {
    const options = {signal:listeners.signal};
    root.addEventListener('click',event => {
      const button = event.target.closest('button,summary');
      const source = originals.get(button);
      if (!source) return;
      event.preventDefault();
      source.click();
    },options);
    for (const type of ['input','change']) {
      root.addEventListener(type,event => {
        const input = event.target;
        const source = originals.get(input);
        if (!source || !input.matches('input,select,textarea')) return;
        source.value = input.value;
        source.dispatchEvent(new Event(type,{bubbles:true,composed:true}));
      },options);
    }
    root.addEventListener('keydown',event => {
      if (event.defaultPrevented || event.composedPath()[0] !== event.target) return;
      const source = originals.get(event.target);
      if (source && !source.dispatchEvent(new KeyboardEvent('keydown',event))) event.preventDefault();
    },options);
    root.addEventListener('cancel',event => {
      const source = originals.get(event.target);
      if (source?.open) { event.preventDefault(); source.close('cancel'); }
    },{...options,capture:true});
  }
  const main = copyNode(stage);
  surface.replaceChildren(main);
  forwardControls(main);
  for (const dialog of stage.querySelectorAll('dialog')) syncDialog(dialog,copies.get(dialog));
  watch(stage);
  const layout = () => layoutClock(doc);
  const resize = new presenter.ResizeObserver(layout);
  resize.observe(doc.querySelector('.screen'));
  resize.observe(doc.querySelector('footer .talk-clock'));
  presenter.addEventListener('resize',layout,{signal:listeners.signal});
  presenter.addEventListener('scroll',layout,{signal:listeners.signal});
  layout();
  return () => {
    resize.disconnect();
    observer.disconnect();
    listeners.abort();
  };
}
