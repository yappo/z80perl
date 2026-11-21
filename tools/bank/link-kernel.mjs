import {generateWordMoves} from './word-moves.mjs';
import fs from 'node:fs';
import {unicodeTables} from './unicode-tables.mjs';
import {parserTables} from './parser-tables.mjs';
import {semanticActions} from './semantic-actions.mjs';
import {assembleSource,symbolsOf,writeArtifacts} from '../../build/bank/tools.mjs';

const groups=[
  ['page-allocator','small-allocator','id-directory','id-record-cache','buffer','record','vector','value','value-stack','scalar-resolve'],
  ['weak-references','array','hash','hash-index','unicode-hash','value-copy','string','element-alias','collection-transfer'],
  ['unit','execution-op-storage','code','binding','pad','pad-layout','pad-storage','execution-context','function','anonymous-code'],
  ['scalar-access','runops','integer-temporary','integer-arithmetic','scalar-ops','list-ops','array-ops','list-assignment'],
  ['reference-ops','string-ops','index-ops','substr-range','substr-ops','substr-alias','substr-inplace'],
  ['call-ops','named-ops','diagnostic-ops','warn-output','does-ops'],
  ['loop-ops','list-block-ops','sort-ops','warning-numeric','warning-element','warning-print','warning-conversion'],
  ['compile-context','compiler-storage','parser-table-readers','parser-table-access','parser-engine','parser-lookahead','semantic-action-table','compiler-engine'],
  ['source-reader','lexer-storage','lexer','core-keywords'],
  ['compiler-symbols','compiler-pad-layout','semantic-variables','compiler-scope','compiler-tree','semantic-control','semantic-expressions'],
  ['compiler-value-context','semantic-lists','semantic-collections','semantic-references','semantic-strings','semantic-foreach','semantic-list-operators','compiler-sort'],
  ['compiler-functions','semantic-subroutines','compiler-folding','compiler-integer-draft','compiler-inline-integer','compiler-constant-sub','compiler-prototype','semantic-random'],
  ['compiler-work','compiler-collect','compiler-package','semantic-package','semantic-symbols','regex-compile'],
  ['machine-entry','machine-diagnostic','strict-diagnostics','compiler-errors','module-sources'],
  ['id-directory-scan'],
  ['buffer-transfer','id-directory-mutation','id-record-cache-mutation','translate-ops','errno-ops'],
  ['sort-merge','sort-resume','sort-perl','caller-arguments'],
  ['variable-ops','local-ops','glob-ops','glob-warnings'],
  ['object-ops','caller-ops','semantic-objects','stash','method-resolution','method-key'],
  ['module-runtime','semantic-modules','semantic-regex','regex-ops'],
  ['module-paths','destructor-state','destructor-ops'],
  ['exception-ops','semantic-exceptions','regex-captures'],
  ['phase-ops','semantic-phases','semantic-split','split-ops','semantic-substitute','semantic-translate'],
  ['diagnostic-hooks','regex-match','regex-global','pos-ops','regex-metadata','substitute-ops'],
  ['semantic-basic','basic-ops','array-last','random-ops'],
  ['semantic-range','range-ops','inheritance-mutation','universal-ops','autoload-ops'],
  ['global-symbols','core-symbols','package-symbols','symbolic-ops','symbol-lexer','semantic-symbolic','forward-ops'],
  ['version-values','version-runtime','version-objects','lexical-hints','lexical-hash','lexical-hash-elements'],
  ['numeric64','numeric-float','numeric-operations','numeric-compare','numeric-convert','numeric-bit','numeric-update','numeric-value','numeric-cache'],
  ['numeric-decimal-core','numeric-format','numeric-parse','numeric-lexer','numeric-integer-parse'],
  ['warning-state','warning-syntax','warning-category','warning-compile','warning-void','warning-pretty','warning-shadow','warning-once','semantic-eval','string-eval','eval-replacement-lexer','semantic-eval-replacement'],
  ['stash-mutation','stash-expand'],
  ['code-roots','compiled-symbols'],
  ['package-routing','hash-ops','string-intern'],
  ['semantic-bytes','byte-ops','vec-ops','format-common','sprintf-ops','pack-ops','pack-warning'],
  ['filesystem-device','filesystem-directory','filesystem-data'],
  ['io-value','semantic-io','io-handles','io-ops','io-read','io-position','io-print','io-lexer','io-diagnostics','io-record-errors'],
  ['io-streams','io-standard','io-records','io-separator'],
  ['semantic-core','semantic-readline'],
  ['module-files','io-data','module-data','io-argv','io-argv-warning'],
  ['io-close-warning','value-initialize','native-initialize'],
  ['unicode-codec','unicode-values','unicode-ops','unicode-property','module-trivia','unicode-strings','unicode-package','unicode-substr','unicode-index','unicode-symbols'],
  ['unicode-regex','unicode-fold'],
  ['unicode-io','unicode-io-warning','unicode-warning'],
  ['reference-native'],
  ['io-duplication','io-layers','io-autoflush'],
  ['code-prototypes','file-tests','labels','undef-code'],
  ['heredoc-lexer','platform-globals','callback-caller','line-directive'],
  ['regex-backreference','list-native'],
  ['chomp','chop','pack-wide','logical-xor'],
  ['clock','sleep','lexer-tail','mro-native'],
  ['uppercase','quotemeta','reverse','exit','global-phase'],
  ['callback-method','semantic-tie','tied-hash','lexer-name-cache'],
  ['quote-lexer','quote-elements','quote-transform','byte-lexer','unicode-lexer','regex-lexer','replacement-lexer'],
  ['unicode-prototype','prototype-storage','prototype-diagnostics','unicode-core','unicode-diagnostics','unicode-module'],
];
const entryNames=['fs45_mount','fs45_open','fs45_close','fs45_mkdir','fs45_read','fs45_write','fs45_seek','fs45_length','module32_register','module32_open','module32_close','machine32_boot','machine32_initialize','machine32_enter','machine32_source','machine32_compile','machine32_compile_finish','machine32_execute','machine32_restore','machine32_commit','machine32_close','unit32_drop_source','input32_unit','mm_init','mm_page_alloc','mm_page_free','mm_small_init','mm_small_alloc','mm_small_free',
  'id_dir_init','id_dir_get','id_dir_put','id_dir_delete','id_namespace_init','id_new','id_get','id_remove',
  'buf_init','buf_new','buf_retain','buf_release','buf_page','buf_fill','buf_copy',
  'record_init','record_new','record_delete','record_view','sv32_init','sv32_new','sv32_view',
  'sv32_retain','sv32_release','sv32_make_iv','sv32_make_pv','sv32_make_rv',
  'vec_append','vec_init','vec_new','vec_delete','vec_length','vec_resize','vec_get','vec_read','vec_write',
  'av32_new','av32_get','av32_set','av32_pop','av32_shift','av32_length','av32_insert_owned','collection32_exchange',
  'vec_chunk','sv32_clone','sv32_clone_readonly','sv32_assign','buf_length','buf_compare',
  'hv32_new','hv32_get','hv32_set','hv32_exists','hv32_delete','hv32_length',
  'pv32_slice','pv32_concat','pv32_splice','av32_ensure','hv32_ensure',
  'alias32_array','alias32_hash','alias32_resolve',
  'unit32_init','unit32_new','unit32_view','unit32_retain','unit32_release',
  'unit32_new_op','unit32_new_location','op32_view','op32_delete','location32_view',
  'unit32_check_op','unit32_adopt_constant','unit32_constant','unit32_forget_constant','cv32_new','cv32_capture_add','cv32_capture_get',
  'stack32_push','stack32_push_owned','stack32_pop','stack32_peek','stack32_truncate',
  'scalar32_number','scalar32_truth','scalar32_print','scalar32_string','scalar32_key',
  'exec32_init','exec32_new','exec32_view','exec32_delete','exec32_run',
  'binding32_init','binding32_new','binding32_view','binding32_read',
  'function32_init','function32_new','function32_view','function32_read','function32_define','function32_capture_add','cv32_from_function',
  'compile32_init','compile32_new','compile32_view','compile32_delete','compile32_push','compile32_reduce_begin','compile32_rhs','compile32_reduce_end',
  'pad32_new','pad32_get','pad32_set','pad32_ensure','pad32_leave','substr32_range','substr32_new','substr32_read','substr32_write'];
