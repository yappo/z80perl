import test from 'node:test';
import assert from 'node:assert/strict';
import {numericValue} from '../../tools/shared/bank-observation.mjs';
import {ExecutionSession,imageText,metadata,source,run} from './fixture.mjs';
for(const [tag,n,text] of [[15,-9223372036854775808n,'-9223372036854775808'],[16,18446744073709551615n,'18446744073709551615'],[17,1.25,'1.25'],[17,-0,'-0'],[17,Infinity,'Infinity'],[17,NaN,'NaN']])test('M39 observation preserves numeric payload '+tag+'/'+text,()=>{
 const bytes=Buffer.alloc(32);bytes[0]=tag;if(tag===17)bytes.writeDoubleLE(n,8);else if(tag===16)bytes.writeBigUInt64LE(n,8);else bytes.writeBigInt64LE(n,8);
 const value=numericValue(bytes);assert.equal(value.text,text);assert.equal(JSON.parse(JSON.stringify(value)).text,text);
});
test('M39 paused values retain exact integers through JSON snapshot',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('my $n=18446744073709551615;print $n;')]);
 let r=run(a,'op');while(r.status==='paused'&&!r.values.some(v=>v.numeric?.text==='18446744073709551615'))r=run(a,'op');
 assert.equal(r.status,'paused');run(a,'boundary');const b=await ExecutionSession.restore(metadata,imageText,await a.save());
 assert(b.observe().values.some(v=>v.numeric?.text==='18446744073709551615'));assert.equal(run(b).stdout,'18446744073709551615');
});
