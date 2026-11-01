import test from 'node:test';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {checkBankOwnership,readU32} from '../../tools/shared/bank-inspect.mjs';

const cases=[
 ['all native names and package entries',String.raw`my %wanted = map { $_ => 1 } qw(UNIVERSAL::isa UNIVERSAL::can UNIVERSAL::VERSION UNIVERSAL::DOES Regexp::DESTROY version::normal version::numify version::stringify version::new version::parse utf8::is_utf8 utf8::valid utf8::upgrade utf8::downgrade utf8::encode utf8::decode utf8::native_to_unicode utf8::unicode_to_native); for my $p ("UNIVERSAL","Regexp","version","utf8") { for my $n (sort keys %{$p."::"}) { print "$p:$n\n" if $wanted{$p."::".$n} && defined &{$p."::".$n} } } print UNIVERSAL::isa([],"ARRAY"),":",utf8::valid("abc"),"\n";`],
 ['shared GV alias and replacement',String.raw`*copy = *UNIVERSAL::isa; print copy([],"ARRAY"); *UNIVERSAL::isa = sub { "R" }; print copy([],"ARRAY"), UNIVERSAL::isa([],"ARRAY"); print "\n";`],
 ['delete native, preserve captured code and install replacement',String.raw`my $r = \&utf8::valid; delete $utf8::{valid}; print defined(&utf8::valid)?1:0; print $r->("abc"); *utf8::valid = sub { "N" }; print utf8::valid("abc"),"\n";`],
 ['ordinary AV mutation and aliased arguments',String.raw`my @a=(1,2,3); sub f { $_[0]=7; push @a,4; print $_[1],":" } f($a[0],$a[1]); my $r=\$a[0]; shift @a; $$r=9; print join(",",@a),":",$$r,":",defined($a[99])?1:0,"\n";`],
];
for(const [name,code] of cases)test('M53 prepared native registration: '+name,async()=>{
 const ref=spawnSync('build/m0/reference/perl-5.44.0/perl',['-e',code]);assert.equal(ref.status,0,String(ref.stderr));
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:250000000});const r=run(a);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,String(ref.stdout));assert.equal(r.stderr,String(ref.stderr));
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});

const stop=(a,pc,predicate=()=>true)=>{
 a.start();a.machine.advance(150000000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===s[pc]&&m.memory.locate(s[pc]).page===image.kernel.symbolPages[pc]+((s[pc]>>>12)-2)&&predicate(m));
 assert.equal(a.machine.done,false,pc);assert.equal(a.machine.cpu.getState().registers.pc,s[pc]);
};
test('M53 save and resume during partially published native registration',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('print UNIVERSAL::isa([],"ARRAY"),utf8::valid("abc");')],{maxTstates:150000000});
 stop(a,'NATIVE53_GLOBAL_ENTRY',m=>m.memory.read(s.UN34_KIND)===3&&readU32(m.memory.peekCpu(s.NB53_GV,4))!==0);
 a.pause();run(a,'boundary');const b=await ExecutionSession.restore(metadata,imageText,await a.save());
 const r=run(a),q=run(b);assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'11');assert.equal(q.tstates,r.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
for(const [pc,space] of [['NATIVE53_FUNCTION','V32_NAMESPACE'],['NATIVE53_BUFFER','BF_NAMESPACE'],['NATIVE53_GLOBAL_ENTRY','VC_NAMESPACE']])test('M53 native allocation failure: '+pc,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('print "foo\\n";')],{maxTstates:150000000});
 stop(a,pc,m=>m.memory.read(s.UN34_KIND)===3);
 for(let i=0;i<4;i++)a.memory.write(s[space]+4+i,0);
 a.machine.run();assert.equal(a.machine.exitCode,7);assert.equal(a.machine.fault,null);
 const view=checkBankOwnership(a.memory,s,{machineRoots:true});assert.deepEqual(view.problems,[]);
 for(const [tag,records] of view.all)assert.equal(records.size,0,tag);
});
