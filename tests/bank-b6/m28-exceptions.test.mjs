import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership,readU32} from '../../tools/shared/bank-inspect.mjs';
const perl=path.resolve('build/m0/reference/perl-5.44.0/perl');
const env=Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL')));
const cases=[
 ['public-example',fs.readFileSync('examples/m28/exceptions.pl','utf8')],
 ['false-module','eval{require A};print $@;print exists $INC{"A.pm"}?1:0;',{'lib/A.pm':'0;'}],
 ['false-module-nested','eval{require A};print $@;print exists $INC{"A.pm"}?1:0,exists $INC{"B.pm"}?1:0;',{'lib/A.pm':'require B;1;','lib/B.pm':'0;'}],
 ['initial-error','print defined($@)?1:0,":",length $@;'],
 ['assigned-undef','$@=undef;print defined($@)?1:0;'],
 ['our-error','package P;our $@;eval{die "bad\\n"};print $@;'],
 ['scalar','my $x=eval{7};print $x,":",defined($@)?1:0,":",length $@;'],
 ['list','my @x=eval{(1,2,3)};print join(",",@x);@x=eval{die "bad\\n"};print ":",scalar @x,":",$@;'],
 ['empty','my $x=eval{};print defined($x)?1:0;my @x=eval{};print scalar @x;'],
 ['void','eval{wantarray?die "list":defined(wantarray)?die "scalar":7};print length $@;'],
 ['contexts','sub f{wantarray?return(1,2):defined(wantarray)?return 3:return}my @x=eval{f()};my $x=eval{f()};print join(",",@x),":",$x;'],
 ['caught','my $x=eval{die "oops\\n"};print defined($x)?1:0,":",$@,"after";'],
 ['location','eval {\n die "oops";\n};print $@;'],
 ['local','$x=1;eval{local $x=2;die "bad\\n"};print $x,":",$@;'],
 ['lexical','my $x=1;eval{my $x=2;die "bad\\n"};print $x,":",$@;'],
 ['sub','sub f{my $x=[];die "bad\\n"}eval{f()};print $@;'],
 ['nested','eval{eval{die "inner\\n"};print $@;9};print "outer:",length $@;'],
 ['entry','$@="old";eval{print "in:",$@};print ":out:",$@;'],
 ['reference','my $e=[];eval{die $e};my $c=$@;push @$c,7;print ref $@,":",$e->[0];'],
 ['blessed-reference','my $e=bless {},"Error";eval{die $e};$@->{x}=7;print ref $@,":",$e->{x};'],
 ['rethrow','eval{eval{die "one\\n"};die $@};print $@;'],
 ['empty-die','eval{die ""};print $@;'],
 ['bare-die','eval{die};print $@;'],
 ['empty-rethrow','eval{eval{die "one\\n"};die};print $@;'],
 ['empty-reference','my $e=[];eval{eval{die $e};die};my $c=$@;push @$c,9;print $e->[0];'],
 ['local-error','eval{local $@="local";die "bad\\n"};print $@;'],
 ['local-success','eval{local $@="local";7};print length $@;'],
 ['early-return','sub f{my $x=eval{return 7};print "after:",$x;return 9}print ":",f();'],
 ['return-local','eval{local $@="local";return 7};print length $@;'],
 ['outer-pad','sub f{my $x=2;eval{$x++};print $x}f();'],
 ['args','sub f{eval{$_[0]=7};print $_[0]}my $x=2;f($x);print $x;'],
 ['escape','for(1,2){eval{last};print "bad"}print "done";'],
 ['next','for(1,2){eval{next};print "bad"}print "done";'],
 ['loop-die','my $i=9;eval{for $i(1,2,3){die "bad\\n" if $i==2}};print $i,":",$@;'],
 ['map-die','eval{my @x=map{die "bad\\n" if $_==2;$_}(1,2,3)};print $@;'],
 ['sort-die','eval{my @x=sort{die "bad\\n"}(2,1)};print $@;'],
 ['warn','eval{warn "warning\\n";7};print length $@;'],
 ['division','my $z=0;eval{print 1/$z};print $@;'],
 ['readonly','sub f{$_[0]=3}eval{f(1)};print $@;'],
 ['undefined-sub','eval{missing()};print $@;'],
 ['interpolation','eval{die "bad\\n"};print "[$@]";'],
 ['logical','eval{0 or die "bad\\n"};print $@;'],
 ['tail-eval','sub f{eval{(1,2,3)}}my @x=f();print join(",",@x);'],
 ['eval-in-sort','my @x=sort{eval{return $a<=>$b}}(3,1,2);print join(",",@x);'],
 ['module','eval{require A};print $@;print exists $INC{"A.pm"}?1:0,defined $INC{"A.pm"}?1:0;',{'lib/A.pm':'die "module bad\\n";'}],
 ['module-nested','eval{require A};print $@;print exists $INC{"A.pm"}?1:0,exists $INC{"B.pm"}?1:0;',{'lib/A.pm':'require B;1;','lib/B.pm':'die "deep\\n";'}],
 ['module-local','$x=1;eval{require A};print $x,":",$@;',{'lib/A.pm':'local $x=2;die "bad\\n";'}],
 ['module-inner','eval{require A};print length $@;',{'lib/A.pm':'eval{die "inner\\n"};print $@;1;'}],
 ['module-published','eval{require A};print A::f();',{'lib/A.pm':'package A;sub f{7}die "bad\\n";'}],
 ['import','eval{require B};print $@;',{'lib/B.pm':'use A;1;','lib/A.pm':'package A;sub import{die "import bad\\n"}1;'}],
];
for(const [name,code,modules={}] of cases)test('M28 '+name,async()=>{
 const cwd=path.resolve('build/m28/reference',name);fs.mkdirSync(cwd,{recursive:true});
 fs.writeFileSync(path.join(cwd,'case.pl'),code);
 for(const [name,code] of Object.entries(modules)){const file=path.join(cwd,name);fs.mkdirSync(path.dirname(file),{recursive:true});fs.writeFileSync(file,code);}
 const ref=spawnSync(perl,['-Ilib','case.pl'],{cwd,env,encoding:'utf8',timeout:5000});assert.ifError(ref.error);assert.equal(ref.status,0,ref.stderr);
 const a=await ExecutionSession.create(metadata,imageText,[source(code),...Object.entries(modules).map(([name,code])=>({...source(code,name),kind:'module'}))]);const result=run(a);
 fs.writeFileSync(path.join(cwd,'comparison.json'),JSON.stringify({imageSha256:metadata.imageSha256,reference:{stdout:ref.stdout,stderr:ref.stderr},status:result.status,stdout:result.stdout,stderr:result.stderr,tstates:result.tstates},null,2));
 assert.equal(result.status,'normal',result.stderr);assert.equal(result.stdout,ref.stdout);assert.equal(result.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);assert.equal(readU32(a.memory.peekCpu(s.EX32_DEPTH,4)),0);assert.equal(readU32(a.memory.peekCpu(s.EX32_VALUE,4)),0);
});

