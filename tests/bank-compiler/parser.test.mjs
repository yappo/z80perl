import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {execFileSync,spawnSync} from 'node:child_process';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {word} from '../bank-b4/fixture.mjs';
import {load,save,finish} from '../bank-runtime/fixture.mjs';
const report=JSON.parse(fs.readFileSync('build/bank/parser/parser-report.json','utf8'));
const c=fs.readFileSync('build/bank/parser/parser.c','utf8');
const translation=[...c.match(/\byytranslate\[\]\s*=\s*\{([^}]+)\}/s)[1].matchAll(/-?\d+/g)].map(m=>Number(m[0]));
// The compiled native Bison parser is a test oracle only. Semantic actions
// remain empty here; production actions and lexer will execute on the Z80.
const source='#include <stdio.h>\n#include <stdlib.h>\nint yylex(void);\nvoid yyerror(const char *);\n'+c.replace('  switch (yyn)','  printf("%d,", yyn);\n  switch (yyn)')+`\nstatic int at=1, count;static char **args;\nint yylex(void){printf("-1,");return at<count?atoi(args[at++]):0;}\nvoid yyerror(const char *s){(void)s;}\nint main(int argc,char **argv){count=argc;args=argv;return yyparse();}\n`;
fs.mkdirSync('build/bank/parser/parser-oracle',{recursive:true});fs.writeFileSync('build/bank/parser/parser-oracle/parser.c',source);
execFileSync('cc',['-std=c99','-O1','build/bank/parser/parser-oracle/parser.c','-o','build/bank/parser/parser-oracle/parser']);
const tokens=names=>names.map(n=>{const t=report.tokens['TOK_'+n];assert.ok(Number.isInteger(t),n);return t;});
const oracle=stream=>{const r=spawnSync('build/bank/parser/parser-oracle/parser',stream.map(t=>String(translation.indexOf(t))),{encoding:'utf8'});assert.ok([0,1].includes(r.status),r.stderr);const events=r.stdout.split(',').filter(Boolean).map(Number);return {status:r.status,events,reductions:events.filter(x=>x>=0)};};
function parse(stream,{repeatPending=false}={}){
 const init='LD HL,128\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init\nCALL unit32_init\nCALL compile32_init';
 const f=kernelFixture(`${init}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}\nCALL compile32_new\nJP C,failed\n${save('0xE804')}\n${load('0xE800')}\nCALL unit32_release\nJP C,failed\n${load('0xE804')}\nCALL compile32_view\nJP C,failed\nLD HL,tokens\nLD (0xE80C),HL
parse_next:\nCALL parser32_next\nJR C,parse_done\nCP 3\nJR Z,parse_accepted\nCP 2\nJR Z,parse_reduce
LD A,255\nOUT (0xF0),A\nOUT (0xF0),A\nLD HL,(0xE80C)\nLD E,(HL)\nINC HL\nLD D,(HL)\nINC HL\nLD (0xE80C),HL\nLD (CC32_TOKEN),DE\nCALL parser32_feed\nJR C,parse_done\nJR parse_next
parse_reduce:\n${repeatPending?'CALL parser32_next\nJP C,failed\nCP 2\nJR NZ,invalid_event':''}\nLD HL,(CC32_RULE)\nLD A,L\nOUT (0xF0),A\nLD A,H\nOUT (0xF0),A\nCALL parser32_reduce_done\nJR C,parse_done\nJR parse_next
parse_accepted:\nXOR A
parse_done:\nLD (0xE820),A\nCALL parser32_next\nLD (0xE821),A\nLD HL,12\nCALL exec32_map\n${load('0xE804')}\nCALL compile32_delete\nJP C,failed\n${finish}\ninvalid_event:\nLD A,99\nJP failed\ntokens:\nDW ${[...stream,0,0].join(',')}`,{maxTstates:250_000_000});
 f.machine.run();assert.equal(f.machine.exitCode,0,JSON.stringify(f.machine.result()));assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);assert.equal(f.memory.mapping[4],4);assert.equal(f.memory.mapping[12],12);
 const result=f.memory.read(0xE820);assert.equal(f.memory.read(0xE821),result||3);
 const events=Array.from({length:f.machine.stdout.length/2},(_,i)=>(f.machine.stdout[i*2]|f.machine.stdout[i*2+1]<<8)<<16>>16);return {status:result,events,reductions:events.filter(x=>x>=0)};
}
const cases=[
 ['empty program',[]],
 ['literal print',['PRINT','INT','SEMI']],
 ['arithmetic and declaration',['MY','VAR','EQUAL','INT','PLUS','INT','STAR','INT','SEMI','PRINT','VAR','SEMI']],
 ['conditional alternatives',['IF','LPAREN','VAR','RPAREN','LBRACE','PRINT','STRING','SEMI','RBRACE','ELSIF','LPAREN','VAR','RPAREN','LBRACE','SEMI','RBRACE','ELSE','LBRACE','PRINT','INT','RBRACE']],
 ['while and scope',['WHILE','LPAREN','VAR','RPAREN','LBRACE','MY','VAR','SEMI','INC','VAR','SEMI','RBRACE']],
 ['sub and closure',['SUB','IDENT','LBRACE','RETURN','SUB','LBRACE','VAR','RBRACE','RBRACE']],
 ['list blocks',['PRINT','SORT','LBRACE','VAR','NCMP','VAR','RBRACE','MAP','LBRACE','VAR','RBRACE','AVAR','SEMI']],
 ['broken expression',['PRINT','PLUS','SEMI']],
 ['missing scope terminator',['LBRACE','MY','VAR','SEMI']],
 ['unmatched closer',['RBRACE']],
];
for(const [name,names] of cases)test(`Z80 shift/reduce matches native Bison for the ${name} token stream`,()=>{
 const stream=tokens(names),expected=oracle(stream),actual=parse(stream,{repeatPending:true});assert.equal(expected.status,['broken expression','missing scope terminator','unmatched closer'].includes(name)?1:0);assert.equal(actual.status,expected.status?29:0);assert.deepEqual(actual.events,expected.events);
});
test('nested expression tokens grow the managed parser vector across physical pages',()=>{
 const stream=tokens(['PRINT',...Array(90).fill('LPAREN'),'INT',...Array(90).fill('RPAREN'),'SEMI']);const expected=oracle(stream),actual=parse(stream);assert.equal(expected.status,0);assert.equal(actual.status,0);assert.deepEqual(actual.events,expected.events);
});

for(const body of ['CALL parser32_feed','CALL parser32_reduce_done','CALL parser32_next\nLD HL,65535\nLD (CC32_TOKEN),HL\nCALL parser32_feed'])test(`parser API rejects out-of-order or invalid requests: ${body.split('\n').at(-1)}`,()=>{
 const f=kernelFixture(`LD HL,128\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init\nCALL unit32_init\nCALL compile32_init\nCALL unit32_new\nJP C,failed\n${save('0xE800')}\nCALL compile32_new\nJP C,failed\n${save('0xE804')}\n${load('0xE800')}\nCALL unit32_release\nJP C,failed\n${load('0xE804')}\nCALL compile32_view\nJP C,failed\n${body}\nOUT (0xF0),A\nCALL parser32_next\nOUT (0xF0),A\nLD HL,12\nCALL exec32_map\n${load('0xE804')}\nCALL compile32_delete\nJP C,failed\n${finish}`);
 f.machine.run();assert.equal(f.machine.exitCode,0,JSON.stringify(f.machine.result()));assert.deepEqual(f.machine.stdout,[30,30]);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
});
