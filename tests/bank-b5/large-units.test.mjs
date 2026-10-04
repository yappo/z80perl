import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {execFileSync} from 'node:child_process';
import {fixture,add,pause,owners,root,release,readU32} from './fixture.mjs';
const hash=b=>createHash('sha256').update(b).digest('hex');
test('three units larger than 64 KiB combined preserve previous OPs, closures, and nested values',()=>{
 const short=['my $n=11;$c=sub{++$n};','$v=[1,{k=>2}];$d=sub{$c->()};print $d->();','print ":",$d->(),":",$v->[1]->{k};'];
 const sources=short.map((s,i)=>s+'\n#'+'.'.repeat(22001+i*2-s.length-2));assert.equal(sources.reduce((n,s)=>n+s.length,0),66009);
 const f=fixture(sources,`${add}\nfirst:\nNOP\n${add}\nsecond:\nNOP\n${add}\nlive:\nNOP`,{pages:256,maxTstates:3_000_000_000});
 pause(f,'FIRST');const firstId=root(f,'M32_UNIT'),first=owners(f),opIds=first.vector(readU32(first.get('U32',firstId),4)).map(b=>readU32(b)).filter(Boolean),opBytes=new Map(opIds.map(id=>[id,first.get('O32',id)]));assert.ok(opBytes.size>0);
 pause(f,'SECOND');const secondId=root(f,'M32_UNIT');owners(f);assert.notEqual(secondId,firstId);
 pause(f);const v=owners(f);assert.equal(v.all.get('U32').size,3);assert.equal(v.contexts.length,1);assert.equal(v.compilers.length,0);
 for(const [id,bytes] of opBytes)assert.deepEqual(v.get('O32',id),bytes,'later constant collection must not alter an older unit');
 for(const [index,id] of [firstId,secondId,root(f,'M32_UNIT')].entries()){const u=v.get('U32',id);assert.equal(readU32(u,24),0);assert.equal(Buffer.from(v.buffer(readU32(u,28))).toString(),`unit-${index+1}.pl`);}
 const reference=execFileSync('build/m0/reference/perl-5.44.0/perl',['-Ibuild/m0/reference/perl-5.44.0/lib','-e',sources.map(s=>'{'+s+'\n}').join('\n')],{encoding:'utf8'});assert.equal(Buffer.from(f.machine.stdout).toString(),reference);assert.equal(reference,'12:13:2');
 const liveTstates=f.machine.cpu.getState().tstates,liveUnits=[...v.all.get('U32').keys()];release(f);
 fs.writeFileSync('build/bank/b5-large-units.json',JSON.stringify({imageSha256:hash(fs.readFileSync('build/bank/runtime/image.json')),sourceBytes:66009,sources:sources.map((source,i)=>({name:`unit-${i+1}.pl`,source,bytes:source.length,sha256:hash(source)})),stdout:reference,liveUnits,retainedOldOps:opBytes.size,liveTstates,finalTstates:f.machine.cpu.getState().tstates,cpuStack:0xfffe-f.machine.minSp,finalFreePages:239},null,2)+'\n');
});
