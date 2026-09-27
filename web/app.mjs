const $ = id => document.getElementById(id);
const text = (id, value) => { $(id).textContent = value; };
const number = value => Number(value ?? 0).toLocaleString('en-US');
const hex = value => Number.isInteger(value) ? value.toString(16).toUpperCase().padStart(4, '0') : '—';
const el = (tag, content, className) => { const node = document.createElement(tag); if (content !== undefined) node.textContent = content; if (className) node.className = className; return node; };
const worker = new Worker(new URL('./worker.js', import.meta.url), { type: 'module' });
const labels = { ready: '実行できます', running: '実行中', paused: '一時停止', normal: '正常終了',
  abnormal: 'ランタイムエラー', stopped: 'ユーザー停止', timeout: '実行上限で停止',
  'machine-fault': '機械の接続エラー', 'halt-without-exit': '終了通知なしで停止', error: '準備エラー' };
const phases = { 0: '待機', 4: 'ソースの解析', 1: '実行の準備', 2: 'OP の実行', 3: '終了' };
let ready = false, job = 0, result = null, status = 'loading', metadata, selectedOp = 0, treeKey = '', renderedLine = null;
const samples = {
  hello: "print 'Hello', \" from Z80 Perl!\\n\";\nprint 'lexer -> parser -> OP tree -> runops', \"\\n\"\n",
  steps: "print 'first', \"\\n\";\nprint 'second', \"\\n\";\nprint 'third', \"\\n\";\n",
  error: "print 'This must not be printed';\nmy ;\n",
  escape: String.raw`print 'single: \n stays as two bytes', "\n";
print "double: a\tb\nc\n";
print "escaped: \$value and \@array\n";
` };
$('source').value = samples.hello;

