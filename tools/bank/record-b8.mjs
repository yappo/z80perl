import fs from 'node:fs';
import path from 'node:path';
import {gzipSync} from 'node:zlib';
import {createHash} from 'node:crypto';
import assert from 'node:assert/strict';
import {sourceSnapshot} from '../m7/snapshot.mjs';
const input='build/bank/b8',destination=process.argv[2]??'docs/development/results/bank-b8';
assert(!fs.existsSync(destination),'Refusing to overwrite evidence');
const hash=b=>createHash('sha256').update(b).digest('hex'),json=p=>JSON.parse(fs.readFileSync(p));
const imageBytes=fs.readFileSync('build/bank/runtime/image.json'),image=JSON.parse(imageBytes),imageSha256=hash(imageBytes);
const corpus=json(input+'/corpus-summary.json'),capacity=json(input+'/capacity-comparison.json'),performance=json(input+'/performance.json'),baseline=json(input+'/baseline-comparison.json'),reproduction=json(input+'/reproduction/report.json');
assert.equal(image.abi,24);assert.equal(corpus.count,1706);assert.equal(corpus.migrationUnresolved,0);assert.deepEqual(corpus.imageCounts,{[imageSha256]:1706});
assert(baseline.passed);assert.equal(baseline.count,1706);assert.equal(capacity.imageSha256,imageSha256);assert.equal(capacity.count,17);assert.equal(capacity.failures,0);
assert.equal(performance.imageSha256,imageSha256);assert(performance.complete);assert.equal(performance.results.length,7);assert(performance.results.every(r=>r.fixedPerlMatch&&r.baselineOutputMatch&&r.exitCode===0&&!r.fault&&!r.ownership.length));
assert(reproduction.passed);assert.equal(reproduction.artifacts['bank/runtime/image.json'].sha256,imageSha256);const source=sourceSnapshot();assert.equal(source.fingerprint,reproduction.source.fingerprint);
const sanitize=t=>t.replaceAll(process.cwd(),'<repository>').replace(/\/(?:private\/)?var\/folders\/[^\s"']*?\/z80-perl-bank-b8-[^\s"']*/g,'<fresh-checkout>');
const artifacts={};fs.mkdirSync(destination,{recursive:true});
function save(from,name,{gzip=true}={}){let bytes=fs.readFileSync(from);if(gzip)bytes=gzipSync(Buffer.from(sanitize(bytes.toString())));const out=path.join(destination,name);fs.mkdirSync(path.dirname(out),{recursive:true});fs.writeFileSync(out,bytes);artifacts[name]=hash(bytes);}
save('build/bank/runtime/image.json','image.json',{gzip:false});
for(const name of ['corpus-summary','capacity-comparison','performance','baseline-comparison'])save(`${input}/${name}.json`,`${name}.json.gz`);
for(let i=0;i<4;i++)save(`${input}/corpus-${i}.json`,`corpus-${i}.json.gz`);
for(const file of fs.readdirSync(input+'/reproduction'))save(input+'/reproduction/'+file,'reproduction/'+file+'.gz');
for(const file of fs.readdirSync(input+'/attempts'))save(input+'/attempts/'+file,'attempts/'+file+'.gz');
const testLog=fs.readdirSync(input+'/reproduction').find(p=>p.endsWith('-all-tests.log')),text=fs.readFileSync(input+'/reproduction/'+testLog,'utf8');
const groups=[...text.matchAll(/^(?:ℹ|#) tests (\d+)\r?\n(?:ℹ|#) suites \d+\r?\n(?:ℹ|#) pass (\d+)\r?\n(?:ℹ|#) fail (\d+)\r?\n(?:ℹ|#) cancelled (\d+)\r?\n(?:ℹ|#) skipped (\d+)\r?\n(?:ℹ|#) todo (\d+)/gm)].map(m=>m.slice(1).map(Number));
assert.equal(groups.length,5);assert(groups.every(([n,p,...bad])=>n===p&&!bad.some(Boolean)));const deps=[...text.matchAll(/^\s*Tests\s+(\d+) passed \(\d+\)/gm)];assert.equal(deps.length,1);const dependency=Number(deps[0][1]);assert.equal(dependency,397);
const manifest={phase:'B8',abi:image.abi,imageSha256,source,tests:{dependency,groups:groups.map(g=>g[0]),total:dependency+groups.reduce((n,g)=>n+g[0],0)},
 pages:image.pages.map(p=>({id:p.id,sha256:hash(Buffer.from(p.bytes))})),migration:{count:corpus.count,exact:corpus.migrationExact,identity:corpus.migrationIdentity,corrected:corpus.migrationCorrected,unresolved:corpus.migrationUnresolved},reference:corpus.referenceOutcomes,
 baselineComparison:{count:baseline.count,exact:baseline.exact,identity:baseline.identity},capacityCases:17,performanceCases:7,
 performanceTarget:{minimumSpeedup:10,measure:'Total Z80 T-states, same seven original inputs',met:performance.results.every(r=>r.totalSpeedup>=10)},
 limitations:['CPU/ASM dependency unchanged','Reference outcomes include existing differences; not full Perl compatibility','Browser file-picker restoration and download completion not retested','Instrumented elapsed timings are descriptive, not controlled wall-time speed comparisons'],artifacts};
fs.writeFileSync(destination+'/manifest.json',JSON.stringify(manifest,null,2)+'\n');
fs.writeFileSync(destination+'/README.md',`# B8の保存成果\n\nABI24、image SHA-256: \`${imageSha256}\`。全試験${manifest.tests.total}件、B7との1,706原本比較、旧容量17原本、性能7入力と再構築を保存した。入力ごとの倍率と10倍目標の達否はmanifest・performanceを参照する。\n\n途中の失敗はattemptsへ保存し、最終版の成功へ足していない。詳しくは[B8開発記録](../../bank-b8.md)。\n`);
console.log(JSON.stringify({saved:destination,tests:manifest.tests,totalSpeedupTargetMet:manifest.performanceTarget.met}));
