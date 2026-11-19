import fs from 'node:fs';
import path from 'node:path';
import test from 'node:test';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {formatMedia} from '../../tools/m45/media.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['dot','.', 'a.pm','./a.pm'],
 ['slash','./','a.pm','./a.pm'],
 ['slashes','.///','a.pm','.///a.pm'],
 ['dot-lib','./lib','a.pm','./lib/a.pm'],
 ['ordinary','lib','a.pm','lib/a.pm'],
 ['direct','.', './a.pm','./a.pm'],
];
for(const[name,dir,key,registered]of cases)for(const mode of ['file','catalogue'])test(`M59 module filename ${name} ${mode}`,async()=>{
 const code=`@INC=("${dir}");require "${key}";print $INC{"${key}"},"\\n";`;
 const module='print __FILE__,"\\n";warn "loaded\\n";1;';
 const filename=registered.replace(/^\.\/+/,''),cwd=path.resolve('build/m59/module-filename',name+'-'+mode);
 fs.mkdirSync(path.dirname(path.join(cwd,filename)),{recursive:true});fs.writeFileSync(path.join(cwd,filename),module);fs.writeFileSync(path.join(cwd,'case.pl'),code);
 const p=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['case.pl'],{cwd,encoding:'utf8'});if(p.error)throw p.error;
 const sources=mode==='catalogue'?[{...source(module,registered),kind:'module'},source(code)]:[source(code)];
 const a=await ExecutionSession.create(metadata,imageText,sources,{storageBytes:mode==='file'?formatMedia([{name:filename,bytes:Buffer.from(module)}]):undefined,maxTstates:200000000}),r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
