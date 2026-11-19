import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const warning='BEGIN{${^WARNING_BITS}="U" x 21;}';
for(const[name,body]of [
 ['literal',String.raw`my$x="abc";$x=~s/b/X/;print $x;`],
 ['backreference',String.raw`our$byteorder="12345678";$_="aa\nbyteorder='xxxx'\nzz\n";s/(byteorder=)(['"]).*?\2/$1$2$main::byteorder$2/m;print $_;`],
 ['global',String.raw`my$x="foofoo";$x=~s/(foo)/$1! /g;print $x;`],
 ['eval',String.raw`my$x="abcabc";$x=~s/b/"XY"/ge;print $x;`],
 ['copy',String.raw`my$x="abc";my$y=$x=~s/b/X/r;print $x,":",$y;`],
 ['hook',String.raw`my@w;$SIG{__WARN__}=sub{push@w,$_[0]};my$x="abc";$x=~s/b/X/;print $x,":",scalar(@w);`],
 ])test('M59 substitution joins frozen pieces '+name,async()=>{
 const code=warning+body,p=reference('m59-substitution-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});const r=run(a);
 assert.equal(r.stdout,p.stdout,r.stderr);assert.equal(r.stderr,p.stderr);assert.equal(r.exitCode===0,p.status===0);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
