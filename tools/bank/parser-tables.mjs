import fs from 'node:fs';
import {createHash} from 'node:crypto';

// Build-time extraction of the pinned Bison output. No Perl input is parsed
// here. Runtime table lookup, shifts/reductions and semantic actions are Z80.
export function parserTables(firstPage,{source=fs.readFileSync('build/bank/parser/parser.c','utf8'),report=JSON.parse(fs.readFileSync('build/bank/parser/parser-report.json','utf8'))}={}) {
  if(report.generator!=='bison (GNU Bison) 2.3')throw Error('Unexpected Bison version');
  if(!Number.isInteger(firstPage)||firstPage<0x8000||firstPage>0xffff)throw Error('Invalid parser table ROM page');
  const arrays={},tables={},data=[];
  for(const name of ['yypact','yydefact','yypgoto','yydefgoto','yytable','yycheck','yyr1','yyr2']){
    const match=source.match(new RegExp('\\b'+name+'\\[\\]\\s*=\\s*\\{([^}]+)\\}','s'));
    if(!match)throw Error('Missing Bison array '+name);
    const values=[...match[1].matchAll(/-?\d+/g)].map(m=>Number(m[0]));
    if(values.length!==report.arrays[name]||values.length>65535||values.some(v=>v< -32768||v>32767))throw Error('Bison table does not fit checked signed16 lookup: '+name);
    tables[name]={offset:data.length,length:values.length};arrays[name]=values;
    for(const v of values)data.push(v&255,(v>>>8)&255);
  }
  const count=Math.ceil(data.length/4096);
  if(firstPage+count>0x10000)throw Error('Parser ROM page overflow');
  const constants=Object.entries({...report.constants,...report.tokens}).map(([name,value])=>`${name} EQU ${value}`);
  const reader=[...constants];
  for(const [name,t] of Object.entries(tables)){
    reader.push(`table32_${name}:`,
      `LD DE,${t.length}`,'PUSH HL','OR A','SBC HL,DE','POP HL','JP NC,mm_range');
    const offset=t.offset%4096,page=firstPage+Math.floor(t.offset/4096);
    // The checked index cannot cross a page for these arrays. Emit the
    // proven constant page directly; larger arrays keep the general reader.
    if(offset+t.length*2<=4096)reader.push('ADD HL,HL',`LD DE,${0x4000+offset}`,
      'ADD HL,DE','EX DE,HL',`LD HL,${page}`,'JP table32_resolved');
    else reader.push(`LD DE,${offset}`,`LD BC,${page}`,'JP table32_word');
  }
  const metadata={generator:report.generator,grammar:report.grammar,grammarSha256:report.grammarSha256,
    firstPage,pageCount:count,bytes:data.length,encoding:'signed16-le',tables,
    sha256:createHash('sha256').update(Uint8Array.from(data)).digest('hex')};
  return {arrays,metadata,reader:reader.join('\n')+'\n',pages:Array.from({length:count},(_,i)=>({id:firstPage+i,bytes:Array.from({length:4096},(_,j)=>data[i*4096+j]??255)}))};
}
