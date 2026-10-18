import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m38/reference.mjs';
const cases=[
 ['require',String.raw`print eval 'require Foo;f()';`,{'lib/Foo.pm':'sub f{7}1;'}],
 ['module-eval',String.raw`require Foo;print f();`,{'lib/Foo.pm':String.raw`eval 'sub f{7};1';`}],
 ['begin-require',String.raw`print eval 'BEGIN {require Foo} f()';`,{'lib/Foo.pm':'sub f{7}1;'}],
 ['begin-module-eval',String.raw`BEGIN {require Foo} print f();`,{'lib/Foo.pm':String.raw`eval 'sub f{7};1';`}],
 ['nested-failure',String.raw`eval 'require Bad';print length($@)>0?1:0;print eval '2+3';`,{'lib/Bad.pm':String.raw`eval 'die "inside\n"';die "outside\n";`}],
 ['generated-named-capture',String.raw`eval 'my $x=4;sub f{++$x}';print f(),":",f();`,{}],
 ['local',String.raw`$x=2;print eval 'local $x=4;$x',":",$x;`,{}],
 ['outer-capture-live',String.raw`sub make{my $x=7;my $c=sub{eval '$x'};print $c->()}make();`,{}],
 ['outer-capture-explicit',String.raw`sub make{my $x=7;return sub{my $unused=$x;eval '$x++'}}my $c=make();print $c->(),":",$c->();`,{}],
 ['late-declaration',String.raw`$x=2;print eval '$x';my $x=4;print eval '$x';`,{}],
 ['pending-declaration',String.raw`my $x=7;{my $x=eval '$x';print $x}`,{}],
 ['begin-die-hook',String.raw`$SIG{__DIE__}=sub {print "H"};eval 'BEGIN {die "bad\n"}';print $@;`,{}],
 ['syntax-hook',String.raw`$SIG{__DIE__}=sub {print "H"};eval 'my = ;';print length($@)>0?1:0;`,{}],
 ['nested-die-hook',String.raw`$SIG{__DIE__}=sub {print "H"};eval q{eval 'die "bad\n"';die $@};print $@;`,{}],
 ['die-hook',String.raw`$SIG{__DIE__}=sub {print "H"};eval 'die "bad\n"';print $@;`,{}],
];
for(const [name,code,modules] of cases)test('M38 modules '+name,async()=>{
 const ref=reference('modules-'+name,code,modules);assert.equal(ref.status,0,ref.stderr);
 const sources=[source(code),...Object.entries(modules).map(([name,body])=>({...source(body,name),kind:'module'}))];
 const x=await ExecutionSession.create(metadata,imageText,sources,{maxTstates:140_000_000});const r=run(x);
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr.slice(0,500),phase:r.phase,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
