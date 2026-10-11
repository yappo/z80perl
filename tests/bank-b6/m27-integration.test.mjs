import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,metadata,imageText,run} from './fixture.mjs';
import {program,sources} from '../../tools/m27/inputs.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const perl=path.resolve('build/m0/reference/perl-5.44.0/perl');
const referenceEnv={...Object.fromEntries(Object.entries(process.env).filter(([key])=>!key.startsWith('PERL'))),LANG:'C',LC_ALL:'C'};
assert.equal(spawnSync(perl,['-e','print $^V'],{env:referenceEnv,encoding:'utf8'}).stdout,'v5.44.0');
const prefix='use Demo::Item ();use Demo::Other ();';
const cases=[
 ['public-example',program,true],
 ['independent-fields-and-objects',prefix+'my $a=Demo::Item->new(name=>"a",id=>1);my $b=Demo::Item->new(name=>"b",id=>2);my $c=Demo::Other->new(name=>"c");$a->name(undef);$a->values([7,8]);$b->name("B");print defined $a->name?1:0,":",join(",",@{$a->values}),":",$a->id,":",$b->name,":",$b->id,":",$c->name;',true],
 ['constructor-copies-hash',prefix+'my $h={id=>3,name=>"old"};my $o=Demo::Item->new($h);$h->{name}="source";$o->name("object");print $h->{name},":",$o->name;',true],
 ['old-code-survives-registration',prefix+'my $old=\\&Demo::Item::name;Demo::Accessors::install("Demo::Item","rw","name");my $o=Demo::Item->new(name=>"first");print $old->($o),":";$o->name("next");print $old->($o);',true],
 ['readonly-rejects-write',prefix+'my $o=Demo::Item->new(id=>7);print $o->id;$o->id(9);print "bad";',false],
 ['writeonly-rejects-read',prefix+'my $o=Demo::Item->new();$o->secret("x");print $o->{secret};$o->secret();print "bad";',false],
 ['invalid-import-argument','package Bad;use Demo::Accessors rw=>"name";print "bad";',false],
];
for(const [name,code,ok] of cases)test('M27 integrated accessors: '+name,async()=>{
 const ref=spawnSync(perl,['-Ilib','-e',code],{cwd:'examples/m27',env:referenceEnv,encoding:'utf8',timeout:5000});
 assert.ifError(ref.error);assert.equal(ref.signal,null);
 assert.equal(ref.status===0,ok,ref.stderr);
 const session=await ExecutionSession.create(metadata,imageText,sources(code)),r=run(session);
 assert.equal(r.status,ok?'normal':'abnormal',r.stderr);assert.equal(r.stdout,ref.stdout);
 // A dying compile-time import also gets Perl's BEGIN-aborted suffix. The
 // custom module's message and the absence of subsequent output are checked.
 if(name==='invalid-import-argument')assert(ref.stderr.startsWith(r.stderr)&&r.stderr==='accessor names must be an array reference\n');
 else assert.equal(r.stderr,ref.stderr);
 const owners=checkBankOwnership(session.memory,session.image.kernel.symbols,{machineRoots:true});assert.deepEqual(owners.problems,[]);
 fs.mkdirSync('build/m27/cases',{recursive:true});
 fs.writeFileSync('build/m27/cases/'+name+'.json',JSON.stringify({status:r.status,stdout:r.stdout,stderr:r.stderr,reference:{status:ref.status,stdout:ref.stdout,stderr:ref.stderr},tstates:r.tstates,capacity:r.capacity,sourceUnits:r.input.associations,ownershipProblems:owners.problems},null,2)+'\n');
});

test('M27 generated closures survive a later unit and a machine snapshot',async()=>{
 const first=prefix+'$saved=Demo::Item->new(name=>"before");$method=\\&Demo::Item::name;print "ready";';
 const later='$saved->name("after");print $method->($saved),":",$saved->name;';
 const input=[...sources(first),{name:'later.pl',bytes:Buffer.from(later)}];
 const a=await ExecutionSession.create(metadata,imageText,input);a.start();
 a.machine.advance(500_000_000,m=>Buffer.from(m.stdout).toString()==='ready');
 assert.equal(a.machine.done,false);a.pause();run(a,'boundary');
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());
 const ra=run(a),rb=run(b);assert.equal(ra.status,'normal',ra.stderr);assert.equal(rb.status,'normal',rb.stderr);
 assert.equal(rb.stdout,'readyafter:after');assert.equal(rb.stdout,ra.stdout);assert.equal(rb.tstates,ra.tstates);
 assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 for(const session of [a,b])assert.deepEqual(checkBankOwnership(session.memory,session.image.kernel.symbols,{machineRoots:true}).problems,[]);
});
