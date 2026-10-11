import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {sourceSnapshot,git} from '../m7/snapshot.mjs';
import {cases,reference} from './reference.mjs';
const output=process.argv[2]??'build/m29/record';
assert(!fs.existsSync(output),'Do not replace previous evidence');
const hash=bytes=>createHash('sha256').update(bytes).digest('hex');
const bytes=fs.readFileSync('build/bank/runtime/image.json'),image=JSON.parse(bytes);
for(const file of ['build/m29/candidate12/image.json','build/web/image.json'])
 assert(bytes.equals(fs.readFileSync(file)),file+' differs from the tested image');
assert.equal(git('-C','z80emuweb','status','--porcelain'),'');
const groups=[
 ['tests11.log',1,'54 pass; the 260-block input hit the original 2e9 T-state limit'],
 ['capacity11.log',0,'Same input and RAM, 4e9 limit; Z80 records queue length before final execution and release'],
 ['regression11.log',0,'Compiler, call/value/ownership, loader, exceptions and source locations'],
 ['web11.log',1,'38 pass; one old M27 assertion expected the missing BEGIN failure suffix'],
 ['import-diagnostic11.log',0,'Fixed Perl full diagnostic comparison replaces the old missing-suffix expectation'],
 ['phase-location11.log',0,'All generated phase OPs retain source locations'],
 ['lexer-fallthrough11.log',1,'Reproduces the keyword branch regression for length==3 before the final fix'],
 ['final12.log',0,'Final image: phase comparisons, release, lexer and source locations; long unchanged capacity/lexer cases are excluded'],
 ['entry12.log',0,'Final image: shared CLI/Web session and Worker'],
];
const tests=groups.map(([name,fail,note])=>{
 const data=fs.readFileSync('build/m29/'+name,'utf8');
 const count=field=>{const m=data.match(new RegExp('ℹ '+field+' (\\d+)'));assert(m,'Incomplete log: '+name);return Number(m[1]);};
 const version=name.includes('12')?12:11;
 const result={name,imageSha256:hash(fs.readFileSync('build/m29/candidate'+version+'/image.json')),tests:count('tests'),pass:count('pass'),fail:count('fail'),note};
 assert.equal(result.fail,fail,name);assert.equal(count('cancelled'),0,name);return result;
});
const snapshot=sourceSnapshot(),example=JSON.parse(fs.readFileSync('build/m29/example.json'));
assert.equal(example.status,'normal');assert.equal(example.stderr,'');
assert.equal(example.stdout,fs.readFileSync('build/m29/example.perl.stdout','utf8'));
const report={
 baseCommit:snapshot.baseCommit,sourceFingerprint:snapshot.fingerprint,dependency:snapshot.submodule,dependencyClean:true,
 abi:image.abi,imageSha256:hash(bytes),romPages:image.pages.length,residentBytes:image.placements[0].bytes,
 parser:JSON.parse(fs.readFileSync('build/bank/parser/parser-report.json')).constants,
 tests,
 capacity:{queued:260,maxTstates:4_000_000_000,tstates:Number(fs.readFileSync('build/m29/capacity11.log','utf8').match(/M29 capacity T-states: (\d+)/)?.[1]),imageSha256:hash(fs.readFileSync('build/m29/candidate11/image.json'))},
 originalModuleProbe:JSON.parse(fs.readFileSync('build/m29/original-gap.json')),
 comparisons:cases.map(([name,code,modules={}])=>({name,sourceSha256:hash(code),modules:Object.fromEntries(Object.entries(modules).map(([name,code])=>[name,hash(code)])),reference:reference(name,code,modules),comparison:name==='syntax-tail'?'stdout and abnormal termination; Z80 syntax diagnostic retained':'stdout, stderr, normal/abnormal termination and ownership asserted by m29-phases.test.mjs'})),
 example:{source:'examples/m29/phases.pl',sourceSha256:hash(fs.readFileSync('examples/m29/phases.pl')),status:example.status,stdout:example.stdout,stderr:example.stderr,tstates:example.tstates},
 browser:{sample:'初期化から終了まで',status:'normal',stdoutBytes:143,stderrBytes:0,tstates:17027619,screenshot:'build/m29/browser.png'},
 note:'Test groups overlap and are not summed. Unix numeric exit status is not equated with the Z80 status code. Raw logs and generated files remain under ignored build/m29.',
};
assert(Number.isSafeInteger(report.capacity.tstates)&&report.capacity.tstates>2_000_000_000);
fs.mkdirSync(output,{recursive:true});fs.writeFileSync(output+'/summary.json',JSON.stringify(report,null,2)+'\n');
console.log(JSON.stringify({imageSha256:report.imageSha256,tests,comparisons:report.comparisons.length}));
