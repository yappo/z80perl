import test from 'node:test';
import assert from 'node:assert/strict';
import {compile} from './compile-fixture.mjs';
import {set} from '../bank-runtime/fixture.mjs';
import {record,u32,buffer} from '../bank-b4/inspect.mjs';
for(const [source,expected] of [
 ['print 0,":",32768,":",65535,":",65536;','0:32768:65535:65536'],
 ['my @a=(1,2+3,6*7);my %h=(a=>11);print @a,$h{a};','154211'],
 ['sub K (){43}print K()+1,K();','4443'],
 ['print 0&&(1/0),1||(1/0);','01'],
 ['print !1,!0,1<2,defined(0);','111'],
])test('compiler publishes ordinary CONST nodes from inline integers: '+source,()=>{
 const r=compile(source,{inspect(f,{unit}){
  const vec=record(f,'VC_NAMESPACE',u32(unit,4)),data=buffer(f,u32(vec,8));
  return Array.from({length:u32(vec)},(_,i)=>u32(data,i*4)).filter(Boolean).map(id=>record(f,'O32_NAMESPACE',id)[0]);
 }});
 assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.output,expected);
 assert.ok(r.observed.every(kind=>kind>=1&&kind<=94));
});
// exec32_init consumes no SV identities. Literal publication, including after
// a long fold chain, must fail cleanly when the namespace is exhausted.
for(const source of ['print 1;','print '+Array(200).fill('1').join('+')+';'])test('inline integer publication failure releases compiler owners: '+source.length,()=>{
 const r=compile(source,{before:set('V32_NAMESPACE+4',0)});
 assert.equal(r.compileError,7);assert.equal(r.output,'');
});
test('separate inline constants retain separate identities while constant-sub calls share their definition',()=>{
 const r=compile('sub K (){43}print 43,43,K(),K();',{inspect(f,{nodes}){
  return nodes.filter(n=>n.kind===1).map(n=>u32(n.bytes,16));
 }});
 assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.output,'43434343');
 assert.equal(r.observed.length,4);assert.notEqual(r.observed[0],r.observed[1]);
 assert.notEqual(r.observed[0],r.observed[2]);assert.equal(r.observed[2],r.observed[3]);
});
