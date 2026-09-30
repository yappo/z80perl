import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {createBankMachine} from '../../tools/bank/run.mjs';
import {checkBankOwnership,readU32} from '../../tools/shared/bank-inspect.mjs';
const image=JSON.parse(fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json')),s=image.kernel.symbols;
const reference=path.resolve('build/m0/reference/perl-5.44.0');
const env={...Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL'))),LC_ALL:'C',LANG:'C'};
assert.equal(spawnSync(reference+'/perl',['-I'+reference+'/lib','-e','print $^V'],{env}).stdout.toString(),'v5.44.0');
const temporary=fs.mkdtempSync(path.resolve('build/bank/diagnostic-location-'));
after(()=>fs.rmSync(temporary,{recursive:true}));
for(const verb of ['warn','die'])for(const [name,source] of [
 ['multiline',`\n# comment\n${verb}\n "message",\n 12;\nprint "ok";`],
 ['empty-message',`${verb}\n undef;`],
 ['subroutine',`sub f {\n${verb}\n "inside";\n}f();print "after";`],
 ['trailing-newline',`${verb}\n "line\\n";print "after";`],
])test(`${name} ${verb} uses the keyword location from fixed Perl`,()=>{
 fs.writeFileSync(temporary+'/case.pl',source);
 const p=spawnSync(reference+'/perl',['-I'+reference+'/lib','case.pl'],{cwd:temporary,env,timeout:10000});
 assert.equal(p.error,undefined);assert.equal(p.signal,null);
 const m=createBankMachine(image,source,{name:'case.pl',traceLimit:0}).run();
 assert.equal(m.fault,null);assert.equal(m.exitCode,verb==='die'?35:0);
 assert.equal(m.exitCode===0,p.status===0);
 assert.equal(Buffer.from(m.stdout).toString(),p.stdout.toString());
 assert.equal(Buffer.from(m.stderr).toString(),p.stderr.toString());
 assert.deepEqual(checkBankOwnership(m.memory,s,{unitRoots:[readU32(m.memory.peekCpu(s.M32_UNIT,4))]}).problems,[]);
});

for(const source of ['++(1+2);','1=2;','(1?$a:$b)=3;','substr("abc",0,1)="X";'])test('unsupported assignment diagnostic: '+source,()=>{
 const m=createBankMachine(image,source,{name:'case.pl',traceLimit:0}).run();
 assert.equal(m.fault,null);assert.equal(m.exitCode,32);
 assert.equal(Buffer.from(m.stderr).toString(),'Z80 unsupported assignment target at case.pl line 1.\n');
 assert.deepEqual(checkBankOwnership(m.memory,s,{unitRoots:[readU32(m.memory.peekCpu(s.M32_UNIT,4))]}).problems,[]);
});
