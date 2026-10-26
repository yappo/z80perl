import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,s,image} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
function at(m,label){const c=m.cpu.getState();return !c.queueDepth&&c.registers.pc===s[label]&&m.memory.locate(s[label]).page===image.kernel.symbolPages[label]+((s[label]>>>12)-2);}
for(const [name,code,label,space]of [
 ['freed-list-snapshot','BEGIN {${^WARNING_BITS}=pack("H*","00000001");}my $r;{my @a=(7);$r=\\$#a;}($$r)=(2);','ALAST42_LIST_WARNING','BF_NAMESPACE'],
 ['prototype-diagnostics','sub f($){1}f();','PROTOTYPE42_RECORD_ERROR','VC_NAMESPACE'],
 ['code-roots','sub f {7}print f();','CODE42_FUNCTION_ROOTS','V32_NAMESPACE'],
 ['root-walk','sub f {7}print f();','CODE42_PUSH_OP','BF_NAMESPACE'],
 ['cv-roots','sub f {7}print f();','CODE42_CV_ROOTS','V32_NAMESPACE'],
 ['static-symbols','print $x;','CODE42_COMPILE_POOL_VALUE','V32_NAMESPACE'],
 ['stash-registry','print 1;','PACKAGE32_NEW_REGISTRY','VC_NAMESPACE'],
 ['stash-name','BEGIN {$P::{C}=\\7}print P::C();','STASH42_ALLOCATE_KEY','BF_NAMESPACE'],
 ['stash-constant-cv','BEGIN {$P::{C}=\\7}my $r=\\&P::C;print $r->();','STASH42_NEW_CONSTANT','V32_NAMESPACE'],
 ['stash-glob','BEGIN {$P::{C}=\\7}my $r=\\&P::C;print $r->();','STASH42_CREATE_GLOB','VC_NAMESPACE'],

 ['array-length','my @a=(1,2);$#a=0;','ALAST42_NEW','V32_NAMESPACE'],
 ['errno-number-cache','$!=2;print $!;','ERRNO42_DUAL','V32_NAMESPACE'],
 ['errno-message-buffer','$!=84;print $!;','ERRNO42_BUFFER','BF_NAMESPACE'],
 ['errno-unknown-buffer','$!=-2147483648;print $!;','ERRNO42_BUFFER','BF_NAMESPACE'],
 ['debugger-weak-scalar','sub f {package DB;my @c=caller}f(7);','WEAK42_NEW','V32_NAMESPACE'],
 ['argument-shift-history','sub f {shift;print @_}f(7,8);','ARGS42_SHIFT_INNER','VC_NAMESPACE'],
 ['warning-continuation','BEGIN {${^WARNING_BITS}=pack("H*","0000000400000000000004");}my $x="bad";$SIG{__WARN__}=sub {$x=7};print $x+1;','WARNING42_PREPARE','VC_NAMESPACE'],
 ['quote-frame','my @a=(7);print "$a[0]";','QUOTE42_BEGIN','VC_NAMESPACE'],
 ['quote-storage','my @a=(7);print "$a[0]";','QUOTE42_PUSH','BF_NAMESPACE'],
])test('M42 allocation failure '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:220_000_000});a.start();
 a.machine.advance(220_000_000,m=>at(m,label));assert.equal(a.machine.done,false,label);assert.ok(at(a.machine,label),"Did not reach "+label);assert.ok(Number.isInteger(s[space]),space);
 for(let i=0;i<4;i++)a.memory.write(s[space]+4+i,0);
 a.machine.run();assert.equal(a.machine.exitCode,7,JSON.stringify(a.machine.result()));assert.equal(a.machine.fault,null);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