function controls() {
  const active = status === 'running', paused = status === 'paused', locked = active || paused;
  $('run').disabled = !ready || active;
  $('run').textContent = paused ? '▶ 続ける' : result ? '▶ 再実行' : '▶ 実行';
  $('compile').disabled = !ready || locked;
  $('step').disabled = !ready || active;
  $('pause').disabled = !active;
  $('stop').disabled = !locked;
  $('reset').disabled = !ready;
  $('export').disabled = !result;
  $('sample').disabled = locked || !ready;
  $('source').readOnly = locked || !ready;
  text('status', status === 'abnormal' && !result?.compiled ? '解析エラー' : status === 'abnormal' && ['M6','M8','M9','M10','M11','M12','M13','M14','M15','M16','M17','M18','M19','M20'].includes(metadata?.stage) && result?.exitCode === metadata?.symbols?.E_DIE ? 'die による異常終了' : labels[status] ?? '読み込み中');
  $('status-dot').className = 'status-dot ' + status;
  text('status-detail', status === 'loading' ? 'ランタイムを準備しています' :
    status === 'error' ? 'エラーの内容を確認してください' :
    result?.pauseReason === 'compiled' ? '解析完了。まだ OP は実行していません' :
    result?.pauseReason === 'op' ? `OP #${result.currentOp} の実行直前` :
    status === 'paused' ? '現在の CPU 状態から再開できます' :
    status === 'running' ? `${phases[result?.phase ?? 0]} · Web Worker` :
    status === 'timeout' ? '20,000,000 T-state の上限に達しました' :
    status === 'stopped' ? 'ホスト側から停止しました' :
    result ? `終了通知 ${result.exitCode ?? 'なし'} · ${number(result.tstates)} T-state` : metadata?.stage === 'M20' ? 'map・grep・sort と要素の共有' : metadata?.stage === 'M19' ? '文字列の長さ・検索・切り出し・結合' : metadata?.stage === 'M18' ? 'References, shared values and nested containers' : metadata?.stage === 'M17' ? 'Hashes, keys and shared values' : metadata?.stage === 'M16' ? 'Foreach, modifiers and loop control' : metadata?.stage === 'M15' ? 'Arguments, aliases and call contexts' : metadata?.stage === 'M14' ? 'Lists, arrays and captured elements' : metadata?.stage === 'M13' ? 'Scalar expressions and short circuits' : metadata?.stage === 'M12' ? 'Closures and captured values' : metadata?.stage === 'M11' ? '名前付き sub・再帰・戻り値と呼び出しフレームを観測' : metadata?.stage === 'M10' ? '連結・変数展開・引用構文・print の戻り値に対応' : metadata?.stage === 'M9' ? 'SV の所有権・参照数・再利用を観測' : metadata?.stage === 'M8' ? '複数変数の算術式・条件式に対応' : ['M6','M8','M9','M10','M11','M12','M13','M14','M15','M16','M17','M18','M19','M20'].includes(metadata?.stage) ? 'warn は継続、die は異常終了' : metadata?.stage === 'M5' ? 'while・条件分岐と反復ごとの変数初期化に対応' : metadata?.stage === 'M4' ? 'if・elsif・else とレキシカルブロックに対応' : metadata?.stage === 'M3' ? '変数・undef・16ビット四則演算・増減に対応' : '文字列・print・複数文に対応');
  text('control-note', paused ? '「次の OP」は次の開始通知まで進みます。ソースの編集はリセット後にできます。' :
    '「解析まで」で木を作り、「次の OP」で実行を追えます。');
}
function sourceInfo() {
  const size = new TextEncoder().encode($('source').value).length;
  text('source-size', `${number(size)} / 4,096 bytes${size > 4096 ? ' · 容量超過' : ''}`);
  $('source-size').classList.toggle('over-limit', size > 4096);
  const line = result?.currentLine ?? 0;
  const length = $('source').value.split('\n').length;
  if (renderedLine !== `${line}:${length}`) {
    const fragment = document.createDocumentFragment();
    for (let n = 1; n <= length; n++) fragment.append(el('span', n, n === line ? 'active-line' : ''));
    $('line-numbers').replaceChildren(fragment); renderedLine = `${line}:${length}`;
    if (line && ['running', 'paused'].includes(status)) {
      const top = 18 + (line - 1) * 24, editor = $('source');
      if (top < editor.scrollTop || top + 24 > editor.scrollTop + editor.clientHeight) {
        editor.scrollTop = Math.max(0, top - editor.clientHeight / 3);
      }
    }
  }
  $('line-numbers').scrollTop = $('source').scrollTop;
  text('source-position', line ? `行 ${line} / ${length}` : 'ASCII / Perl subset');
}
function clear() {
  job++; worker.postMessage({ type: 'reset', job });
  result = null; status = ready ? 'ready' : 'loading'; selectedOp = 0; treeKey = ''; renderedLine = null;
  $('error').hidden = true;
  render();
}
function execute(mode) {
  if (!ready || status === 'running') return;
  $('error').hidden = true;
  if (status === 'paused' && mode !== 'compile') worker.postMessage({ type: 'resume', job, mode });
  else {
    job++; result = null; selectedOp = 0; treeKey = '';
    worker.postMessage({ type: 'new', job, source: $('source').value, mode });
  }
  status = 'running'; controls();
}
$('run').addEventListener('click', () => execute('run'));
$('compile').addEventListener('click', () => execute('compile'));
$('step').addEventListener('click', () => execute('op'));
$('pause').addEventListener('click', () => worker.postMessage({ type: 'pause', job }));
$('stop').addEventListener('click', () => worker.postMessage({ type: 'stop', job }));
$('reset').addEventListener('click', clear);
$('sample').addEventListener('change', () => { $('source').value = samples[$('sample').value]; clear(); });
$('source').addEventListener('input', () => { if (result) clear(); sourceInfo(); });
$('source').addEventListener('scroll', () => { $('line-numbers').scrollTop = $('source').scrollTop; });
document.addEventListener('keydown', event => {
  if ((event.metaKey || event.ctrlKey) && event.key === 'Enter') { event.preventDefault(); execute('run'); }
});
function selectTab(button) {
  for (const tab of document.querySelectorAll('[data-view]')) {
    const active = tab === button;
    tab.setAttribute('aria-selected', active); tab.tabIndex = active ? 0 : -1;
    $(tab.dataset.view).hidden = !active;
  }
}
const tabs = [...document.querySelectorAll('[data-view]')];
for (const [i, button] of tabs.entries()) {
  button.addEventListener('click', () => selectTab(button));
  button.addEventListener('keydown', event => {
    if (!['ArrowLeft', 'ArrowRight', 'Home', 'End'].includes(event.key)) return;
    event.preventDefault();
    const n = event.key === 'Home' ? 0 : event.key === 'End' ? tabs.length - 1 : (i + (event.key === 'ArrowLeft' ? -1 : 1) + tabs.length) % tabs.length;
    selectTab(tabs[n]); tabs[n].focus();
  });
}
function pickOp(id) { selectedOp = id; treeKey = ''; renderTree(); renderDetail(); }
$('op-tree').addEventListener('click', event => { const button = event.target.closest('[data-op]'); if (button) pickOp(Number(button.dataset.op)); });
$('execution-order').addEventListener('click', event => { const button = event.target.closest('[data-op]'); if (button) pickOp(Number(button.dataset.op)); });
const decode = new TextDecoder();
const opNames = ['?', 'CONST', 'PRINT', 'PADSV', 'GVSV', 'DECLARE', 'SASSIGN', 'ADD', 'SUBTRACT', 'MULTIPLY', 'DIVIDE', 'POSITIVE', 'NEGATE', 'INC', 'DEC', 'ENTER', 'LEAVE', 'EQ', 'NE', 'LT', 'LE', 'GT', 'GE', 'COND_EXPR', 'NULL', 'WARN', 'DIE', 'CONCAT', 'INTERPOLATE', 'DISCARD', 'ENTERSUB', 'RETURN', 'LEAVESUB', 'ANONCODE', 'CALLREF', 'AND', 'OR', 'DOR', 'NOT', 'DEFINED', 'NCMP', 'SEQ', 'SNE', 'SLT', 'SLE', 'SGT', 'SGE', 'SCMP', 'SELECT', 'JOIN', 'AV', 'AELEM', 'ALAST', 'MARK', 'LIST', 'AVREF', 'LVALUE', 'STORE', 'LASSIGN', 'FREEZE', 'APUSH', 'APOP', 'DUP', 'SCALAR', 'WANTARRAY', 'LOOP_ENTER', 'ITER', 'LOOP_EXIT', 'LOOP_CONTROL', 'HV', 'HELEM', 'HVREF', 'KEYS', 'VALUES', 'EXISTS', 'DELETE', 'RV2SV', 'RV2AV', 'RV2HV', 'REFGEN', 'ANONAV', 'ANONHV', 'REF', 'AELEM_REF', 'HELEM_REF', 'CODEREF', 'EXISTS_REF', 'DELETE_REF', 'LENGTH', 'INDEX', 'SUBSTR', 'STRING_JOIN', 'LIST_ENTER', 'LIST_STEP', 'LIST_CAPTURE'];
const opName = op => opNames[op?.kind] ?? '?';
function valueText(sv) { return !sv ? '—' : sv.tag === 0 ? 'undef' : sv.tag === 1 ? (sv.booleanFalse ? 'false (数値0 / 文字列空)' : String(sv.integer)) : sv.tag === 8 ? `RV → SV #${sv.address}` : sv.tag === 7 ? `遅延要素 HV #${sv.address}[key SV #${sv.length}]` : sv.tag === 6 ? `HV(${sv.length/2} entries)` : sv.tag === 5 ? `遅延要素 AV #${sv.address}[${sv.length<<16>>16}]` : sv.tag === 4 ? `AV(${sv.length} elements)` : sv.tag === 3 ? `CODE(0x${hex(sv.address)})` : JSON.stringify(decode.decode(Uint8Array.from(sv.bytes))); }
function svText(id) {
  return valueText([...(result?.svs ?? []), ...(result?.dynamicSVs ?? []), ...(result?.undef ? [result.undef] : []), ...(result?.pads ?? []).map(p=>p.value),
    ...(result?.globals ?? []).map(p=>p.value), ...(result?.temporaries ?? [])].find(v=>v.id===id));
}
function opPreview(op) {
  if(op.kind===92) return `${['map','grep','sort'][op.flags&3]} · ${op.flags&32?'呼び出し元の文脈':op.flags&64?'list':op.flags&16?'void':'scalar'} · binding #${op.operand}`;
  if(op.kind===93) return `ブロック #${op.child} / 完了後 #${op.next}`;
  if(op.kind===94) return 'ブロックの結果を保持';
  if ([50,51,52,55,56].includes(op.kind)) {
    const binding = [...(result?.pads ?? []), ...(result?.globals ?? [])].find(b=>b.bindingId===op.operand);
    return `${op.operand === metadata?.symbols?.ARG_BINDING ? '@_' : binding?.name ?? '?'} binding #${op.operand} · ${op.context ?? 'scalar'}${op.kind===51 && (op.flags&1) ? ' · 書き込み対象' : ''}${op.kind===51 && (op.flags&2) ? ' · 引数（要素作成を遅延）' : ''}`;
  }
  if (op.kind===53) return '現在の値スタック位置をリストの始点として保存';
  if (op.kind===54) return `${op.context} 文脈でリストを評価`;
  if (op.kind===58) return `右辺の保存値を左辺へ代入 · ${op.context}`;
  if (op.kind===59) return '左辺の評価前に右辺の値をコピーして保持';
  if (op.kind===60) return op.flags&1 ? 'unshift: 配列の先頭へ追加' : 'push: 配列の末尾へ追加';
  if (op.kind===61) return op.flags&1 ? 'shift: 配列の先頭を取り出す' : 'pop: 配列の末尾を取り出す';
  if ([2,25,26].includes(op.kind) && (op.flags&16)) return 'リストの始点から現在位置までを出力';
  if (op.kind === 35) return `真: 右辺 #${op.next} / 偽: 左辺を残して #${op.operand}`;
  if (op.kind === 36) return `偽: 右辺 #${op.next} / 真: 左辺を残して #${op.operand}`;
  if (op.kind === 37) return `undef: 右辺 #${op.next} / defined: 左辺を残して #${op.operand}`;
  if (op.kind === 48) return `真: #${op.next} / 偽: #${op.operand} · 選んだ式の値を返す`;
  if (op.kind === 49) return '式の合流先 · 値スタックを保って次へ';
  if (op.kind === 65) return op.flags&1 ? `反復変数 binding #${op.operand} を退避 · ITER #${op.reserved}` : op.flags&4 ? '裸ブロックの制御先を保存' : '条件ループの制御先を保存';
  if (op.kind === 66) return `次の要素: 本体 #${op.child} / 終了: #${op.next}`;
  if (op.kind === 67) return '反復変数を復元し、反復リストとフレームを解放';
  if ([69,70,71,72,73,74,75].includes(op.kind)) { const binding=[...(result?.pads??[]),...(result?.globals??[])].find(p=>p.bindingId===op.operand); return `${binding?.name??'%?'} binding #${op.operand} · ${op.context??'scalar'}`; }
  if (op.kind === 68) return ['last: ループを抜ける','next: 次の反復へ','redo: 同じ反復の本体へ'][op.flags] ?? '?';
  if (op.kind === 64) return '現在の呼び出しの文脈: listは真、scalarは偽、voidはundef';
  if (op.kind === 33) return `匿名定義 #${op.operand} の現在の捕捉を保持してコード値を生成`;
  if (op.kind === 34) return `値スタック上のコード参照を呼び出す / 復帰 #${op.next} · ${['scalar','void','caller の文脈','list','caller がlistならlist'][op.flags] ?? '?'}`;
  if (op.kind === 30) {
    const f = result?.functions?.find(f=>f.id===op.operand);
    return `${f?.name ?? '?'}() → #${f?.entry ?? 0} / 復帰 #${op.next} · ${['scalar','void','caller の文脈','list','caller がlistならlist'][op.flags] ?? '?'}`;
  }
  if (op.kind === 31) return op.flags & 1 ? '値を返して呼び出し元へ' : 'scalarではundef、listでは空で呼び出し元へ';
  if (op.kind === 32) return '最後の文の値を返して呼び出し元へ';
  if ([13,14].includes(op.kind) && (op.flags&8)) return '値スタックに保持した保存先を更新';
  if (['M9','M10','M11','M12','M13','M14','M15','M16','M17','M18','M19','M20'].includes(metadata?.stage) && [3,4,5,6,13,14].includes(op.kind)) {
    const binding = [...(result?.pads ?? []), ...(result?.globals ?? [])].find(b=>b.bindingId===op.operand);
    return `binding #${op.operand} ${binding?.name ?? ''} → ${binding?.value.id ? `SV #${binding.value.id} = ${valueText(binding.value)} · refs ${binding.value.refcount}` : 'SV 未確保'}`;
  } if (op.kind === 23) return `真 → #${op.trueNext} / 偽 → #${op.falseNext}`; return [1,3,4,5,6,13,14].includes(op.kind) ? `SV #${op.operand} = ${svText(op.operand)}` : [2,25,26].includes(op.kind) ? `${op.operand} arguments` : [15,16].includes(op.kind) ? `scope ${op.operand}` : ''; }
