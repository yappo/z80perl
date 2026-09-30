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
 ['first self-call','sub F (){F(1)}'],
 ['recursive execution','sub F (){if($_[0]){print "x"}else{F(1)}} F();'],
 ['previous unprototyped definition','sub F {F(1)} sub F (){F(1)}'],
 ['previous empty prototype','sub F (){7} sub F (){F(1)}'],
 ['previous prototype inside ordinary replacement','sub F (){7} sub F {F(1)}'],
 ['call after completed definition','sub F (){print 1} F(1);'],
 ['nested ordinary same name','sub F {sub F {2}1}print F();'],
 ['nested constant same name','sub F (){sub F (){2}1}print F();'],
 ['nested prototype warning','sub F {sub F (){2}1}print F();'],
 ['nested completed prototype','sub F (){sub F (){2} F(1)}'],
 ['nested different name','sub F (){sub G {F(1)};3}print G();'],
 ['bare previous constant','sub F (){7}sub F (){F}print F;'],
 ['same constant through completed call','sub F (){7}sub F (){F()}print F;'],
 ['same constant after taking code reference','sub F (){7}my $f=\\&F;sub F (){F}print F;'],
 ['same constant after forward call','F();sub F (){7}sub F (){F}print F;'],
 ['same boolean singleton','sub F (){1==1}sub F (){1==1}print F;'],
 ['same false boolean','sub F (){!1}sub F (){2<1}print "[",F,"]";'],
 ['boolean after code reference','sub F (){1==1}my $f=\\&F;sub F (){defined(2)}print F;'],
 ['equal distinct constants','sub F (){7}sub F (){7}print F;'],
 ['earlier constant call stays folded','sub F (){1}print F;sub F (){2}print F;'],
 ['code reference bypasses prototype','sub F (){print $_[0]}my $f=\\&F;$f->(7);'],
 ['nested definition then later replacement','sub F {sub F {2}1}sub F {3}print F();'],
];
for(const [name,source] of cases)test('definition visibility: '+name,()=>{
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
