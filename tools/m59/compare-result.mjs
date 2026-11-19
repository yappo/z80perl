// Compare a completed original-module run, including deliberately failing TAP.
// Reference execution is verification only; it never supplies Z80 results.
import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {createHash} from 'node:crypto';
import {cases} from './cases.mjs';

const file=process.argv[2];
if(!file)throw Error('Usage: node tools/m59/compare-result.mjs RESULT.json');
const actual=JSON.parse(fs.readFileSync(file));
const caseName=actual.caseName??Object.keys(cases).find(key=>cases[key]===actual.code);
if(!Object.hasOwn(cases,caseName)||cases[caseName]!==actual.code)throw Error('Result source does not match an acceptance case');
const cwd=path.resolve('build/m59/reference',caseName);
fs.mkdirSync(cwd,{recursive:true});fs.writeFileSync(path.join(cwd,'case.pl'),actual.code);
const root=path.resolve('build/m0/reference/perl-5.44.0');
const env=Object.fromEntries(Object.entries(process.env).filter(([key])=>!key.startsWith('PERL')));
const p=spawnSync(path.join(root,'perl'),['-I'+path.join(root,'lib'),'case.pl'],{cwd,env,timeout:10000,maxBuffer:1024*1024});
if(p.error)throw p.error;
if(p.signal||p.status===null)throw Error('Reference did not finish normally');
const reference={status:p.status,stdout:p.stdout.toString(),stderr:p.stderr.toString()};
fs.writeFileSync(path.join(cwd,'result.json'),JSON.stringify(reference,null,2)+'\n');
const checks={
 finished:['normal','abnormal'].includes(actual.status),
 exitCode:actual.exitCode===reference.status,
 stdout:actual.stdout===reference.stdout,
 stderr:actual.stderr===reference.stderr,
 ownership:Array.isArray(actual.ownership)&&actual.ownership.length===0,
};
const result={caseName,image:actual.image,tstates:actual.tstates,
 sourceSha256:createHash('sha256').update(actual.code).digest('hex'),reference:'Perl 5.44.0',
 checks,passed:Object.values(checks).every(Boolean)};
fs.writeFileSync(file+'.comparison.json',JSON.stringify(result,null,2)+'\n');
console.log(JSON.stringify(result,null,2));
if(!result.passed)process.exitCode=1;
