import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m38/reference.mjs';
const cases=[
 ['file',String.raw`print eval '__FILE__',":",eval '__FILE__';`],
 ['line',String.raw`print eval "1;\n__LINE__";`],
 ['slice',String.raw`my $s='xxx2+3yyy';print eval substr($s,3,3);`],
 ['live-outer',String.raw`my $x=7;my $c=sub{eval '$x++'};print $c->(),":",$x;`],
 ['caller',String.raw`sub f{eval 'print join(":",(caller 0)[0,1,2,3,4,5,6,7]);print "/",join(":",(caller 1)[0,1,2,3]);'}f();`],
 ['begin-eval',String.raw`print eval q{BEGIN {print eval '2+3'} 7};`],
 ['eval-begin',String.raw`BEGIN {print eval '2+3'} print 7;`],
 ['begin-die',String.raw`eval q{BEGIN {die "bad\n"} 7};print length($@)>0?1:0;`],
 ['named-generated',String.raw`eval 'sub made {7}';print made();`],
 ['generated-capture',String.raw`my $c=eval 'my $x=3;sub{$x++}';print $c->(),":",$c->();`],
 ['list-error',String.raw`my @a=eval 'die "bad\n"';print scalar(@a),":",$@;`],
 ['clear-error',String.raw`eval 'die "bad\n"';eval '0';print length($@);`],

 ['simple','print eval "2+3";'],
 ['update',String.raw`my $n=4;print eval '$n+=2;$n',":",$n;`],
 ['list','my @a=eval "(2,3)";print join(":",@a);'],
 ['zero','print eval "0";'],
 ['die',String.raw`eval 'die "oops\n"';print $@;`],
 ['empty','print defined(eval "")?1:0;'],
 ['default',String.raw`$_='2+3';print eval;`],
 ['iv','print eval 123;'],
 ['return','print eval "return 7;9";'],
 ['context',String.raw`sub f{eval 'wantarray?"list":defined(wantarray)?"scalar":"void"'}print scalar(f()),":",f();`],
 ['args',String.raw`sub f{eval '$_[0]++;';return $_[0]}my $a=5;print f($a),":",$a;`],
 ['closure',String.raw`my $n=4;my $c=eval 'sub{$n++}';print $c->(),":",$c->(),":",$n;`],
 ['eval-only-capture',String.raw`my $c;{my $x=7;$c=sub{eval '$x++'}}print $c->(),":",$c->();`],
 ['shadow',String.raw`my $x=1;{my $x=2;print eval '$x'}print eval '$x';`],
 ['our',String.raw`package A;our $x=7;package B;print eval '$x++';print $A::x;`],
 ['package',String.raw`package A;$x=7;print eval '$x++';print $x;`],
 ['nested',String.raw`my $n=1;print eval q{eval '$n+=2;$n'},":",$n;`],
 ['begin',String.raw`print eval 'BEGIN {print "B"} 4';`],
 ['syntax',String.raw`my $v=eval 'my = ;';print defined($v)?1:0,":",length($@)>0?1:0;`],
 ['repeat',String.raw`my $i=0;while($i<5){print eval '$i++';}`],
];
for(const [name,code] of cases)test('M38 eval '+name,async()=>{
 const ref=reference('eval-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150_000_000});const r=run(x);
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr.slice(0,500),phase:r.phase,exit:r.exitCode,t:r.tstates}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
