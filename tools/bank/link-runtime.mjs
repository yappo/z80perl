import fs from 'node:fs';
import path from 'node:path';
import { assembleSource, symbolsOf, writeArtifacts } from '../../build/bank/tools.mjs';

// Link assembly sections, never Perl source. All emitted transfers are Z80 code.
export function expandAssembly(file, ancestry = []) {
  if (ancestry.includes(file)) throw Error(`Recursive include: ${file}`);
  return fs.readFileSync(file,'utf8').split('\n').flatMap((source,i)=>{
    const match=source.match(/^\s*INCLUDE\s+"([^"]+)"/i);
    return match ? expandAssembly(path.posix.normalize(path.posix.join(path.posix.dirname(file),match[1])),[...ancestry,file]) : [{file,line:i+1,source}];
  });
}
const groups = [
  ['scalar-runtime','sv-ownership','m3-values','m4-values','m6-values','string-heap','string-values'],
  ['sub-runtime','closure-runtime','general-expressions-runtime','array-runtime','substr-alias-runtime'],
  ['source-parser','keyword-scan','m6-lexer','branch-operators','string-lexer','expression-actions','m4-actions','m5-actions','m6-actions','string-actions','sub-actions'],
  ['general-expressions-actions','array-actions','string-builtins-lexer','list-operators-tail','substr-alias-create','compiler-support','m3-compiler'],
  ['closure-actions','array-lexer','reference-actions','reference-lexer','loop-actions','hash-actions','argument-actions','string-builtins-actions','list-operators-actions','constant-selection','constant-subroutines','compile-collection'],
  ['loop-runtime','hash-runtime','hash-lexer','reference-runtime','string-builtins-runtime','list-operators-unwind','constant-folding','substr-alias-range'],
  ['argument-runtime','array-sigil-lexer','list-operators-runtime'],
  ['parser-tables','parser-readers','m20-table-readers','packed-table-readers','array-context'],
];
const residentNames = new Set(['call_handler','machine_exit','stopped','m2_table_word','m13_table_check_byte','m19_save_scratch','m19_save_word','m19_restore_scratch','m19_restore_word']);
const inverse={Z:'NZ',NZ:'Z',C:'NC',NC:'C',PE:'PO',PO:'PE',P:'M',M:'P'};
const tokens = s => (s.replace(/"[^"]*"|'[^']*'/g,'').match(/[A-Za-z_]\w*/g)??[]).map(s=>s.toUpperCase());
function instruction(source) {
  // Preserve semicolons inside quoted byte strings.
  return source.replace(/"[^"]*"|'[^']*'|;.*/g,m=>m.startsWith(';')?'':m).trim();
}

function auditStackContracts(blocks, addressTaken, scratchWords) {
  const instructions=[],entry=new Map(),roots=new Set(addressTaken);
  for(const b of blocks) {
    if(b.data)continue;
    for(const l of b.labels)entry.set(l.name,instructions.length);
    for(const row of b.rows)instructions.push(row);
  }
  for(const row of instructions) {
    const m=row.source.match(/^CALL\s+(?:(?:NZ|Z|NC|C|PE|PO|P|M),\s*)?(\w+)$/i);
    if(m)roots.add(m[1].toUpperCase());
  }
  if(!Number.isInteger(scratchWords)||scratchWords<1||scratchWords>255)throw Error('Invalid scratch save width');
  const effects=new Map([['M19_SAVE_SCRATCH',scratchWords],['M19_RESTORE_SCRATCH',-scratchWords]]),reports=[];
  for(const root of roots) {
    if(effects.has(root))continue; // Explicit resident pair, separately exercised.
    const todo=[[entry.get(root),0]],seen=new Set();let maximum=0,indirect=0;
    while(todo.length) {
      let [at,depth]=todo.pop();const key=at+':'+depth;
      if(seen.has(key))continue;seen.add(key);
      const row=instructions[at];if(!row)throw Error(`Stack audit escaped ${root}`);
      const s=row.source.toUpperCase(),location=`${row.file}:${row.line}`;
      if(/^LD SP,/.test(s))continue; // Terminal/reset discards frames deliberately.
      if(/^PUSH /.test(s))depth++;
      if(/^POP /.test(s))depth--;
      const call=s.match(/^CALL\s+(?:(?:NZ|Z|NC|C|PE|PO|P|M),\s*)?(\w+)$/);
      if(call)depth+=effects.get(call[1])??0;
      if(depth<0||depth>256)throw Error(`Unbalanced CPU stack in ${root} at ${location}`);
      maximum=Math.max(maximum,depth);
      const jump=s.match(/^(JP|JR|DJNZ)\s+(?:(NZ|Z|NC|C|PE|PO|P|M),\s*)?(\w+)$/);
      if(jump) {
        if(!entry.has(jump[3]))throw Error(`Unknown stack branch ${jump[3]}`);
        todo.push([entry.get(jump[3]),depth]);
        if(!jump[2]&&jump[1]!=='DJNZ')continue;
      }
      if(/^RET(?:\s|$)/.test(s)) {
        if(depth)throw Error(`Unbalanced RET in ${root} at ${location}: ${depth} words`);
        if(s==='RET')continue;
      }
      if(s==='HALT')continue;
      if(s==='JP (HL)'){indirect++;continue;}
      todo.push([at+1,depth]);
    }
    reports.push({entry:root,maxLocalStackWords:maximum,indirectExits:indirect});
  }
  return {entries:reports.length,residentEffects:Object.fromEntries(effects),reports};
}

export function linkRuntime(output='build/bank/runtime', expanded=expandAssembly('runtime/m20.asm')) {
  fs.mkdirSync(output,{recursive:true});
  const equ=[],blocks=[],labels=new Map();
  let current=null,pending=[];
  for(const row of expanded) {
    let s=instruction(row.source); if(!s) continue;
    if (/^\w+\s+EQU\s/i.test(s)) { equ.push(s.replace(/^IMAGE_HEADER\s+EQU\s+.+/i,'IMAGE_HEADER EQU 0xF010').replace(/^ABI_VERSION\s+EQU\s+.+/i,'ABI_VERSION EQU 22'));continue; }
    if (/^(ORG|ENTRY)\s/i.test(s)) continue;
    if(row.file==='runtime/m20.asm') continue; // Outer placement belongs to this linker.
    const match=s.match(/^(\w+):\s*(.*)$/);
    if(match && !match[2] && current?.data && /_end$/i.test(match[1])) {
      current.rows.push({...row,source:match[1]+':'});labels.set(match[1].toUpperCase(),current);continue;
    }
    if(match) { pending.push({name:match[1].toUpperCase(),...row}); s=match[2];current=null; }
    if(!s) continue;
    if(!current) {
      if(!pending.length) throw Error(`Unlabelled section at ${row.file}:${row.line}`);
      const stem=path.basename(row.file).replace(/\.(inc|asm)$/,'');
      let group=groups.findIndex(g=>g.includes(stem));
      const data=/^(DB|DW|DEFB|DEFW|DS)\s/i.test(s);
      if(data && stem!=='parser-tables') group=-1;
      if(pending.some(l=>residentNames.has(l.name.toLowerCase()))) group=-1;
      if(stem==='substr-alias-state') group=-1;
      if(group<0&&!data&&!pending.some(l=>residentNames.has(l.name.toLowerCase()))&&stem!=='substr-alias-state') throw Error(`Unassigned code: ${row.file}:${row.line}`);
      current={labels:pending,rows:[],group,data};pending=[];blocks.push(current);
      for(const label of current.labels) { if(labels.has(label.name)) throw Error(`Duplicate label ${label.name}`);labels.set(label.name,current); }
    }
    current.rows.push({...row,source:s});
  }
  const taken=new Set();
  for(const block of blocks) for(const row of block.rows) {
    if(/^(CALL|JP|JR|DJNZ)\s/i.test(row.source)) continue;
    for(const t of tokens(row.source)) if(labels.has(t)&&!labels.get(t).data&&labels.get(t).group>=0)taken.add(t);
  }
  // Entry and test entry points have stable resident addresses as well.
  taken.add('M2_BOOT'); taken.add('BOOT');
  for(const [name,block] of labels) if(name.startsWith('M14_READ_'))taken.add(name);
  const sources=Array.from({length:9},()=>[]),referenced=new Set(),transfers=[];
  function branch(op,target,from,serial,condition) {
    target=target.toUpperCase(); const dest=labels.get(target);
    if(!dest) throw Error(`Unknown branch ${target}`);
    if(dest.data) throw Error(`Branch to data ${target}`);
    const symbol='impl_'+target;
    // A local CALL also needs a saved return map: its callee may tail-transfer
    // into another bank. Local jumps do not create a call frame.
    if((dest.group===from&&op!=='CALL')||dest.group<0) return [`${op==='JR'?'JP':op} ${condition?condition+',':''}${symbol}`];
    const prefix=condition?[`JR ${inverse[condition]},link_skip_${serial}`]:[];
    const bank=0x8002+dest.group*2;
    transfers.push({from,to:dest.group,target,kind:op});
    return [...prefix,`CALL ${op==='CALL'?'bank_call':'bank_jump'}`,`DW ${bank},${symbol}`,...(condition?[`link_skip_${serial}:`]:[])];
  }
  let serial=0;
  for(let i=0;i<blocks.length;i++) {
    const b=blocks[i],out=sources[b.group+1];
    for(const l of b.labels) out.push((b.data?'':'impl_')+l.name+':');
    for(const row of b.rows) {
      const s=row.source;out.push(`; ${row.file}:${row.line}`);
      const m=s.match(/^(CALL|JP|JR)\s+(?:(NZ|Z|NC|C|PO|PE|P|M),\s*)?(\w+)$/i);
      if(m) out.push(...branch(m[1].toUpperCase(),m[3],b.group,serial++,m[2]?.toUpperCase()));
      else if(/^DJNZ\s/i.test(s)) {
        const id=serial++;out.push(`DJNZ link_taken_${id}`,`JP link_skip_${id}`,`link_taken_${id}:`,...branch('JP',s.split(/\s+/)[1],b.group,serial++),`link_skip_${id}:`);
      } else {
        if(/^(CALL|JP|JR|DJNZ)\s/i.test(s)&&!/^JP\s+\(HL\)$/i.test(s))throw Error(`Unsupported control transfer: ${row.file}:${row.line}: ${s}`);
        let rewritten=s;
        for(const t of tokens(s)) {
          const dest=labels.get(t);if(!dest)continue;
          if(dest.data&&dest.group>=0&&dest.group!==b.group) throw Error(`Direct cross-page data reference ${t}: ${row.file}:${row.line}`);
          if(!dest.data&&dest.group<0) rewritten=rewritten.replace(new RegExp(`\\b${t}\\b`,'gi'),'impl_'+t);
          referenced.add(t);
        }
        out.push(rewritten);
        if(/^LD SP,CPU_STACK_TOP$/i.test(s))out.push('CALL bank_discard_frames');
      }
    }
    const next=blocks[i+1],last=b.rows.at(-1).source;
    const terminal=/^(?:RET|RETI|RETN|HALT)$|^(?:JP|JR)\s+(?:\w+|\(HL\)|\(IX\)|\(IY\))$/i.test(last);
    if(!b.data&&next&&!terminal&&next.group!==b.group) {
      if(next.data) throw Error(`Fallthrough into data: ${b.labels[0].name}`);
      out.push(...branch('JP',next.labels[0].name,b.group,serial++));
    }
  }
  const gate=fs.readFileSync('runtime/bank/gateway.inc','utf8');
  const bootstrap=`ORG 0\nDI\nLD SP,CPU_STACK_TOP\nXOR A\nLD (BANK_DEPTH),A\nJP M2_BOOT\n`;
  const stubs=[...taken].sort().flatMap(name=>[`${name}:`,`CALL bank_call`,`DW ${0x8002+labels.get(name).group*2},impl_${name}`,'RET']);
  const profile='\nBOOT_DESCRIPTOR:\nDW 0x4D42,1,4096,0,256,0x8000,64,16\n';
  const sections=[bootstrap+gate+'\n'+sources[0].join('\n')+'\n'+stubs.join('\n')+profile,...sources.slice(1).map(s=>'ORG 0x2000\n'+s.join('\n'))];
  const base=equ.join('\n')+'\nBANK_DEPTH EQU 0xF000\nBANK_TARGET_PAGE EQU 0xF002\nBANK_TARGET_ADDR EQU 0xF004\n';
  const allSymbols=new Set([...labels].map(([name,b])=>(b.data?'':'IMPL_')+name));
  taken.forEach(s=>allSymbols.add(s));
  for(const s of gate.matchAll(/^(\w+):/gm))allSymbols.add(s[1].toUpperCase());
  let values=Object.fromEntries([...allSymbols].map(s=>[s,0x2000])),images;
  for(let pass=0;pass<4;pass++) {
    images=sections.map((source,group)=>{
      const local=new Set([...source.matchAll(/^(\w+):/gm)].map(m=>m[1].toUpperCase()));
      const imports=[...allSymbols].filter(s=>!local.has(s)).map(s=>`${s} EQU ${values[s]}`).join('\n');
      const full=base+'\n'+imports+'\n'+source;
      fs.writeFileSync(`${output}/section-${group}.asm`,full);
      return assembleSource(full,`build/bank/section-${group}.asm`);
    });
    const next={...values}; images.forEach((im,i)=>{const local=new Set([...sections[i].matchAll(/^(\w+):/gm)].map(m=>m[1].toUpperCase()));for(const [s,v] of Object.entries(symbolsOf(im)))if(local.has(s))next[s]=v;});
    if(JSON.stringify(next)===JSON.stringify(values))break;
    if(pass===3)throw Error('Link addresses did not converge');values=next;
  }
  const assembledSymbols=symbolsOf(images[0]);
  const stackAudit=auditStackContracts(blocks,taken,(assembledSymbols.STR_SCRATCH_END-assembledSymbols.M20_STATE_BASE)/2);
  fs.mkdirSync(output,{recursive:true});
  const pages=[],placements=[];
  images.forEach((im,i)=>{
    const origin=i===0?0:0x2000,end=Math.max(...im.listing.map(r=>r.address+r.bytes.length));
    if(end>origin+8192)throw Error(`Section ${i} overflows pair: ${end-origin} bytes`);
    writeArtifacts(im,`${output}/section-${i}`);
    placements.push({section:i,firstPage:0x8000+i*2,origin,bytes:end-origin});
    for(let half=0;half<2;half++) {
      const bytes=new Uint8Array(4096).fill(255);
      for(const row of im.listing)for(let j=0;j<row.bytes.length;j++){const pos=row.address+j-origin-half*4096;if(pos>=0&&pos<4096)bytes[pos]=row.bytes[j];}
      pages.push({id:0x8000+i*2,half,bytes});
    }
  });
  const symbolLocations=Object.fromEntries([...labels].map(([name,b])=>{
    const address=values[(b.data?'':'IMPL_')+name],firstPage=b.group<0?0x8000:0x8002+b.group*2;
    const position=address-(b.group<0?0:0x2000);
    return [name,{address,firstPage,page:firstPage+(position>>>12),offset:position&4095}];
  }));
  const symbols=symbolsOf(images[0]),boot=symbols.BOOT_DESCRIPTOR;
  const manifest={version:1,abi:22,entry:0,bootProfile:{page:0x8000+(boot>>>12),offset:boot&4095,cpuAddress:boot,bytes:16},placements,transfers,stackAudit,symbols,locations:symbolLocations,pages:pages.map(p=>({id:p.id+p.half,bytes:[...p.bytes]}))};
  fs.writeFileSync(`${output}/image.json`,JSON.stringify(manifest)+'\n');
  return manifest;
}
if(process.argv[1]?.endsWith('/link-runtime.mjs')) { const m=linkRuntime();console.log(m.placements); }