function emptyTree(message = '解析すると、Z80 が生成した木がここに現れます。') {
  const box = el('div', undefined, 'empty-state');
  box.append(el('span', '⌘', 'empty-glyph'), el('strong', 'ソースから木をつくる'), el('p', message));
  $('op-tree').replaceChildren(box); text('execution-order', '—');
}
function renderTree() {
  if (!result?.compiled) { emptyTree(result?.status === 'abnormal' ? '解析で停止しました。OP は実行していません。' : undefined); return; }
  const key = JSON.stringify([result.ops, result.currentOp, status, selectedOp, result.pads, result.globals, result.functions, result.units]);
  if (key === treeKey) return;
  treeKey = key;
  const scroll = $('op-tree').scrollTop, ops = new Map(result.ops.map(op => [op.id, op]));
  const current = ['running', 'paused'].includes(status) ? result.currentOp : 0;
  const visited = new Set();
  function siblings(first) {
    const list = el('ul', undefined, 'tree-list');
    let id = first;
    while (id && ops.has(id) && !visited.has(id)) {
      visited.add(id); const op = ops.get(id);
      const item = el('li'), button = el('button', undefined, `op-node ${op.kind === 2 ? 'print' : ''}${current === id ? ' current' : ''}${selectedOp === id ? ' selected' : ''}`);
      button.dataset.op = id;
      button.setAttribute('aria-label', `OP ${id} ${opName(op)} 行 ${op.line}`);
      const preview = opPreview(op);
      button.title = preview;
      button.append(el('span', `#${id}`, 'op-id'), el('span', opName(op), 'op-name'),
        el('span', preview, 'op-preview'), el('span', `L${op.line}`, 'line-label'));
      item.append(button); if (op.child) item.append(siblings(op.child)); list.append(item); id = op.sibling;
    }
    return list;
  }
  const trees = document.createDocumentFragment();
  if (result.root) trees.append(siblings(result.root));
  for (const f of result.units ?? result.functions ?? []) {
    if (!f.root) continue;
    trees.append(el('h3', `${f.anonymous ? "匿名 sub #"+f.id : "sub "+(f.name ?? "旧定義 #"+f.id)} · 入口 #${f.entry}`, 'view-caption'), siblings(f.root));
  }
  if (trees.childNodes.length) $('op-tree').replaceChildren(trees);
  else emptyTree('解析が完了しました。実行する文はありません。');
  $('op-tree').scrollTop = scroll;
  const activeNode = $('op-tree').querySelector('.current');
  if (activeNode && !selectedOp) {
    const box = $('op-tree').getBoundingClientRect(), node = activeNode.getBoundingClientRect();
    if (node.top < box.top || node.bottom > box.bottom) $('op-tree').scrollTop += node.top - box.top - 20;
  }
  text('edge-label', ['M4','M5','M6','M8','M9','M10','M11','M12','M13','M14','M15','M16','M17','M18','M19','M20'].includes(metadata?.stage) ? '分岐先 · 詳細は OP を選択' : 'NEXT · 実行順');
  if (['M4','M5','M6','M8','M9','M10','M11','M12','M13','M14','M15','M16','M17','M18','M19','M20'].includes(metadata?.stage)) {
    const fragment = document.createDocumentFragment();
    fragment.append(el('span', `入口 #${result.entry}`));
    for (const op of result.ops.filter(op=>[23,35,36,37,48,65,66,67,68].includes(op.kind))) {
      const button = el('button', `#${op.id} ${opName(op)}: ${opPreview(op)}`, op.id === current ? 'current' : '');
      button.dataset.op=op.id; fragment.append(button);
    }
    if (['M5','M6','M8','M9','M10','M11','M12','M13','M14','M15','M16','M17','M18','M19','M20'].includes(metadata.stage)) {
      for (const op of result.ops.filter(op=>op.kind===16)) {
        const button = el('button', `#${op.id} LEAVE → #${op.next}`, op.id === current ? 'current' : '');
        button.dataset.op=op.id; fragment.append(button);
      }
    }
    for (const op of result.ops.filter(op=>op.kind===30||op.kind===34)) {
      const button = el('button', `#${op.id}: ${opPreview(op)}`, op.id === current ? 'current' : '');
      button.dataset.op=op.id; fragment.append(button);
    }
    $('execution-order').replaceChildren(fragment);
    return;
  }
  const order = document.createDocumentFragment(), seen = new Set();
  let id = result.entry;
  while (id && ops.has(id) && !seen.has(id)) {
    seen.add(id);
    if (seen.size > 1) order.append(el('span', '→'));
    const button = el('button', `#${id}`, id === current ? 'current' : ''); button.dataset.op = id;
    order.append(button); id = ops.get(id).next;
  }
  $('execution-order').replaceChildren(order); if (!seen.size) text('execution-order', '—');
}
function renderDetail() {
  const op = result?.compiled && result.ops.find(op => op.id === (selectedOp || result.currentOp || result.root));
  text('op-detail', op ? `#${op.id} ${opName(op)} · line ${op.line} · handler ${hex(op.handler)}\nchild #${op.child} / sibling #${op.sibling} / next #${op.next}\n${opPreview(op)}` : 'ノードを選ぶと、接続先と値を表示します。');
}
function rows(id, records, activeIndex = -1) {
  const fragment = document.createDocumentFragment();
  records.forEach((fields, i) => { const tr = el('tr', undefined, i === activeIndex ? 'active' : ''); for (const field of fields) tr.append(el('td', field)); fragment.append(tr); });
  $(id).replaceChildren(fragment);
}
function render() {
  controls(); sourceInfo();
  const r = result;
  for (const channel of ['stdout', 'stderr']) {
    if ($(channel).textContent !== (r?.[channel] ?? '')) { text(channel, r?.[channel] ?? ''); $(channel).scrollTop = $(channel).scrollHeight; }
    text(channel + '-count', `${number(r?.[channel + 'ByteCount'])} bytes`);
  }
  text('exit-status', `終了通知 ${r?.exitCode ?? '—'}${r?.status === 'stopped' || r?.status === 'timeout' ? '（ホストによる停止）' : ''}`);
  text('phase-label', phases[r?.phase ?? 0]); text('tstates', number(r?.tstates));
  text('pc', hex(r?.registers.pc)); text('sp', hex(r?.registers.sp)); text('current-op', r?.currentOp ? `#${r.currentOp}` : '—');
  text('op-count', r?.opCount ?? 0); text('token-count', r?.tokens.length ?? 0); text('trace-count', r?.traceCount ?? 0);
  const parserBytes = r?.parserBytes ?? 0, valueBytes = (r?.valueStack.length ?? 0) * 2;
  text('parser-bytes', `${number(parserBytes)} / 2,048 B`); $('parser-meter').value = parserBytes;
  text('value-bytes', `${number(valueBytes)} / 2,048 B`); $('value-meter').value = valueBytes;
  text('stack-values', r?.valueStack.length ? r.valueStack.map(id => `#${id}`).join(' → ') + ' ← top' : '空');
  const registerList = document.createDocumentFragment();
  for (const [name, value] of Object.entries(r?.registers ?? {})) if (Number.isInteger(value)) registerList.append(el('span', `${name.toUpperCase()} ${hex(value)}`));
  $('registers').replaceChildren(registerList);
  text('memory-summary', r ? `OP ${r.opCount} / 512 · SV ${r.svCount} / 256 · 定数 ${r.constantBytes} / 4,096 B\n最大使用量: parser ${r.parserHighWaterBytes ?? '—'} B / 値 ${r.valueHighWaterBytes ?? '—'} B / CPU ${r.cpuHighWaterBytes ?? '—'} B` : '実行すると確保量を表示します。');
  $('phase-history').replaceChildren(...(r?.phases ?? []).map(p => el('li', `${phases[p.phase]} · ${number(p.tstates)} T-state`)));
  const tokenNames = Object.fromEntries(Object.entries(metadata?.symbols ?? {}).filter(([k]) => k.startsWith('TOK_')).map(([k,v]) => [v, k.slice(4)]));
  rows('token-rows', (r?.tokens ?? []).slice(-200).map(t => [tokenNames[t.kind] ?? t.kind, t.lexeme || '(EOF)', t.line, t.offset]));
  text('token-note', r?.tokens.length ? `記録 ${r.tokens.length} 件。表示は末尾200件まで。位置は先頭からのバイト数。${r.probesTruncated ? ' 観測保存上限に達したため、以降の token/reduce は未保存です。' : ''}` : 'まだ字句は通知されていません。');
  const trace = r?.trace ?? [];
  rows('trace-rows', trace.slice(-200).map((t, i) => [Math.max(0, trace.length - 200) + i + 1,
    `#${t.id} ${opName(r.ops.find(op => op.id === t.id))}`, r.ops.find(op => op.id === t.id)?.line ?? '—', number(t.tstates)]));
  text('trace-note', trace.length ? `開始通知 ${r.traceCount} 回。表示は末尾200件まで。${r.traceTruncated ? '保存上限以後の通知は未保存です。' : ''}` : 'まだ OP は実行されていません。');
  $('variables-panel').hidden = !['M3','M4','M5','M6','M8','M9','M10','M11','M12','M13','M14','M15','M16','M17','M18','M19','M20'].includes(metadata?.stage);
  text('variables-state', r?.pool ? [
    ...(r.marks ? [`リストの区切り: ${r.marks.depth} / ${r.marks.capacity} · 最大 ${r.marks.highWater}`] : []),
    ...(r.hashes?.length ? ['ハッシュとキー・値の所有値', ...r.hashes.flatMap(h=>[`HV #${h.id} · ${h.count} 要素`, ...h.entries.map(e=>`  key SV #${e.keyId}=${svText(e.keyId)} → value SV #${e.valueId}=${svText(e.valueId)}`)])] : []),
    ...(r.references?.length ? r.references.map(v=>`参照 SV #${v.id} (owners=${v.refcount}) → SV #${v.referentId} = ${svText(v.referentId)}`) : []),
    ...(r.hashAliases?.length ? r.hashAliases.map(a=>`遅延参照 SV #${a.id} → HV #${a.hashId} / key SV #${a.keyId}=${svText(a.keyId)}`) : []),
    ...(r.arrays?.length ? ['配列と要素の所有値', ...r.arrays.map(a=>`AV #${a.id} · ${a.length} 要素 · [${a.elements.map(id=>`SV #${id}=${svText(id)}`).join(', ')}]`)] : []),
    `SV プール: 生存 ${r.pool.live} / ${r.pool.capacity} · 空き ${r.pool.free} · 最大 ${r.pool.highWater}`,
    ...(r.heap ? [`PV / コード共用ヒープ: 使用 ${r.heap.used} / ${r.heap.capacity} B · 最大 ${r.heap.highWater} B · 生存 ${r.heap.live}個`,
      ...r.heap.blocks.filter(b=>b.refcount).map(b=>`buffer ${hex(b.payload)}: ${b.size-4} B容量 / 所有数 ${b.refcount}`)] : []),
    '\nLEXICAL PAD', ...r.pads.map(p=>`${p.name} binding #${p.bindingId} scope ${p.scope} → ${p.bound ? `SV #${p.value.id} refs ${p.value.refcount}: ${valueText(p.value)}` : 'SV 未確保'}`),
    '\nMAIN GLOBALS', ...r.globals.map(p=>`${p.name} binding #${p.bindingId} → ${p.materialized ? `SV #${p.value.id} refs ${p.value.refcount}: ${valueText(p.value)}` : '未設定 (undef)'}`),
    '\n現在の pad/global 以外が保持する SV', ...r.temporaries.map(v=>`SV #${v.id} refs ${v.refcount}: ${valueText(v)}`)
  ].join('\n') : r?.pads ? [
    'LEXICAL PAD', ...r.pads.map(p=>`${p.name} #${p.value.id} scope ${p.scope}: ${valueText(p.value)}`),
    '\nMAIN GLOBALS', ...r.globals.map(p=>`${p.name} #${p.value.id}: ${valueText(p.value)}${p.materialized?'':' (未設定)'}`),
    `\n一時値: ${r.temporaries.length} / 256 · 最大 ${r.temporaryHighWater}`,
    ...r.temporaries.map(v=>`#${v.id}: ${valueText(v)}`)
  ].join('\n') : '解析・実行すると変数の値を表示します。');
  $('calls-panel').hidden = !['M11','M12','M13','M14','M15','M16','M17','M18','M19','M20'].includes(metadata?.stage);
  text('calls-state', r?.calls ? [
    `呼び出し: ${r.calls.depth} / ${r.calls.capacity} 段 · 最大 ${r.calls.highWaterBytes} B`,
    `pad 退避: ${r.calls.padBytes} / ${number(metadata.symbols.PAD_SAVE_END-metadata.symbols.PAD_SAVE_BASE)} B · 最大 ${r.calls.padHighWaterBytes} B`,
    ...(r.argumentsId!==undefined ? [`現在の @_ → SV #${r.argumentsId}`, ...(r.arrays??[]).filter(a=>a.id===r.argumentsId).map(a=>`引数: ${a.elements.map(id=>`#${id} ${svText(id)}`).join(" / ")}`), ...(r.aliases??[]).map(a=>`遅延要素 SV #${a.id} → AV #${a.arrayId}[${a.index}]`)] : []),
    `現在の値スタック底: ${hex(r.calls.valueFloor)}`,
    '\n関数表', ...(r.functions ?? []).map(f=>`#${f.id} ${f.name}() · 定義 ${f.unit} · 入口 #${f.entry} / root #${f.root}`),
    '\n呼び出しフレーム（下から上）', ...r.calls.frames.map((f,i)=>`${i+1}. ${f.name}() ${f.code ? "CODE "+hex(f.code)+" · " : ""}${f.context} · 呼出 #${f.callOp} → 復帰 #${f.returnOp} · 外側 @_ SV #${f.savedArguments??0} · 最後の値 SV #${f.lastValue} = ${svText(f.lastValue)}`),
    '\n退避した pad の所有値', ...r.calls.savedPads.map(p=>`${r.pads.find(b=>b.bindingId===p.bindingId)?.name ?? '?'} binding #${p.bindingId} → SV #${p.svId} = ${svText(p.svId)}`)
  ].join('\n') : '解析すると関数表、実行すると呼び出しフレームを表示します。');
  $('loops-panel').hidden = !['M16','M17','M18','M19','M20'].includes(metadata?.stage);
  text('loops-state', r?.loops ? [
    `反復フレーム: ${r.loops.depth} / ${r.loops.capacity} 段 · 最大 ${r.loops.highWaterBytes} B`,
    ...r.loops.frames.flatMap((f,i)=>[
      `${i+1}. ${f.operator??(f.flags&1?'foreach':f.flags&4?'裸ブロック':f.flags&2?'while/until 文修飾子':'while/until')} · 入口 #${f.entry}`,
      `  本体 #${f.body} / 次 #${f.next} / 終了 #${f.exit}`,
      ...(f.listOperator ? [`  ${f.operator} · binding #${f.bindingId} · 復元 SV #${f.savedValue} · 入力 AV #${f.listId}`, `  ${f.operator==='sort'?'復元する $b':'出力 AV'} #${f.extraOwner} · ブロック結果 AV #${f.blockResult} · 位置 ${f.index} / 比較位置 ${f.sortCursor}`] : []),
      ...(!f.listOperator && f.flags&1 ? [`  binding #${f.bindingId} · 復元する値 SV #${f.savedValue} · 反復リスト AV #${f.listId} · 取り出し済み ${f.index} 個`] : []),
    ])
  ].join('\n') : '実行中の反復変数と制御先を表示します。');
  $('closures-panel').hidden = !['M12','M13','M14','M15','M16','M17','M18','M19','M20'].includes(metadata?.stage);
  text('closures-state', r?.codes ? [
    `コード実体: 生存 ${r.codePool.live} · 最大 ${r.codePool.highWater}`,
    '所有数 = コードを持つ SV + 名前付き定義 + 実行中フレーム',
    ...r.codes.flatMap(c=>[`${hex(c.address)} ${c.anonymous ? '匿名 sub #'+c.unit : 'sub '+c.name} · 所有数 ${c.refcount} · ${c.size} B`,
      ...c.captures.map(p=>`  ${r.pads.find(b=>b.bindingId===p.bindingId)?.name ?? '?'} binding #${p.bindingId} → 保持 SV #${p.svId} = ${svText(p.svId)}`)]),
    ...(r.seeds.length ? ['初回の親呼び出しへ移す SV', ...r.seeds.map(p=>`binding #${p.bindingId} → SV #${p.svId}`)] : []),
    '参照が循環した実体は回収しません。値を上書きして循環を切ると解放できます。'
  ].join('\n') : '解析・実行すると捕捉した変数とコード実体を表示します。');
  renderTree(); renderDetail();
  if (r?.fault) { text('error', r.fault); $('error').hidden = false; }
}
$('export').addEventListener('click', () => {
  if (!result) return;
  $('record-json').value = JSON.stringify(result, null, 2) + '\n';
  text('copy-status', 'テキストを選択して保存することもできます。');
  $('record-dialog').showModal();
});
$('close-record').addEventListener('click', () => $('record-dialog').close());
$('copy-record').addEventListener('click', async () => {
  try { await navigator.clipboard.writeText($('record-json').value); text('copy-status', '実行記録をコピーしました。'); }
  catch { $('record-json').focus(); $('record-json').select(); text('copy-status', '選択したテキストを ⌘ / Ctrl + C でコピーしてください。'); }
});
function showError(message) { status = 'error'; text('error', message); $('error').hidden = false; controls(); }
worker.onmessage = ({ data }) => {
  if (data.type === 'ready') {
    metadata = data.metadata; ready = true; status = 'ready';
    text('stage-label', metadata.stage ?? 'M2');
    text('stage-description', metadata.stage === 'M20' ? 'map・grep・sort と要素の共有' : metadata.stage === 'M19' ? '文字列の長さ・検索・切り出し・結合' : metadata.stage === 'M18' ? '参照・共有・入れ子のコンテナ' : metadata.stage === 'M17' ? 'ハッシュ・キー・要素の共有' : metadata.stage === 'M16' ? 'foreach・文修飾子・ループ制御' : metadata.stage === 'M15' ? '引数とリストの戻り値' : metadata.stage === 'M14' ? 'Lists and arrays' : metadata.stage === 'M13' ? 'Scalar expressions' : metadata.stage === 'M12' ? 'クロージャと変数の寿命' : metadata.stage === 'M11' ? '名前付き sub と再帰' : metadata.stage === 'M10' ? '文字列と print' : metadata.stage === 'M9' ? 'SV の所有権と寿命' : metadata.stage === 'M8' ? '複数変数の式と条件' : ['M6','M8','M9','M10','M11','M12','M13','M14','M15','M16','M17','M18','M19','M20'].includes(metadata.stage) ? '警告と異常終了' : metadata.stage === 'M5' ? '反復と条件分岐' : metadata.stage === 'M4' ? '条件分岐とブロック' : metadata.stage === 'M3' ? '変数と16ビット演算' : '文字列と print');
    if (['M3','M4','M5','M6','M8','M9','M10','M11','M12','M13','M14','M15','M16','M17','M18','M19','M20'].includes(metadata.stage)) {
      samples.variables = metadata.example;
      if (metadata.integrationExample) {
        samples.integration = metadata.integrationExample;
        const option = el('option', '統合例: レコードの抽出・整列・加工');
        option.value = 'integration'; $('sample').append(option);
      }
      const option = el('option', metadata.stage === 'M20' ? 'map・grep・sort と要素の共有' : metadata.stage === 'M19' ? '文字列の長さ・検索・切り出し・結合' : metadata.stage === 'M18' ? '参照・共有・入れ子のコンテナ' : metadata.stage === 'M17' ? 'ハッシュ・キー・要素の共有' : metadata.stage === 'M16' ? 'foreach・文修飾子・ループ制御' : metadata.stage === 'M15' ? '引数とリストの戻り値' : metadata.stage === 'M14' ? 'Lists and arrays' : metadata.stage === 'M13' ? 'Scalar expressions' : metadata.stage === 'M12' ? '独立するカウンタと参照のコピー' : metadata.stage === 'M11' ? 'サブルーチンと再帰' : metadata.stage === 'M10' ? '保存する文字列と print' : ['M8','M9','M10','M11','M12','M13','M14','M15','M16','M17','M18','M19','M20'].includes(metadata.stage) ? 'フィボナッチ数列（10項）' : ['M6','M8','M9','M10','M11','M12','M13','M14','M15','M16','M17','M18','M19','M20'].includes(metadata.stage) ? '反復・警告・実行継続' : metadata.stage === 'M5' ? '反復と変数の寿命' : metadata.stage === 'M4' ? '条件分岐とスコープ' : '変数と16ビット演算'); option.value = 'variables'; $('sample').prepend(option);
      if (['M6','M8','M9','M10','M11','M12','M13','M14','M15','M16','M17','M18','M19','M20'].includes(metadata.stage)) {
        samples.finale = "die 'hello'";
        const finale = el('option', '最後の実演: die'); finale.value = 'finale'; $('sample').append(finale);
      }
      $('sample').value = 'variables'; $('source').value = samples.variables;
    }
    text('build-label', `Perl ${metadata.perl} reference · ${metadata.binarySha256.slice(0, 8)}`); render(); return;
  }
  if (data.job !== job) return;
  if (data.type === 'snapshot') { result = data.result; status = result.status; render(); }
  else if (data.type === 'error') showError(data.message);
};
worker.onerror = event => { ready = false; showError(`Web Worker を起動できませんでした: ${event.message}`); };
worker.postMessage({ type: 'init' }); render();