const inverse={Z:'NZ',NZ:'Z',C:'NC',NC:'C',PE:'PO',PO:'PE',P:'M',M:'P'};
const firstPage=0x8002;

// Match the assembler's quote/escape rules, including the AF' register.
// Linker checks must inspect instructions, not colons or names inside DB text.
export function kernelLine(line){
  let quote=null,code='';
  for(let i=0;i<line.length;i++){
    const ch=line[i];
    if(quote){
      code+=' ';
      if(ch==='\\'){i++;code+=' ';}
      else if(ch===quote)quote=null;
    }else if(ch==='"'||ch==="'"&&!/[A-Za-z0-9_.$?']/.test(line[i-1]??'')){
      quote=ch;code+=' ';
    }else if(ch===';')return {source:line.slice(0,i).trim(),code:code.trim()};
    else code+=ch;
  }
  if(quote)throw Error('Unterminated kernel string literal: '+line);
  return {source:line.trim(),code:code.trim()};
}

// Moving a call into another ROM must not change the address it reads, the
// stack frame it sees, or its I/O. Named immediate ABI constants are allowed.
export function canInlineRegisterInstruction(instruction, owners) {
  if (!/^(LD|INC|DEC|ADD|ADC|SBC|SUB|XOR|AND|OR|CP|BIT|SET|RES|EX|RLCA|RRCA|RLA|RRA|SRL|SLA|RL|RR|SCF|CCF|CPL)\b/i.test(instruction)) return false;
  if (/[()$']|\b(?:SP|PC|I|R)\b/i.test(instruction)) return false;
  const words = instruction.match(/[a-zA-Z_]\w*/g) ?? [];
  return !words.some(word => owners.has(word.toUpperCase()));
}

// D148: copied helpers may reference only resident code or another local copy.
// Reject indirect transfers and embedded addresses instead of emitting a raw
// call into whichever unrelated ROM happens to be selected.
export function validateLocalHelper(name,rows,owners,localNames){
  for(const {code} of rows.slice(1)){
    if(/^(CALL|JP|JR|DJNZ)\s/i.test(code)&&!/^CALL\s+\w+$/i.test(code))
      throw Error('Unsupported local helper transfer '+name+': '+code);
    for(const token of code.match(/[A-Za-z_]\w*/g)??[]){
      const target=token.toUpperCase(),owner=owners.get(target);
      if(owner!==undefined&&owner!==0&&!localNames.has(target))
        throw Error('Cross-group local helper reference '+name+': '+target);
    }
  }
  if(rows.at(-1)?.code.toUpperCase()!=='RET')throw Error('Local helper must end in RET: '+name);
}

// Shrink only when the assembled relative displacement is representable.
export function relaxKernelLoops(body,listing,symbols){
  for(let j=0;j<listing.length;j++){
    const row=listing[j],m=row.source.match(/^DJNZ (kernel_loop_\w+)$/i);
    if(!m)continue;
    const target=listing[j+2]?.source.match(/^JP (\w+)$/i)?.[1];
    if(!target)throw Error('Malformed DJNZ trampoline');
    const displacement=symbols[target.toUpperCase()]-(row.address+2);
    if(!Number.isInteger(displacement))throw Error('Missing DJNZ target');
    if(displacement < -128 || displacement > 127)continue;
    const label=m[1],old=`DJNZ ${label}\nJP ${label}_skip\n${label}:\nJP ${target}\n${label}_skip:`;
    if(!body.includes(old))throw Error('Missing DJNZ trampoline source');
    body=body.replace(old,`DJNZ ${target}`);
  }
  return body;
}

// Cross-group tail branches use CALL+RET: restore the source mapping before
// returning through a local caller. Same-group calls can therefore stay direct.
// This links Z80 assembly only; no runtime allocation runs on the host.
export function linkKernel(image,output='build/bank/runtime',{sourceDirectory='runtime/bank'}={}) {
  // Measure the linked banks, including relaxed branches, before trading ROM
  // space for shorter execution. The sizing pass does not modify the image.
  const sizes = emitKernel(image, output, sourceDirectory, null);
  return emitKernel(image, output, sourceDirectory, sizes);
}

function emitKernel(image, output, sourceDirectory, sizes) {
  const readSource=name=>fs.readFileSync(sourceDirectory+'/'+name+'.inc','utf8');
  const parser=parserTables(firstPage+groups.length*2),actions=semanticActions();
  const read=name=>name==='parser-table-readers'?parser.reader:name==='semantic-action-table'?actions.source:readSource(name);
  const unicode=unicodeTables(parser.metadata.firstPage+parser.metadata.pageCount);
  const constants=[...unicode.constants],owners=new Map(),bodies=groups.map(()=>[]);
  for(const [group,files] of [[-1,['memory-abi']],...groups.entries()])for(const file of files){
    for(const [i,line] of read(file).split('\n').entries()){
      const {source,code}=kernelLine(line);if(!source)continue;
      if(/^\w+\s+EQU\s/i.test(source)){constants.push(source);continue;}
      if(group<0)throw Error('Unexpected ABI instruction: '+source);
      const label=source.match(/^(\w+):\s*$/);
      if(label){const name=label[1].toUpperCase();if(owners.has(name))throw Error('Duplicate kernel label '+name);owners.set(name,group);}
      else if(code.includes(':'))throw Error('Unsupported inline kernel label: '+source);
      bodies[group].push({source,code,file,line:i+1});
    }
  }
  // Both tiny I/O helpers are emitted from the same source in each group.
  // Their callers keep results in alternate registers while restoring window
  // 5. A bank gate here would corrupt those live alternate registers.
  // Keep these short record accessors beside their callers. Data lookup and
  // ownership checks still execute in resident record_view.
  // These straight-line leaves use only registers and the caller's address.
  // Keeping one source and emitting local copies avoids a ROM round trip.
  const wrapperNames=['UNIT32_VIEW','OP32_VIEW','LOCATION32_VIEW','BINDING32_VIEW','BINDING32_READ','FUNCTION32_VIEW','FUNCTION32_READ','NAMED32_READ_ID','BYTE32_MAP','U64_COPY','N39_COPY_SLOT'];
  const localIo=new Set(['MM_MAP5','MM_GET5',...wrapperNames]),pageSource=read('page-allocator');
  const wrappers=new Map(wrapperNames.map(name=>{
    const rows=bodies[owners.get(name)],start=rows.findIndex(r=>r.source.toUpperCase()===name+':');
    if(start<0)throw Error('Missing local record helper '+name);
    let end=start+1;while(end<rows.length&&!/^[A-Za-z_]\w*:$/.test(rows[end].source))end++;
    const body=rows.slice(start,end);
    validateLocalHelper(name,body,owners,localIo);
    return [name,body.map(r=>r.source).join('\n')];
  }));
  const ioSource=pageSource.slice(pageSource.indexOf('mm_map5:'),pageSource.indexOf('mm_bit:'));
  const residentOrigin = image.placements[0].bytes;
  const leaves = new Map();
  for (const rows of bodies) {
    for (let index = 0; index < rows.length; index++) {
      const label = /^(\w+):$/.exec(rows[index].source);
      if (!label) continue;
      const instructions = [];
      for (const row of rows.slice(index + 1, index + 12)) {
        const instruction = row.source;
        if (instruction === 'RET') {
          if (instructions.length) leaves.set(label[1].toUpperCase(), instructions);
          break;
        }
        if (!canInlineRegisterInstruction(instruction, owners)) break;
        instructions.push(instruction);
      }
    }
  }
  const transfers=[];
  const generated=bodies.map((rows,group)=>{
    const out=[];let serial=0;
    let room = sizes ? Math.max(0, 8192 - sizes[group] - 64) : 0;
    for(const row of rows){
      const s=row.source;out.push('; runtime/bank/'+row.file+'.inc:'+row.line);
      const branch=s.match(/^(CALL|JP|JR)\s+(?:(NZ|Z|NC|C|PO|PE|P|M),\s*)?(\w+)$/i);
      if(branch){
        const [,op,condition,name]=branch,target=name.toUpperCase(),owner=owners.get(target);
        if(owner===undefined)throw Error('Unknown kernel branch '+name);
        const leaf = leaves.get(target);
        if (group && !condition && op.toUpperCase() === 'CALL' && leaf && room >= 4 * leaf.length) {
          out.push(...leaf);
          room -= 4 * leaf.length;
          continue;
        }
        if(owner===group||owner===0||localIo.has(target))out.push((op.toUpperCase()==='JR'&&!target.startsWith('STREAM32_')&&!target.startsWith('BULK32_')?'JP':op)+' '+(condition?condition+',':'')+name);
        else{
          const skip='kernel_skip_'+group+'_'+serial++;
          if(condition)out.push('JP '+inverse[condition.toUpperCase()]+','+skip);
          if(group){
            if(firstPage+owner*2>0x80fe||firstPage+group*2>0x80fe)throw Error('Known ROM pair outside gate range');
            out.push('CALL kernel_bank_call_known','DB '+((firstPage+owner*2)&255)+','+((firstPage+group*2)&255),'DW '+name);
          }else out.push('CALL kernel_bank_call','DW '+(firstPage+owner*2)+','+name);
          if(op.toUpperCase()!=='CALL')out.push('RET');
          if(condition)out.push(skip+':');
          transfers.push({from:group,to:owner,target,kind:op.toUpperCase()});
        }
      }else if(/^JP\s+\(HL\)$/i.test(s)){
        // runops dispatches through a local table in the current code pair.
        // Managed OP records never provide this CPU address.
        out.push(s);
      }else if(/^DJNZ\s+(stream32_(printable|comment)_byte|bulk32_copy)$/i.test(s)){
        // These page-local byte loops have assembler-checked relative ranges.
        // Keeping DJNZ avoids an extra JP for every source byte.
        out.push(s);
      }else if(/^DJNZ\s+/i.test(s)){
        const target=s.split(/\s+/)[1];if(owners.get(target.toUpperCase())!==group)throw Error('Cross-group DJNZ');
        const label='kernel_loop_'+group+'_'+serial++;out.push('DJNZ '+label,'JP '+label+'_skip',label+':','JP '+target,label+'_skip:');
      }else{
        if(/^(CALL|JP|JR|DJNZ)\s+/i.test(s))throw Error('Unsupported kernel transfer '+s);
        for(const token of row.code.match(/[A-Za-z_]\w*/g)??[]){const owner=owners.get(token.toUpperCase());if(owner!==undefined&&owner!==group&&owner!==0&&!localIo.has(token.toUpperCase()))throw Error('Cross-group address '+s);}
        out.push(s);
      }
    }
    if(group)out.push(ioSource);
    for(const [name,body] of wrappers)if(owners.get(name)!==group)out.push(body);
    const lines = out.join('\n').split('\n');
    if (sizes) generateWordMoves(lines, constants, room);
    return lines.join('\n');
  });
  let values=Object.fromEntries([...owners].map(([name])=>[name,0x2000])),assembled=[],sources=[];
  for(let pass=0;pass<32;pass++){
    sources=generated.map((body,group)=>{
      const imports=[...owners].filter(([name,owner])=>owner!==group&&!localIo.has(name)).map(([name])=>name+' EQU '+values[name]);
      return 'ORG '+(group===0?residentOrigin:'0x2000')+'\nkernel_bank_call EQU '+image.symbols.BANK_CALL+'\nkernel_bank_call_known EQU '+image.symbols.BANK_CALL_KNOWN+'\n'+constants.join('\n')+'\n'+imports.join('\n')+'\n'+body+'\n';
    });
    assembled=sources.map((source,i)=>assembleSource(source,'runtime/bank/kernel-'+i+'.asm'));
    const tables=assembled.map(symbolsOf),next=Object.fromEntries([...owners].map(([name,owner])=>[name,tables[owner][name]]));
    // Relax only proven in-range local loops. Shrinking preserves the range
    // of already relaxed branches; far loops retain their trampoline.
    let relaxed=false;
    for(const [group,im] of assembled.entries()){
      const body=relaxKernelLoops(generated[group],im.listing,tables[group]);
      if(body!==generated[group]){generated[group]=body;relaxed=true;}
    }
    if(!relaxed&&JSON.stringify(values)===JSON.stringify(next)){values=next;break;}
    values=next;if(pass===31)throw Error('Kernel addresses did not converge');
  }
  if (!sizes) {
    return assembled.map((bank, group) =>
      Math.max(...bank.listing.map(row => row.address + row.bytes.length)) - (group ? 0x2000 : 0));
  }
  for(const t of transfers)if(t.from&&!(values[t.target]>=0x2000&&values[t.target]<0x4000))throw Error('Known gate target outside code pair: '+t.target);
  const sections=assembled.map((im,i)=>{
    const origin=i===0?residentOrigin:0x2000,bytes=Math.max(...im.listing.map(r=>r.address+r.bytes.length))-origin,page=i===0?0x8000:firstPage+i*2;
    if(bytes>(i===0?8192-origin:8192))throw Error('Memory kernel section '+i+' exceeds its ROM pair: '+bytes);
    if(i&&image.placements.some(p=>page<p.firstPage+2&&p.firstPage<page+2))throw Error('Memory kernel page conflict');
    const pages=[new Uint8Array(4096).fill(255),new Uint8Array(4096).fill(255)];
    for(const row of im.listing)for(let j=0;j<row.bytes.length;j++){const at=(i===0?row.address:row.address-0x2000)+j;pages[at>>>12][at&4095]=row.bytes[j];}
    writeArtifacts(im,output+'/kernel-'+i);fs.writeFileSync(output+'/kernel-'+i+'.asm',sources[i]);
    if(i===0){
      if(image.placements[0].bytes>origin)throw Error('Resident gateway overlaps memory kernel');
      image.placements[0].bytes=origin+bytes;
      for(const row of im.listing)for(let j=0;j<row.bytes.length;j++){
        const at=row.address+j;image.pages.find(p=>p.id===0x8000+(at>>>12)).bytes[at&4095]=row.bytes[j];
      }
    }else{
      image.placements.push({section:'kernel-'+i,firstPage:page,origin,bytes});
      pages.forEach((p,j)=>image.pages.push({id:page+j,bytes:[...p]}));
    }
    // Include only labels physically emitted in this section, including the
    // duplicated I/O helpers and linker branches. Imported EQU values are not
    // executable locations here. These names do not alter machine bytes.
    const names=[...generated[i].matchAll(/^(\w+):\s*$/gm)].map(m=>m[1].toUpperCase());
    const table=symbolsOf(im);
    return {firstPage:page,origin:i===0?0:origin,codeOrigin:origin,bytes:i===0?origin+bytes:bytes,files:groups[i],
      codeSymbols:Object.fromEntries(names.map(name=>[name,table[name]]))};
  });
  image.pages.push(...parser.pages,...unicode.pages);
  image.unicodeTables=unicode.metadata;
  for(const [name,t] of Object.entries(unicode.metadata.tables))image.placements.push({section:"unicode-"+name,kind:"data",origin:0xD000,firstPage:t.firstPage,bytes:t.bytes,pageCount:Math.ceil(t.bytes/4096)});
  image.parserTables=parser.metadata;
  image.compilerActions={implemented:actions.implemented,pending:actions.pending};
  fs.writeFileSync(output+'/compiler-actions.inc',actions.source);
  image.placements.push({section:'compiler-tables',kind:'data',origin:0x4000,firstPage:parser.metadata.firstPage,bytes:parser.metadata.bytes,pageCount:parser.metadata.pageCount});
  fs.writeFileSync(output+'/compiler-tables.json',JSON.stringify(parser.metadata,null,2)+'\n');
  fs.writeFileSync(output+'/compiler-table-readers.inc',parser.reader);
  const symbols={...symbolsOf(assembled[0]),...values};
  image.kernel={version:3,firstPage,origin:0x2000,bytes:sections.reduce((n,s)=>n+s.bytes,0),minimumRamPages:17,symbols,sections,transfers,
    entries:Object.fromEntries(entryNames.map(name=>[name,values[name.toUpperCase()]])),
    entryPages:Object.fromEntries(entryNames.map(name=>[name,owners.get(name.toUpperCase())===0?0x8000:firstPage+owners.get(name.toUpperCase())*2])),
    symbolPages:Object.fromEntries([...owners].map(([name,owner])=>[name,owner===0?0x8000:firstPage+owner*2]))};
  for(const [name,address] of Object.entries(image.kernel.entries))if(!Number.isInteger(address))throw Error('Missing kernel entry '+name);
  fs.writeFileSync(output+'/image.json',JSON.stringify(image)+'\n');return image;
}
