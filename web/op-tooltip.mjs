import {opName} from './op-name.mjs';
import {explainOp} from './op-guide.mjs';

function element(tag, text, cls) {
  const node=document.createElement(tag);
  node.textContent=text;
  if (cls) node.className=cls;
  return node;
}

export function attachOpTooltip(host, state, request) {
  const tip=element('aside','','op-tooltip');
  tip.id='op-tooltip';
  tip.setAttribute('role','tooltip');
  tip.hidden=true;
  document.body.append(tip);
  let anchor=null, key=null, ticket=0, closeTimer, frame, content;
  function hide() {
    clearTimeout(closeTimer);
    anchor?.removeAttribute('aria-describedby');
    anchor=null;
    key=null;
    ticket++;
    tip.hidden=true;
  }
  function position() {
    if (!anchor) return;
    const box=anchor.getBoundingClientRect(), list=host.getBoundingClientRect();
    if (!anchor.isConnected || !box.height || box.bottom<=Math.max(0,list.top) || box.top>=Math.min(innerHeight,list.bottom)
      || box.right<=Math.max(0,list.left) || box.left>=Math.min(innerWidth,list.right)) {hide();return;}
    const gap=7, w=tip.offsetWidth, h=tip.offsetHeight;
    let left=box.left, top=box.bottom+gap;
    if (top+h>innerHeight-gap) {
      if (box.top-gap>=h) top=box.top-gap-h;
      else if (box.left>=w+2*gap) {left=box.left-w-gap;top=box.top;}
      else if (box.right+w+2*gap<=innerWidth) {left=box.right+gap;top=box.top;}
    }
    tip.style.left=Math.max(gap,Math.min(left,innerWidth-w-gap))+'px';
    tip.style.top=Math.max(gap,Math.min(top,innerHeight-h-gap))+'px';
  }
  function show(button) {
    clearTimeout(closeTimer);
    const {result,job}=state();
    const op=result?.ops.find(o=>o.id===Number(button.dataset.opId) && o.unit===Number(button.dataset.unit));
    if (!op) {hide();return;}
    const paused=result.status==='paused' && result.pauseReason==='op' && result.activeOp?.id===op.id && result.activeOp.unit===op.unit;
    const newKey=[job,op.unit,op.id,op.kind,op.flags,op.operand,op.child,op.aux,paused?result.tstates:result.latestCompiledOp?result.tstates:'tree'].join('/');
    if (button!==anchor) anchor?.removeAttribute('aria-describedby');
    anchor=button;
    anchor.setAttribute('aria-describedby',tip.id);
    if (key===newKey) {position();return;}
    key=newKey;
    const name=opName(op);
    const head=element('header','');
    head.append(element('strong',name),element('small','#'+op.id+(op.line?' · '+op.line+' 行目':'')));
    content=element('div','');
    tip.replaceChildren(head,element('p',explainOp(name,op.flags)),content);
    tip.hidden=false;
    position();
    request(++ticket,op,paused?result.tstates:null);
  }
  function reply(received, detail) {
    if (!anchor || ticket!==received) return;
    content.replaceChildren();
    function rows(title, values) {
      if (!values.length) return;
      if (title) content.append(element('h4',title));
      const dl=element('dl','');
      for (const [label,value] of values) dl.append(element('dt',label),element('dd',value));
      content.append(dl);
    }
    if (!detail) content.append(element('p','この時点の値は読み取れません。'));
    else {
      rows('',detail.fields);
      if (detail.inputs.length) rows('実行直前の値',detail.inputs);
      else if (detail.expressions.length) {
        content.append(element('h4','このOPに含まれる式'));
        const ul=element('ul','');
        for (const expr of detail.expressions) ul.append(element('li',expr));
        content.append(ul);
      }
    }
    position();
  }
  const row=node=>node?.closest?.('.op-node');
  host.addEventListener('pointerover',e=>{const button=row(e.target);if(button)show(button);});
  host.addEventListener('focusin',e=>{const button=row(e.target);if(button)show(button);});
  function leave(e) {
    if (tip.contains(e.relatedTarget) || (anchor && anchor.contains(e.relatedTarget))) return;
    clearTimeout(closeTimer);
    closeTimer=setTimeout(hide,150);
  }
  host.addEventListener('pointerout',e=>{if(row(e.target))leave(e);});
  host.addEventListener('focusout',leave);
  tip.addEventListener('pointerenter',()=>clearTimeout(closeTimer));
  tip.addEventListener('pointerleave',leave);
  document.addEventListener('keydown',e=>{if (e.key==='Escape' && anchor) hide();});
  function sync() {
    if (anchor && host.contains(anchor)) show(anchor);
    else if (anchor) hide();
  }
  function afterScroll() {
    if (!anchor || frame) return;
    frame=requestAnimationFrame(()=>{frame=0;position();});
  }
  window.addEventListener('scroll',afterScroll,true);
  window.addEventListener('resize',afterScroll);
  return {sync,hide,reply};
}
