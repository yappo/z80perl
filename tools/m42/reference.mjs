import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
export function reference(name,code,modules={}){
 const cwd=path.resolve('build/m42/reference',name);fs.mkdirSync(cwd,{recursive:true});fs.writeFileSync(path.join(cwd,'case.pl'),code);
 for(const [name,body] of Object.entries(modules)){const target=path.join(cwd,name);fs.mkdirSync(path.dirname(target),{recursive:true});fs.writeFileSync(target,body);}
 const env=Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL')));
 const r=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['-Ilib','case.pl'],{cwd,env,timeout:5000});if(r.error)throw r.error;
 if(r.signal)throw Error(`Pinned Perl terminated by ${r.signal} for ${name}; no comparison result`);
 return {status:r.status,stdout:r.stdout.toString(),stderr:r.stderr.toString()};
}
