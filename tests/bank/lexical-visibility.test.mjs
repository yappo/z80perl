import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {createBankMachine} from '../../tools/bank/run.mjs';
import {checkBankOwnership,readU32} from '../../tools/shared/bank-inspect.mjs';
const image=JSON.parse(fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json')),s=image.kernel.symbols;
const reference=path.resolve('build/m0/reference/perl-5.44.0');
const env={...Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL'))),LANG:'C',LC_ALL:'C'};
assert.equal(spawnSync(reference+'/perl',['-I'+reference+'/lib','-e','print $^V'],{env}).stdout.toString(),'v5.44.0');
const temporary=fs.mkdtempSync(path.resolve('build/bank/prototype-'));
after(()=>fs.rmSync(temporary,{recursive:true}));
const cases=[
 ['pending my and','my $x=0 and $x=7;print $x;'],
 ['pending my or','my $x=0 or $x=7;print $x;'],
 ['pending my comma','my $x=0,$x=7;print $x;'],
 ['global updated then lexical visible','my $x=0 or $x=7;print $x;{print $x;}'],
 ['global persists after lexical closes','{my $x=0 or $x=7;print $x;}print $x;'],
 ['repeated global lookup','{my $x=0 or $x=7;print $x;}print $x,$x;'],
 ['new lexical and older visible lexical','my $x=3;{my $x=0 or $x=7;print $x;}print $x;'],
 ['captured lexical beats later global','my $x=0 or $x=7;sub f {$x++}print f(),f(),$x;'],
 ['anonymous capture','my $x=0 or $x=7;my $f=sub {$x};print $f->();'],
 ['array pending visibility','my @a=($a[0]=7,8);$a[0]++;print @a;'],
 ['hash pending visibility','my %h=("k",$h{q}=7);print $h{k},$h{q}//"u";'],
 ['sort globals','my $a=9;my $b=8;print sort {$a<=>$b}(3,1,2);print $a,$b;'],
];
for(const [name,source] of cases)test('lexical visibility: '+name,()=>{
 fs.writeFileSync(temporary+'/case.pl',source);
 const p=spawnSync(reference+'/perl',['-I'+reference+'/lib','case.pl'],{cwd:temporary,env,timeout:10000});
 assert.equal(p.error,undefined);assert.equal(p.signal,null);
 const m=createBankMachine(image,source,{name:'case.pl',traceLimit:0}).run();
 assert.equal(m.fault,null);assert.notEqual(m.exitCode,null);
 assert.equal(m.exitCode===0,p.status===0);
 assert.equal(Buffer.from(m.stdout).toString(),p.stdout.toString());
 if(p.status===0)assert.equal(Buffer.from(m.stderr).toString(),p.stderr.toString());
 else assert.equal(m.exitCode,29);
 assert.deepEqual(checkBankOwnership(m.memory,s,{unitRoots:[readU32(m.memory.peekCpu(s.M32_UNIT,4))]}).problems,[]);
});
