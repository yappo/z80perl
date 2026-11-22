import {loadSample} from './samples.mjs';
import {sourceLocation} from './source-location.mjs';
const $=id=>document.getElementById(id),text=(id,s)=>$(id).textContent=s??'—';
const number=n=>Number.isFinite(n)?n.toLocaleString():'—',hex=(n,width=4)=>Number.isInteger(n)?'0x'+n.toString(16).toUpperCase().padStart(width,'0'):'—';
const el=(tag,value,className)=>{const e=document.createElement(tag);if(value!==undefined)e.textContent=value;if(className)e.className=className;return e;};
const worker=new Worker('./worker.js',{type:'module'}),encoder=new TextEncoder(),decoder=new TextDecoder();
let revealFirstOp=false,lastFollowedOp=null,lastFollowedSource=null,generatedSource=null;
let storageBytes=new Uint8Array(),stdinBytes=new Uint8Array();
let metadata,ready=false,result=null,status='loading',job=0,selected=0,selectedOp=null,view={},recordUrl=null,sources=[{name:'case.pl',bytes:encoder.encode('print "hello Z80\\n";')}];
const states={loading:'準備中',ready:'実行できます',running:'実行中',paused:'一時停止',normal:'正常終了',abnormal:'異常終了',timeout:'実行上限',stopped:'停止',error:'エラー','machine-fault':'機械エラー','halt-without-exit':'終了通知なしのHALT'};
const phases=['入力を準備','解析中','解析完了','OP実行中','単位の実行完了'];
const samples={hello:'print "hello Z80\\n";',steps:'my $n=0;while($n<3){print ++$n,"\\n";}',error:'my $n = ;',escape:'print "one\\ntwo\\n";',closures:'sub counter { my $n=0; return sub {++$n} } my $c=counter(); print $c->(), ":", $c->();',die:"die 'hello'"};
const opNames = ['?', 'CONST', 'PRINT', 'PADSV', 'GVSV', 'DECLARE', 'SASSIGN', 'ADD', 'SUBTRACT', 'MULTIPLY', 'DIVIDE', 'POSITIVE', 'NEGATE', 'INC', 'DEC', 'ENTER', 'LEAVE', 'EQ', 'NE', 'LT', 'LE', 'GT', 'GE', 'COND_EXPR', 'NULL', 'WARN', 'DIE', 'CONCAT', 'INTERPOLATE', 'DISCARD', 'ENTERSUB', 'RETURN', 'LEAVESUB', 'ANONCODE', 'CALLREF', 'AND', 'OR', 'DOR', 'NOT', 'DEFINED', 'NCMP', 'SEQ', 'SNE', 'SLT', 'SLE', 'SGT', 'SGE', 'SCMP', 'SELECT', 'JOIN', 'AV', 'AELEM', 'ALAST', 'MARK', 'LIST', 'AVREF', 'LVALUE', 'STORE', 'LASSIGN', 'FREEZE', 'APUSH', 'APOP', 'DUP', 'SCALAR', 'WANTARRAY', 'LOOP_ENTER', 'ITER', 'LOOP_EXIT', 'LOOP_CONTROL', 'HV', 'HELEM', 'HVREF', 'KEYS', 'VALUES', 'EXISTS', 'DELETE', 'RV2SV', 'RV2AV', 'RV2HV', 'REFGEN', 'ANONAV', 'ANONHV', 'REF', 'AELEM_REF', 'HELEM_REF', 'CODEREF', 'EXISTS_REF', 'DELETE_REF', 'LENGTH', 'INDEX', 'SUBSTR', 'STRING_JOIN', 'LIST_ENTER', 'LIST_STEP', 'LIST_CAPTURE', 'DRAFT_IV', 'GLOB', 'BLESS', 'METHOD', 'CALLER', 'REQUIRE', 'ENTERTRY', 'LEAVETRY', 'PHASE', 'DO_CAPTURE', 'ENTERDO', 'LEAVEDO', 'ASLICE', 'HSLICE', 'LSLICE', 'SLICE_SOURCE', 'REPEAT', 'RANGE', 'FLIP', 'FLOP', 'BIT_AND', 'BIT_OR', 'BIT_XOR', 'COMPLEMENT', 'LEFT_SHIFT', 'RIGHT_SHIFT', 'ORD', 'CHR', 'VEC', 'SPRINTF', 'PACK', 'UNPACK', 'RV2CV', 'AMP_CALL', 'GOTO', 'GLOB_SLOT', 'DEFINED_CV', 'REGCOMP', 'MATCH', 'REGEX_VALUE', 'POS', 'SPLIT', 'SUBST', 'SUBSTCONT', 'TRANS', 'ENTEREVAL', 'RAND', 'SRAND', 'OPEN', 'CLOSE', 'READ', 'SEEK', 'TELL', 'EOF', 'BINMODE', 'PRINT_FILE', 'READLINE', 'SELECT_IO', 'FILENO', 'FILETEST', 'LABEL', 'GOTO_LABEL', 'TIE', 'TIED', 'UNTIE', 'CHOMP', 'UNDEF_CV', 'TIME', 'SLEEP', 'UC', 'REVERSE', 'EXIT', 'ALARM', 'LC', 'CHOP', 'XOR', 'WAIT', 'QUOTEMETA', 'UCFIRST'];
const opName=op=>op?.kind===89&&(op.flags&1)?'RINDEX':opNames[op?.kind]??'?';
const valueName=['undef','IV','PV','CV','AV','AELEM','HV','HELEM','RV','SUBSTR','PAD','GLOB','REGEXP','CAPTURE','POS','IV64','UV64','NV','HINTS','HINTELEM','WARNINGS','ALAST','ERRNO','DBARG','IO','LINE_NUMBER','RECORD_SEPARATOR','AUTOFLUSH','STATUS','INTERPRETER_STATE'];
const spaceName={U32:'コンパイル単位',O32:'OP',V32:'SV',VC:'可変長vector',BF:'byteバッファ',B32:'変数の名前',FN32:'関数情報',T32:'ソース位置',X32:'実行文脈',CC32:'解析文脈'};
const read32=(a,p=0)=>(a[p]+a[p+1]*256+a[p+2]*65536+a[p+3]*16777216);
function valueText(v){return v?`${v.tag===9&&v.flags&16?'VEC':valueName[v.tag]??'?'} #${v.id}${v.className?' · class '+v.className:''} · refs ${v.refcount}${v.flags&128?' · readonly':''} · `+(v.nativeMethod?`${v.nativeMethod}（Z80実装）`:v.tag===1?(v.flags&1?'""':String(v.iv)+(v.flags&2?'E0':'')):v.numeric?v.numeric.text+(v.flags&2?'E0':''):v.tag===2?JSON.stringify(v.preview)+(v.length>160?'…':'')+(v.utf8?' [UTF-8]':' [bytes]'):v.tag===13?`捕捉 $${v.payload}`:`payload ID ${v.payload}`):'未公開';}
function rowTable(id,rows){$(id).replaceChildren(...rows.map(cols=>{const r=el('tr');r.append(...cols.map(v=>el('td',String(v??'—'))));return r;}));}
function post(type,extra={}){worker.postMessage({type,job,...extra});}
function showError(message){text('error',message);$('error').hidden=false;}
function clearError(){$('error').hidden=true;}
function controls(){
  const active=status==='running',paused=status==='paused',locked=active||paused;
  for(const id of ['run','compile','step','tstate'])$(id).disabled=!ready||active;
  $('pause').disabled=!active;$('stop').disabled=!locked;
  $('reset').disabled=!ready||!result||active;
  $('boundary').disabled=!paused||!result||result.snapshot.available;
  $('save').disabled=active||!result?.snapshot.available;
  $('export').disabled=!result;$('raw-read').disabled=!result;
  $('restore-file').disabled=!ready||active;
  for(const id of ['storage-file','storage-readonly','stdin-file','devices-clear'])$(id).disabled=locked;
  $('storage-export').disabled=active||!result;
  for(const id of ['sample','source-select','source-name','source-kind','source-add','source-remove','source-files','ram-pages','max-tstates'])$(id).disabled=locked;
  $('source').readOnly=locked||!!generatedSource;
  if(generatedSource)for(const id of ['source-name','source-kind','source-remove'])$(id).disabled=true;
  $('source-remove').disabled||=sources.length<2;
  text('status',states[status]??status);$('status-dot').className='status-dot '+status;
  text('status-detail',result?`${phases[result.phase]??'待機'} · ${number(result.tstates)} T-state`:ready?'image の検証が完了しました':'image を検証しています');
  text('snapshot-note',result?.snapshot.available?'この命令境界から機械を保存・復帰できます。RAM・CPU・媒体・標準入力を含みます。':result?.snapshot.reason??'永続保存は割り込みが無効な命令境界のみです。');
  text('control-note',paused?'再開すると同じ機械の実行を続けます。電源リセットはCPUと入力位置を先頭へ戻します。':'「解析まで」で各入力のOPを確認できます。実行上限と搭載RAMは起動前に変更できます。');
}
function gutter(){
  const position=sourceLocation(result,sources);
  const area=$('source'),count=area.value.split('\n').length,start=Math.floor(area.scrollTop/24),lines=[];
  for(let i=start;i<Math.min(count,start+30);i++)lines.push(el('span',i+1,(generatedSource?position?.unit===generatedSource.unit:position?.sourceIndex===selected)&&position.line===i+1?'active-line':''));
  const wrapper=el('div');wrapper.append(...lines);wrapper.style.transform=`translateY(${-area.scrollTop%24}px)`;$('line-numbers').replaceChildren(wrapper);
}
function followSource(){
  const position=sourceLocation(result,sources);
  text('source-position',position?`${position.kind}: ${position.name} · ${position.line?position.line+'行':'行情報なし'}`:'Perl source');
  if(!position)return;
  const key=`${job}:${result.tstates}:${position.unit}:${position.line}`;
  if(key===lastFollowedSource)return;
  lastFollowedSource=key;
  if(position.generated){
    if(generatedSource?.unit!==position.unit)sourceEditor(position.generated);
  }else if(generatedSource||selected!==position.sourceIndex){selected=position.sourceIndex;sourceEditor();}
  const area=$('source'),lines=area.value.split('\n');
  if(!position.line||position.line>lines.length){area.setSelectionRange(0,0);return;}
  const start=lines.slice(0,position.line-1).reduce((n,line)=>n+line.length+1,0);
  const scrollTop=area.scrollTop,top=18+(position.line-1)*24,bottom=top+24;
  area.setSelectionRange(start,start+lines[position.line-1].length);
  area.scrollTop=top<scrollTop?top:bottom>scrollTop+area.clientHeight?bottom-area.clientHeight:scrollTop;
}
function sourceEditor(generated=null){
  generatedSource=generated;
  $('source-select').replaceChildren(...sources.map((s,i)=>{const o=el('option',`${i+1}. ${s.name}`);o.value=i;return o;}));$('source-select').value=selected;
  const display=generatedSource??sources[selected];
  if(generatedSource){const option=el('option',generatedSource.name+(generatedSource.origin==='file'?' · 仮想ファイル':' · 生成されたソース'));option.value='generated';$('source-select').append(option);$('source-select').value='generated';}
  $('source-kind').value=display.kind??'run';$('source-name').value=display.name;$('source').value=generatedSource?generatedSource.text:decoder.decode(display.bytes);$('source').scrollTop=0;sourceInfo();
}
function sourceInfo(){text('source-size',`${generatedSource?(generatedSource.origin==='file'?'仮想ファイル':'生成ソース')+'（読取り専用）'+(generatedSource.truncated?'・表示は先頭64 KiBまで':'')+' · ':''}${number(generatedSource?.length??sources[selected].bytes.length)} bytes · 全 ${number(sources.reduce((n,s)=>n+s.bytes.length,0))} bytes / ${sources.length} 入力`);gutter();controls();}
function invalidate(){revealFirstOp=false;lastFollowedOp=null;lastFollowedSource=null;result=null;status='ready';selectedOp=null;view={};clearError();render();}
for(const id of ['storage-file','stdin-file'])$(id).addEventListener('change',async()=>{
  const input = $(id), file = input.files[0];
  if (!file) return;
  try {
    const bytes = new Uint8Array(await file.arrayBuffer());
    if (input.files[0] !== file) return;
    if (id === 'storage-file') storageBytes = bytes;
    else stdinBytes = bytes;
    invalidate();
  } catch (error) {
    if (input.files[0] === file) showError(error.message);
  } finally {
    if (input.files[0] === file) input.value = '';
  }
});
$('storage-readonly').addEventListener('change',invalidate);
$('devices-clear').addEventListener('click',()=>{
  $('storage-file').value = $('stdin-file').value = '';
  storageBytes = new Uint8Array();
  stdinBytes = new Uint8Array();
  $('storage-readonly').checked = false;
  invalidate();
});
$('storage-export').addEventListener('click',()=>post('storage-export'));
$('source').addEventListener('input',()=>{sources[selected].bytes=encoder.encode($('source').value);invalidate();sourceInfo();});
$('source').addEventListener('scroll',gutter);
$('source-kind').addEventListener('change',()=>{sources[selected].kind=$('source-kind').value;invalidate();sourceInfo();});
$('source-name').addEventListener('input',()=>{sources[selected].name=$('source-name').value;$('source-select').options[selected].textContent=`${selected+1}. ${sources[selected].name}`;invalidate();});
$('source-select').addEventListener('change',()=>{if($('source-select').value==='generated')return;selected=Number($('source-select').value);sourceEditor();});
$('source-add').addEventListener('click',()=>{sources.push({name:`source-${sources.length+1}.pl`,bytes:new Uint8Array()});selected=sources.length-1;invalidate();sourceEditor();});
$('source-remove').addEventListener('click',()=>{if(sources.length<2)return;sources.splice(selected,1);selected=Math.min(selected,sources.length-1);invalidate();sourceEditor();});
$('source-files').addEventListener('change', async () => {
  const input = $('source-files');
  const files = [...input.files];
  if (!files.length) return;
  try {
    const list = await Promise.all(files.map(async f => ({name: f.name, bytes: new Uint8Array(await f.arrayBuffer())})));
    if (input.files[0] !== files[0]) return;
    sources.push(...list);
    selected = sources.length - 1;
    input.value = '';
    invalidate();
    sourceEditor();
  } catch (e) { if (input.files[0] === files[0]) showError(e.message); }
});
// Remember the user's settings separately from a sample's automatic increases.
let requestedRamPages = $('ram-pages').value;
let requestedTstates = $('max-tstates').value;
$('sample').addEventListener('change', () => {
  const sample = loadSample($('sample').value, metadata, samples);
  sources = sample.sources;
  selected = 0;
  storageBytes = sample.storageBytes;
  stdinBytes = sample.stdinBytes;
  for (const id of ['source-files', 'storage-file', 'stdin-file']) $(id).value = '';
  $('storage-readonly').checked = false;
  $('ram-pages').value = sample.minRamPages ? Math.max(Number(requestedRamPages), sample.minRamPages) : requestedRamPages;
  $('max-tstates').value = sample.minTstates ? Math.max(Number(requestedTstates), sample.minTstates) : requestedTstates;
  invalidate();
  sourceEditor();
});
$('ram-pages').addEventListener('input', () => { requestedRamPages = $('ram-pages').value; invalidate(); });
$('max-tstates').addEventListener('input', () => { requestedTstates = $('max-tstates').value; invalidate(); });
function execute(mode){
  clearError();
  const resume=status==='paused'||status==='ready'&&!!result;
  const maxTstates=Number($('max-tstates').value),ramPages=Number($('ram-pages').value);
  if(!resume&&(!Number.isSafeInteger(maxTstates)||maxTstates<1||!Number.isInteger(ramPages)||ramPages<17||ramPages>32768)){showError('実行上限は正の安全な整数、RAMは17〜32768ページにしてください。');return;}
  if(mode==='run'||mode==='compile'||mode==='op'){
    view.unitId=null;selectedOp=null;lastFollowedOp=null;
    $('unit-select').value='';
    selectTab($('tab-tree'),false);
    revealFirstOp=true;
  }
  if(resume){post('resume',{mode,view});status='running';controls();return;}
  result=null;selectedOp=null;view={};job++;status='running';controls();post('new',{sources,ramPages,maxTstates,mode,storageBytes,stdinBytes,storageReadOnly:$('storage-readonly').checked});
}
for(const [id,mode] of [['run','run'],['compile','compile'],['step','op'],['tstate','tstate'],['boundary','boundary']])$(id).addEventListener('click',()=>execute(mode));
for(const id of ['pause','stop','reset'])$(id).addEventListener('click',()=>{clearError();if(id==='reset'){revealFirstOp=false;view={};selectedOp=null;}post(id);});
$('source').addEventListener('keydown',e=>{if((e.metaKey||e.ctrlKey)&&e.key==='Enter'&&!$('run').disabled){e.preventDefault();execute('run');}});
$('unit-select').addEventListener('change',()=>{revealFirstOp=false;lastFollowedOp=null;view.unitId=$('unit-select').value?Number($('unit-select').value):null;selectedOp=null;post('view',{view});});
$('raw-read').addEventListener('click',()=>{const kind=$('raw-kind').value,a=Number($('raw-address').value),offset=Number($('raw-offset').value);if(!Number.isInteger(a)||a<0||a>65535||!Number.isInteger(offset)||offset<0||offset>4095){showError('番地・ページは0〜65535、offsetは0〜4095です。');return;}view.raw=kind==='cpu'?{kind,address:a}:{kind,page:a,offset};post('view',{view});});
function showRecord(name,contents,title,description){
  if(recordUrl)URL.revokeObjectURL(recordUrl);recordUrl=URL.createObjectURL(new Blob([contents],{type:'application/json'}));
  $('download-record').href=recordUrl;$('download-record').download=name;$('record-json').value=contents;
  text('record-title',title);document.querySelector('#record-dialog > p').textContent=description;
  text('copy-status','ファイルへ保存するか、JSONをコピーできます。');$('record-dialog').showModal();
}
$('save').addEventListener('click',()=>post('save'));
$('restore-file').addEventListener('change',async()=>{const f=$('restore-file').files[0];if(!f)return;try{const saved=await f.text();job++;status='loading';result=null;controls();post('restore',{saved});}catch(e){showError(e.message);}$('restore-file').value='';});
function selectTab(tab,reveal=true){
  revealFirstOp=false;
  for(const button of document.querySelectorAll('[role=tab]')){
    const yes=button===tab;
    button.setAttribute('aria-selected',String(yes));button.tabIndex=yes?0:-1;$(button.dataset.view).hidden=!yes;
  }
  if(reveal&&tab.id==='tab-tree')revealCurrentOp(true);
}
for(const tab of document.querySelectorAll('[role=tab]')){tab.addEventListener('click',()=>selectTab(tab));tab.addEventListener('keydown',e=>{if(!['ArrowLeft','ArrowRight','Home','End'].includes(e.key))return;e.preventDefault();const tabs=[...document.querySelectorAll('[role=tab]')],i=tabs.indexOf(tab),next=e.key==='Home'?0:e.key==='End'?tabs.length-1:(i+(e.key==='ArrowRight'?1:-1)+tabs.length)%tabs.length;selectTab(tabs[next]);tabs[next].focus();});}
function revealCurrentOp(force=false){
  const host=$('op-tree');
  if(view.unitId!=null||$('tree-view').hidden)return;
  const node=host.querySelector('[aria-current]');if(!node)return;
  if(revealFirstOp){
    // The Run button can be below the tree. Bring the whole list into view
    // once so the first rows of the next module are visible too.
    const box=host.getBoundingClientRect();
    if(box.height<=innerHeight&&(box.top<0||box.bottom>innerHeight))
      host.scrollIntoView({block:'center',inline:'nearest',behavior:'instant'});
  }
  if(revealFirstOp||status==='paused'&&result.pauseReason==='op'){
    const key=`${job}:${result.tstates}:${node.dataset.opId}`;
    if(revealFirstOp||force||key!==lastFollowedOp)node.scrollIntoView({block:'nearest',inline:'nearest',behavior:'instant'});
    revealFirstOp=false;
    lastFollowedOp=key;
    return;
  }
  // Keep the row in view without pulling the page away from the controls.
  const box=host.getBoundingClientRect(),row=node.getBoundingClientRect();
  let top=box.top+host.clientTop,bottom=top+host.clientHeight;
  if(Math.min(bottom,innerHeight)-Math.max(top,0)>=row.height){
    top=Math.max(top,0);bottom=Math.min(bottom,innerHeight);
  }
  if(row.top<top)host.scrollTop+=row.top-top;
  else if(row.bottom>bottom)host.scrollTop+=row.bottom-bottom;
  const left=box.left+host.clientLeft,right=left+host.clientWidth;
  if(row.left<left)host.scrollLeft+=row.left-left;
  else if(row.right>right)host.scrollLeft+=row.right-right;
}
function renderTree(){
  const r=result,host=$('op-tree'),top=host.scrollTop,left=host.scrollLeft;host.replaceChildren();
  if(!r?.ops.length){host.append(el('div','解析すると、この単位のOPを表示します。','empty-state'));text('op-detail','OPを選ぶと、接続先と物理位置を表示します。');text('execution-order','—');return;}
  const focus=r.latestCompiledOp??r.activeOp;
  const byId=new Map(r.ops.map(o=>[o.id,o])),seen=new Set(),rows=[];
  // A bounded view can contain several subtrees whose parents are outside it.
  const linked=new Set(r.ops.flatMap(o=>[o.child,o.sibling]));
  const roots=[r.selectedUnit?.root,...r.ops.filter(o=>!linked.has(o.id)).map(o=>o.id)];
  const pending=roots.reverse().map(id=>({id,depth:0}));
  while(pending.length){
    const {id,depth}=pending.pop(),o=byId.get(id);
    if(!o||seen.has(id))continue;
    seen.add(id);rows.push({o,depth});
    if(o.sibling)pending.push({id:o.sibling,depth});
    if(o.child)pending.push({id:o.child,depth:depth+1});
  }
  for(const o of r.ops)if(!seen.has(o.id))rows.push({o,depth:0});
  for(const {o,depth} of rows){
    const button=el('button',undefined,'op-node');
    if(o.id===focus?.id){
      button.classList.add(r.latestCompiledOp?'latest':'current');
      button.setAttribute('aria-current',r.latestCompiledOp?'true':'step');
    }
    if(o.id===selectedOp)button.classList.add('selected');
    button.dataset.opId=o.id;
    button.style.marginLeft=Math.min(depth,10)*12+'px';
    button.append(el('span','#'+o.id,'op-id'),el('span',opName(o),'op-name'),el('span',`operand ${o.operand}`,'op-preview'),el('span',`L${o.line??'?'}`,'line-label'));
    button.addEventListener('click',()=>{selectedOp=o.id;renderTree();});
    host.append(button);
  }
  host.scrollTop=top;host.scrollLeft=left;
  const o=byId.get(selectedOp)??byId.get(focus?.id);
  text('op-detail',o?`${opName(o)} ID ${o.id} · unit ${o.unit} · physical ${hex(o.page)}:${hex(o.offset,3)}\nchild #${o.child} / sibling #${o.sibling} / next #${o.next}\noperand ${o.operand} / aux ${o.aux} / flags ${hex(o.flags)} / owner slot ${o.ownerSlot}`:'ノードを選択してください。');
  const sequence=[],walked=new Set();let at=r.selectedUnit?.entry;while(at&&sequence.length<128&&!walked.has(at)){walked.add(at);sequence.push('#'+at);at=byId.get(at)?.next;}text('execution-order',sequence.join(' → ')+(at?' → …':''));
}
function render(){
  controls();const r=result;
  text('device-state',`媒体 ${number(r?.storage?.capacity??storageBytes.length)} bytes · 位置 ${number(r?.storage?.address??0)} · エラー ${r?.storage?.error??0} / 標準入力 ${number(r?.stdin?.position??0)} / ${number(r?.stdin?.length??stdinBytes.length)} bytes`);
  text('stdout',r?.stdout??'');text('stderr',r?.stderr??'');text('stdout-count',number(r?.stdoutBytes.length??0)+' bytes');text('stderr-count',number(r?.stderrBytes.length??0)+' bytes');
  text('exit-status','終了通知 '+(r?.exitCode??'—'));text('tstates',number(r?.tstates??0));text('pc',hex(r?.registers.pc));text('sp',hex(r?.registers.sp));text('current-op',r?.activeOp?'#'+r.activeOp.id:'—');text('phase-label',r?phases[r.phase]??r.phase:'待機');
  text('pc-symbol',r?`CPU ${hex(r.pc.address)} → 物理 ${hex(r.pc.page)}:${hex(r.pc.offset,3)} · ${r.pc.symbol??'シンボルなし'}${r.pc.displacement?' +'+hex(r.pc.displacement):''}`:'');
  text('observation-note',r?`表示は1種類256レコード・256 KiB読取りまで。命令途中では書換え途中の値を含みます。${r.issues.length?'\n今回の部分結果: '+r.issues.join(' / '):''}`:'');
  text('op-count',r?.ops.length??0);text('trace-count',r?.traceCount??0);text('token-count',r?.compiler?.token??'—');
  const parsing=r?.phase===1||r?.phase===2;
  const focus=parsing?r.latestCompiledOp:r?.activeOp;
  const label=parsing?'直近に生成したOP':r?.phase===4?'最後に実行したOP':'現在のOP';
  text('op-focus-label',focus?`${label} #${focus.id} ${opName(focus)}`:label);
  $('op-focus-legend').classList.toggle('latest',parsing);
  const selectedUnit=view.unitId??'',currentUnitId=r?.activeOp?.unit??r?.roots.M32_UNIT;
  const currentUnit=r?.units.find(u=>u.id===currentUnitId)??(currentUnitId&&r?.selectedUnit?.id===currentUnitId?r.selectedUnit:null);
  const currentLabel=currentUnit?`自動追従: #${currentUnit.id} ${currentUnit.name}`:currentUnitId?`自動追従: #${currentUnitId}`:'自動追従';
  $('unit-select').replaceChildren(el('option',currentLabel),...(r?.units??[]).map(u=>{const o=el('option',`#${u.id} ${u.name}`);o.value=u.id;return o;}));$('unit-select').firstChild.value='';$('unit-select').value=selectedUnit;
  text('tree-source',r?.selectedUnit?`表示中: #${r.selectedUnit.id} ${r.selectedUnit.name}`:'');
  const c=r?.compiler,x=r?.execution;
  rowTable('token-rows',c?[['compiler ID / physical page',`${c.id} / ${hex(c.page)}`],['unit / source buffer',`${c.unit} / ${c.source}`],['byte position / source length',`${c.position} / ${c.length}`],['line / byte column',`${c.line} / ${c.column}`],['token number',c.token],['parser state / rule',`${c.state} / ${c.rule}`],['status / busy / error',`${c.status} / ${c.busy} / ${c.error}`]]:[]);
  text('token-note',c?'値はZ80が保持する解析文脈の直接観測です。'+(r?.regex?.mode==='compile'?` 正規表現を解析中: ${number(r.regex.position)} / ${number(r.regex.sourceLength)} バイト。`:''):'現在の解析文脈はありません。解析完了後に文脈と元ソースバッファを解放します。');
  rowTable('trace-rows',(r?.trace??[]).slice(-200).map((t,i)=>[Math.max(0,r.trace.length-200)+i+1,`#${t.id} ${opName(r.ops.find(o=>o.id===t.id))}`,r.ops.find(o=>o.id===t.id)?.line??'—',number(t.tstates)]));
  text('trace-note',r?`OP開始 ${number(r.traceCount)} 回。保存した先頭 ${r.trace.length} 件のうち末尾200件を表示。${r.traceTruncated?'保存上限以後は省略しています。':''}`:'OP開始通知を表示します。');
  for(const [id,v] of [['parser',c?.parser],['value',x?.values]]){text(id+'-bytes',v?`${number(v.length*v.width)} / ${number(v.capacity*v.width)} B`:'—');$(id+'-meter').max=Math.max(1,(v?.capacity??0)*(v?.width??0));$(id+'-meter').value=(v?.length??0)*(v?.width??0);}
  text('stack-values',x?.values?.rows.map(row=>'#'+read32(row)).join(' · ')||'空 / 未観測');
  rowTable('bank-rows',(r?.windows??[]).map(w=>[`${hex(w.address)}–${hex(w.address+4095)}`,hex(w.page),w.bytes.map(b=>b.toString(16).padStart(2,'0')).join(' ')]));
  text('input-state',r?[`FIFO: ${number(r.input.position)} / ${number(r.input.length)} B`,...r.input.sources.map(i=>`${i.index+1}. ${i.name} · ${i.kind==='module'?'読込み用':'実行用'} · ${number(i.length)} B\n   sha256 ${i.sha256}\n   unit ID ${r.input.associations.filter(a=>a.inputIndex===i.index).map(a=>a.unitId).join(', ')||(i.kind==='module'?'登録済み・未解析':'未解析')}`)].join('\n'):'');
  text('module-state',r?.modules?[`登録済みモジュール: ${r.modules.entries.length} 件`,...r.modules.entries.map(m=>`  ${m.name} · ${number(m.length)} B`),`読込みの入れ子: ${r.modules.frames?.length??'?'} 件`,...(r.modules.frames?.rows??[]).map((f,i)=>`  ${i+1}. 呼出元 unit #${read32(f,8)} / OP #${read32(f,12)}`)].join('\n'):'登録済みモジュールはありません。');
  const raw=r?.rawMemory,rawLines=[];if(raw){rawLines.push(raw.kind==='cpu'?`CPU ${hex(raw.address)}`:`physical page ${hex(raw.page)} + ${hex(raw.offset,3)}`);for(let i=0;i<raw.bytes.length;i+=16)rawLines.push(hex((raw.address??raw.offset)+i,raw.kind==='cpu'?4:3)+'  '+raw.bytes.slice(i,i+16).map(b=>b.toString(16).padStart(2,'0')).join(' '));}text('raw-memory',rawLines.join('\n'));
  for(const id of ['calls','loops','closures','variables'])$(id+'-panel').hidden=false;
  text('calls-state',x?[...(r.regex?[`${r.regex.mode==='translate'?'文字の変換':r.regex.mode==='compile'?'正規表現の解析':'正規表現の照合'}中: ${number(r.regex.position)} / ${number(r.regex.sourceLength)} バイト · 作業RAM ${hex(r.regex.page)}${r.regex.program===null?'':` · パターン #${r.regex.program}`}`]:[]),...(r.destructors??[]).map(d=>`DESTROY中: SV #${d.objectId} / 復帰先 execution #${d.suspendedExecution} / 退避RAM ${hex(d.page)}`),`execution ID ${x.id} / physical page ${hex(x.page)} / @_ SV #${x.arguments}`,
    `実行時期: ${['通常','BEGIN','UNITCHECK','CHECK','INIT','END'][x.languagePhase??0]??'不明'}`,
    `呼出し・処理のフレーム: ${x.calls?.length??'?'} 件 / eval ${x.evalDepth??0} 段`,...(x.calls?.rows??[]).map((f,i)=>`${i+1}. ${f[60]===7?'置換':f[60]===6?'do':f[60]===1?'eval':'sub'} / return OP #${read32(f)} / unit #${read32(f,4)} / pad #${read32(f,8)} / CV #${read32(f,12)} / arguments #${read32(f,16)}`),
    '関数情報',...r.functions.map(f=>`FN #${f.id} ${f.name} · unit #${f.unit} / entry #${f.entry}`)].join('\n'):'現在の実行文脈はありません。');
  text('loops-state',x?[`loop frame: ${x.loops?.length??'?'} 件`,...(x.loops?.rows??[]).map((f,i)=>`${i+1}. entry #${read32(f)} / flags ${f[16]} / index ${read32(f,32)} / body #${read32(f,40)} / next #${read32(f,44)}`)].join('\n'):'');
  text('closures-state',(r?.values??[]).filter(v=>v.tag===3).map(v=>v.nativeMethod?valueText(v):`${valueText(v)} · unit #${v.position} / first pad #${v.extra}\n${(v.items?.rows??[]).map(row=>`  binding #${read32(row)} → SV #${read32(row,4)}`).join('\n')}`).join('\n')||'CVは未観測です。');
  text('variables-state',[x?`current pad SV #${x.pad} / global HV #${x.global}`:'',...(r?.values??[]).map(v=>`${valueText(v)} · physical ${hex(v.page)}:${hex(v.offset,3)}${v.items?'\n  '+v.items.rows.map(row=>row.map((_,i)=>i%4===0?read32(row,i):null).filter(n=>n!==null).join(':')).join(' / '):''}`)].join('\n'));
  $('registers').replaceChildren(...Object.entries(r?.registers??{}).map(([k,v])=>el('span',`${k.toUpperCase()} ${hex(v)}`)));
  const cap=r?.capacity;text('memory-summary',cap?[`RAM ${number(cap.ramBytes)} B (${cap.ramPages} pages) / 予約 ${cap.reservedPages} pages / 動的使用 ${cap.dynamicPages??'?'} pages / 空き ${cap.freePages??'?'}`,
    `ROM実データ: 常駐 ${number(cap.residentBytes)} B / コード ${number(cap.codeBytes)} B / 解析表 ${number(cap.tableBytes)} B`,
    `CPU stack最大 ${r.cpuStackBytes} B / bank OUT ${number(r.bankWrites)} / memory writes ${number(r.memoryWrites)}`,
    '以下は読取り済みレコードの用途別量（共有・allocator余白を含む物理RAM合計とは別）',...r.namespaces.map(n=>`${spaceName[n.space]} (${n.space}): ${n.count}${n.complete?'':'以上'} 件 / record ${number(n.recordBytes)} B`),
    '値の内訳（上記SV/vector/bufferと重複するため加算しない）',...r.valueKinds.filter(v=>v.count).map(v=>`${v.kind}: ${v.count} 件 / record ${number(v.recordBytes)} B / 文字列長 ${number(v.logicalStringBytes)} B / vector ${number(v.vectorUsedBytes)} / ${number(v.vectorCapacityBytes)} B`),
    `buffer: ${number(r.buffers.reduce((n,b)=>n+b.length,0))} B 長さ / ${number(r.buffers.reduce((n,b)=>n+b.capacity,0))} B 容量（読取済みのみ）`,
    ...r.vectors.slice(0,64).map(v=>`vector #${v.id}: ${number(v.length*v.width)} / ${number(v.capacity*v.width)} B · buffer #${v.bufferId}`)].join('\n'):'');
  $('phase-history').replaceChildren(...(r?.phases??[]).slice(-30).map(p=>el('li',`${phases[p.phase]??p.phase} @ ${number(p.tstates)} T`)));
  followSource();renderTree();revealCurrentOp();gutter();if(r?.fault)showError(r.fault);
}
$('export').addEventListener('click',()=>{if(!result)return;showRecord('z80perl-observation.json',JSON.stringify({observation:result,notices:metadata.notices,sources:sources.map(s=>({name:s.name,kind:s.kind??'run',bytes:[...s.bytes]}))},null,2)+'\n','実行記録 · JSON','読取り専用の観測記録です。再開するには「機械を保存」を使ってください。');});
$('close-record').addEventListener('click',()=>$('record-dialog').close());
$('copy-record').addEventListener('click',async()=>{try{await navigator.clipboard.writeText($('record-json').value);text('copy-status','コピーしました。');}catch{$('record-json').focus();$('record-json').select();text('copy-status','選択したJSONをコピーしてください。');}});
worker.onmessage=({data})=>{
  if(data.type==='ready'){metadata=data.metadata;ready=true;status='ready';text('stage-label','ABI '+metadata.abi);text('stage-description','バンク付き実行環境');text('build-label',`Perl ${metadata.perl} · ${metadata.imageSha256.slice(0,12)}`);
    samples.integration=metadata.integrationExample;samples.list=metadata.example;samples.listSyntax=metadata.listSyntaxExample;samples.packages=metadata.packageExample;samples.symbols=metadata.symbolsExample;samples.objects=metadata.objectExample;samples.exceptions=metadata.exceptionExample;samples.phases=metadata.phaseExample;samples.diagnostics=metadata.diagnosticsExample;samples.basicSyntax=metadata.basicSyntaxExample;samples.bytes=metadata.byteOperationsExample;samples.symbolForwarding=metadata.symbolForwardingExample;samples.inheritance=metadata.inheritanceExample;samples.autoloadDestroy=metadata.autoloadDestroyExample;samples.regex=metadata.regexExample;samples.stringMatching=metadata.stringMatchingExample;samples.dynamicCode=metadata.dynamicCodeExample;samples.numbers=metadata.numericExample;samples.runtime=metadata.runtimeExample;
    for(const [key,name] of [['configModules','原本モジュールで日本語の設定ファイルを処理'],['unicode','Unicodeの文字操作'],['fileModules','仮想ファイルからモジュールを読み、複数ファイルを処理'],['records','標準入力から行を読み、ファイルへ保存'],['files','バイナリファイルの読み書き（空の媒体を用意）'],['closures','クロージャ'],['die','die による終了'],['list','map・grep・sort'],['integration','レコードの抽出・整列・加工'],['listSyntax','リスト代入と末尾カンマ'],['packages','package と our'],['symbols','CODE登録とlocal'],['objects','オブジェクトとメソッド'],['modules','複数モジュールとimport'],['accessors','モジュールからアクセサを生成'],['exceptions','例外を捕捉して継続'],['phases','初期化から終了まで'],['diagnostics','呼出元と診断フック'],['basicSyntax','for・do・スライス・範囲・繰り返し'],['bytes','ビット演算とバイト列'],['symbolForwarding','シンボル表と関数への転送'],['inheritance','継承と共通メソッド'],['autoloadDestroy','AUTOLOADとDESTROY'],['regex','正規表現と捕捉'],['stringMatching','置換・分割・連続照合'],['dynamicCode','文字列evalと動的コード'],['numbers','64ビット数値とバージョン'],['strict','strictとコンパイル時の設定'],['warnings','warningsと警告制御'],['runtime','参照・乱数・エラー状態・引数表示']]){const o=el('option',name);o.value=key;$('sample').append(o);}sourceEditor();render();return;}
  if(data.job!==job)return;
  if(data.type==='snapshot'){result=data.result;status=result.status;render();}
  else if(data.type==='restored'){revealFirstOp=false;view={};selectedOp=null;lastFollowedOp=null;sources=data.sources;storageBytes=data.storageBytes;stdinBytes=data.stdinBytes;$('storage-readonly').checked=data.storageReadOnly;selected=0;requestedRamPages=$('ram-pages').value=data.ramPages;requestedTstates=$('max-tstates').value=data.maxTstates;sourceEditor();}
  else if(data.type==='storage-exported'){const url=URL.createObjectURL(new Blob([data.bytes],{type:'application/octet-stream'}));const a=el('a');a.href=url;a.download='z80perl-storage.bin';a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);}
  else if(data.type==='saved')showRecord('z80perl-machine.json',data.saved,'機械状態 · 再開可能なJSON','CPU・物理メモリ・選択レジスタ・入力と出力を含みます。同じimageで「機械を復帰」から読み込めます。');
  else if(data.type==='error'){status=data.status;showError(data.message);controls();}
};
worker.onerror=e=>{status='error';showError(e.message);controls();};
worker.postMessage({type:'init'});sourceEditor();render();