for(const [name,code,modules={}] of [
 ['missing','eval{require Missing};print length($@)>0?"caught":"bad";print ":after";'],
 ['reload','eval{require A};eval{require A};print length($@)>0?"caught":"bad";print ":after";',{'lib/A.pm':'die "x\\n";'}],
 ['parse','eval{require A};print length($@)>0?"caught":"bad";print ":after";',{'lib/A.pm':'my ;'}],
])test('M28 loader failure resumes execution: '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code),...Object.entries(modules).map(([name,code])=>({...source(code,name),kind:'module'}))]);const r=run(a);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,'caught:after');assert.equal(r.stderr,'');assert.equal(r.modules.frames.length,0);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
for(const code of ['eval{my ;};print "bad";','my $@;print "bad";','my($@);print "bad";'])test('M28 rejects invalid syntax before execution: '+code,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)]);const r=run(a);assert.equal(r.status,'abnormal');assert.equal(r.stdout,'');assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
for(const code of ['die "fatal\\n";print "bad";','eval{die "inner\\n"};die $@;print "bad";'])test('M28 unhandled die remains terminal: '+code,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)]);const r=run(a);assert.equal(r.status,'abnormal');assert.equal(r.exitCode,35);assert.equal(r.stdout,'');assert.equal(r.stderr,code.startsWith('eval')?'inner\n':'fatal\n');assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
for(const [name,code,modules={}] of [
 ['active','eval{local $x=7;print "ready";die "bad\\n"};print $@;'],
 ['module','eval{require A};print $@;',{'lib/A.pm':'print "ready";die "bad\\n";'}],
 ['message','eval{die q{'+ 'x'.repeat(5000)+'}};print length $@;'],
])test('M28 saves and restores an active exception path: '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code),...Object.entries(modules).map(([name,code])=>({...source(code,name),kind:'module'}))]);a.start();
 a.machine.advance(500_000_000,m=>name==='message'?m.memory.peekCpu(s.EX32_CAPTURE,1)[0]===1&&readU32(m.memory.peekCpu(s.EX32_BYTES,4))!==0:Buffer.from(m.stdout).toString()==='ready');
 assert.equal(a.machine.done,false);a.pause();run(a,'boundary');const b=await ExecutionSession.restore(metadata,imageText,await a.save());
 const first=run(a),second=run(b);assert.equal(second.status,'normal',second.stderr);assert.equal(second.stdout,first.stdout);assert.equal(second.stderr,first.stderr);assert.equal(second.tstates,first.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});

test('M28 failure while adding a require diagnostic remains terminal',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('eval{require A};print "bad";'),{...source('die "child\\n";','lib/A.pm'),kind:'module'}]);a.start();
 a.machine.advance(500_000_000,m=>m.memory.peekCpu(s.EX32_CAPTURE,1)[0]===0&&readU32(m.memory.peekCpu(s.EX32_VALUE,4))!==0&&m.memory.peekCpu(s.X32_DIAG_FATAL,1)[0]===1);
 assert.equal(a.machine.done,false);a.pause();run(a,'boundary');
 const allocator=s.VC_NAMESPACE+4,previous=a.memory.peekCpu(allocator,4);
 for(let i=0;i<4;i++)a.memory.write(allocator+i,0);
 const result=run(a);
 for(let i=0;i<4;i++)a.memory.write(allocator+i,previous[i]);
 assert.equal(result.status,'abnormal',result.stderr);assert.equal(result.exitCode,7);assert.equal(result.stdout,'');
 assert.equal(readU32(a.memory.peekCpu(s.EX32_VALUE,4)),0);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
