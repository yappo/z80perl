import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {measureCapacity} from '../../tools/bank/capacity.mjs';
import {reference} from '../../tools/m35/reference.mjs';
const snapshots=[
 ['autoload','package A;sub AUTOLOAD{print "ready";return $AUTOLOAD}package main;print A->missing();'],
 ['does','package A;sub isa{print "ready";return "yes"}package main;print A->DOES("R");'],
 ['destroy','package A;sub DESTROY{print "ready";print $_[0]->{n}}package main;my $x=bless {n=>7},"A";$x=undef;print "E";'],
 ['nested-destroy','package B;sub DESTROY{print "ready";print $_[0]->{n}}package A;sub DESTROY{my $b=bless {n=>8},"B";$b=undef;print "A"}package main;my $a=bless {},"A";$a=undef;print "E";'],
 ['unwind-destroy','package A;sub DESTROY{print "ready";print $_[0]->{n}}package main;eval{my $a=bless {n=>8},"A";die "oops\n"};print $@;'],
 ['anonymous-destroy','package A;sub DESTROY{print "ready";print $_[0]->()}package main;my $f=bless sub{7},"A";$f=undef;print "E";'],
 ['prototype-destroy','package A;sub DESTROY{print "ready";print $_[0]->()}package main;sub f{sub{7}}my $r=bless f(),"A";$r=undef;*f=sub{8};print "E";'],
 ['global-destroy' ,'package A;sub DESTROY{print "ready";print $_[0]->{n}}package main;our $a=bless {n=>8},"A";print "B";'],
];
for(const [name,code] of snapshots)test('M35 saves and resumes '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150_000_000});a.start();
 a.machine.advance(150_000_000,m=>m.phase===3&&m.memory.peekCpu(s.X32_OP,1)[0]===2&&Buffer.from(m.stdout).toString().endsWith('ready'));
 // Ownership inspection excludes transient handler fields. A CPU instruction
 // boundary can still be inside CONST/PRINT; stop at the next OP, then finish
 // its notification instruction so the CPU state can also be saved.
 assert.equal(a.machine.done,false);a.pause();run(a,'op');run(a,'boundary');
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
 measureCapacity(a.memory,s);
 if(name.includes('destroy'))assert(a.observe().destructors.length>0);
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());
 const first=run(a),second=run(b),ref=reference('snapshot-'+name,code);
 assert.equal(first.status,'normal',first.stderr);assert.equal(first.stdout,ref.stdout);assert.equal(first.stderr,ref.stderr);
 assert.equal(second.tstates,first.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
for(const [name,code,pc,space] of [
 ['anonymous prototype','print sub{7}->();','CV35_PROTOTYPE','V32_NAMESPACE'],
 ['anonymous clone','my $x=7;my $r=sub{$x};print $r->();','CV35_CLONE','V32_NAMESPACE'],
 ['autoload name' ,'sub AUTOLOAD{7}print missing();','AUTOLOAD35_FUNCTION','V32_NAMESPACE'],
 ['does frame','package A;sub isa{7}package main;print A->DOES("R");','DOES35_PREPARE','VC_NAMESPACE'],
 ['destroy execution','package A;sub DESTROY{7}package main;my $x=bless {},"A";$x=undef;','DESTROY35_NEW_EXECUTION','X32_NAMESPACE'],
 ['destroy class','package A;sub DESTROY{7}package main;my $x=bless {},"A";$x=undef;','DESTROY35_INVOKE','V32_NAMESPACE'],
 ['destroy arguments','package A;sub DESTROY{7}package main;my $x=bless {},"A";$x=undef;','AUTOLOAD35_DISPATCH','VC_NAMESPACE'],
])test('M35 allocation failure during '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});a.start();
 a.machine.advance(100_000_000,m=>m.phase===3&&!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===s[pc]&&m.memory.locate(s[pc]).page===image.kernel.symbolPages[pc]+((s[pc]>>>12)-2));
 assert.equal(a.machine.done,false,pc);assert.equal(a.machine.cpu.getState().registers.pc,s[pc]);
 for(let i=0;i<4;i++)a.memory.write(s[space]+4+i,0);
 a.machine.run();assert.equal(a.machine.exitCode,7);assert.equal(a.machine.fault,null);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
