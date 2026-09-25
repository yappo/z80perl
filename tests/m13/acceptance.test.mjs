import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {execute,observations,validateLayout,abi} from '../../tools/m13/observe.mjs';
const read=name=>JSON.parse(fs.readFileSync(`tests/m0/${name}.json`));
fs.mkdirSync('build/m13',{recursive:true});
const reference=path.resolve('build/m0/reference/perl-5.44.0');
const env={...Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL'))),LC_ALL:'C',LANG:'C'};
const version=spawnSync(reference+'/perl',['-I'+reference+'/lib','-e','print $^V'],{env});
assert.equal(version.status,0,'Build the pinned reference Perl first');assert.equal(version.stdout.toString(),'v5.44.0');
const comparisons=[];
function compare(source,expected,integer=false){
 const dir=fs.mkdtempSync(path.resolve('build/m13/perl-'));
 try{
  fs.writeFileSync(dir+'/case.pl',source);
  const r=spawnSync(reference+'/perl',['-I'+reference+'/lib',...(integer?['-Minteger']:[]),'case.pl'],{cwd:dir,env,timeout:5000});
  assert.equal(r.error,undefined);assert.equal(r.signal,null);
  const actual={stdout:r.stdout.toString(),stderr:r.stderr.toString(),termination:r.status===0?'normal':'abnormal'};
  assert.deepEqual(actual,expected);return {mode:integer?'integer':'normal',status:r.status,...actual};
 }finally{fs.rmSync(dir,{recursive:true});}
}
for(const c of read('reference-cases'))test('M0 contract on current core: '+c.id,()=>{
 const {o}=execute(c.id,c.source,{expected:c.expected});
 assert.equal(o.exitCode,c.expected.termination==='normal'?0:c.id==='divide_zero'?33:35);
 comparisons.push({id:c.id,...compare(c.source,c.expected,c.mode==='integer')});
});
for(const c of read('integer-vectors'))test('16-bit contract on current core: '+c.id,()=>{
 execute(c.id,c.source,{expected:{stdout:String(c.expected),stderr:'',termination:'normal',exitCode:0}});
});
// Two old rejection requirements were explicitly lifted by M13.
for(const c of read('rejected-cases').filter(c=>!['different_variables','variable_comparison','paren_call','empty_args','interpolation','compound_assignment','increment_expression','logical_condition','condition_assignment'].includes(c.id)))test('Rejected contract on current core: '+c.id,()=>{
 const {o}=execute(c.id,c.source,{expected:{stdout:c.expected_stdout,termination:c.expected_termination}});
 assert.ok(o.stderr.length>0);
 const codes=c.phase==='runtime_type'?[5]:c.phase==='subset'?[34]:c.phase==='binding'?[23]:c.phase==='lexical'?[21,23]:[21,22,23];
 assert.ok(codes.includes(o.exitCode),`${c.id}: unexpected code ${o.exitCode}`);
 if(c.phase==='runtime_type')assert.ok(o.traceCount>0);
 else {assert.equal(o.traceCount,0);assert.ok(!o.phases.some(p=>p.phase===2));}
});
const boundaries=[
 ['source4096',"print 1;#"+' '.repeat(4087),0,'1'],['source4097',"print 1;#"+' '.repeat(4088),20,''],
 ['pad128','my $x;'.repeat(128),0,''],['pad129','my $x;'.repeat(129),29,''],
 ['global128',Array.from({length:128},(_,i)=>`$n${i}++;`).join(''),0,''],['global129',Array.from({length:129},(_,i)=>`$n${i}++;`).join(''),30,''],
 ['sv256','print '+Array(256).fill('0').join(','),0,'0'.repeat(256)],['sv257','print '+Array(257).fill('0').join(','),25,''],
 ['op512','$n++;'.repeat(256),0,''],['op513','$n++;'.repeat(255)+'print();',26,''],
 ['nest17','while(0){'.repeat(17)+'print 1'+'}'.repeat(17),0,''],['nest18','while(0){'.repeat(18)+'print 1'+'}'.repeat(18),27,''],
];
for(const [id,source,code,stdout] of boundaries)test('Final core capacity: '+id,()=>{
 const {o}=execute(id,source,{expected:{exitCode:code,stdout,termination:code?'abnormal':'normal'}});
 if(code){assert.equal(o.traceCount,0);assert.ok(o.stderr.startsWith('Z80 '));assert.ok(!o.phases.some(p=>p.phase===2));}
 else assert.equal(o.stderr,'');
});
test('all assigned memory regions are disjoint and capacity constants agree',()=>validateLayout());
test('integrated demo agrees with fixed Perl and covers all three branches',()=>{
 const source=fs.readFileSync('examples/m7/core.pl','utf8');
 const expected={stdout:'unset=[]\nfresh=[], zero: 0\nfresh=[], one: 2\nfresh=[], two: 6\ninner=4\nouter=3, total=3\ndone\n',stderr:'still running\n',termination:'normal'};
 const {o}=execute('core-demo',source,{expected,full:true});
 assert.ok(o.pads.filter(p=>p.scope!==0).every(p=>p.value.tag===0));
 assert.equal(o.globals.find(g=>g.name==='$missing').materialized,false);
 assert.equal(o.globals.find(g=>g.name==='$total').value.integer,3);
 comparisons.push({id:'core-demo',...compare(source,expected)});
});
test('host trace retention does not change CPU execution or output',()=>{
 const source=fs.readFileSync('examples/m7/core.pl','utf8');
 const kept=execute('trace-retained',source,{traceLimit:4096});
 const discarded=execute('trace-discarded',source,{traceLimit:0});
 for(const key of ['tstates','stdout','stderr','exitCode','traceCount','used'])assert.deepEqual(discarded.entry[key],kept.entry[key],key);
 assert.equal(discarded.o.trace.length,0);assert.equal(discarded.o.traceTruncated,true);
 // OUT instructions remain in the Z80 binary even when the host discards records.
});
test('infinite loop is a host timeout, not a language exit',()=>{
 const {o}=execute('host-timeout','while(1){}',{maxTstates:500000,traceLimit:8,
  expected:{termination:'timeout',exitCode:null,stdout:'',stderr:''}});
 assert.equal(o.tstates,500000);assert.ok(o.traceTruncated);assert.ok(!o.phases.some(p=>p.phase===3));
});
test('final presentation example remains last and stops after DIE',()=>{
 const {o}=execute('finale',fs.readFileSync('examples/m6/finale.pl'),{full:true,
  expected:{stdout:'',stderr:'hello at case.pl line 1.\n',termination:'abnormal',exitCode:35}});
 assert.deepEqual(o.ops.map(p=>p.kind),[abi.OP_CONST,abi.OP_DIE]);assert.deepEqual(o.trace.map(t=>t.id),[1,2]);
});
after(()=>{
 fs.writeFileSync('build/m13/acceptance.json',JSON.stringify({runtime:'M13 ABI 13',referencePerl:'5.44.0',comparisons,cases:observations},null,2)+'\n');
 const fields=Object.keys(observations[0].used);
 fs.writeFileSync('build/m13/memory-map.json',JSON.stringify({intervals:'start inclusive, end exclusive',regions:validateLayout(),
  measuredMaxima:Object.fromEntries(fields.map(f=>{const max=Math.max(...observations.map(o=>o.used[f]??0));return [f,{bytes:max,cases:observations.filter(o=>o.used[f]===max).map(o=>o.id)}];})),
  caveat:'Maxima belong to this finite input set. Region write counts include initialization, not live allocation. Z80 tracing remains enabled.'},null,2)+'\n');
});
