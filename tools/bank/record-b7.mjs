import fs from 'node:fs';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {gzipSync} from 'node:zlib';
import {execFileSync} from 'node:child_process';
import {sourceSnapshot} from '../m7/snapshot.mjs';
const input='build/bank/b7',destination=process.argv[2]??'docs/development/results/bank-b7';
if(fs.existsSync(destination))throw Error('Refusing to overwrite evidence');
const hash=b=>createHash('sha256').update(b).digest('hex'),json=p=>JSON.parse(fs.readFileSync(p));
const imageBytes=fs.readFileSync(input+'/image.json'),image=json(input+'/image.json'),imageSha256=hash(imageBytes);
if(image.abi!==24||hash(fs.readFileSync('build/bank/runtime/image.json'))!==imageSha256)throw Error('Unexpected final image');
const corpus=json(input+'/corpus-summary.json'),capacity=json(input+'/capacity-comparison.json'),performance=json(input+'/performance.json');
if(corpus.count!==1706||corpus.migrationUnresolved!==0||Object.keys(corpus.imageCounts).length!==1||corpus.imageCounts[imageSha256]!==1706)throw Error('Incomplete migration');
if(capacity.imageSha256!==imageSha256||capacity.count!==17||capacity.failures!==0||capacity.results.some(r=>!r.passed||r.ownership.length))throw Error('Incomplete capacity comparison');
if(performance.imageSha256!==imageSha256||performance.results.length!==7||performance.results.some(r=>r.termination!=='normal'||r.fault||r.ownership.length))throw Error('Incomplete performance measurement');
const performanceValidation=json(input+'/performance-validation.json');
if(!performanceValidation.passed||performanceValidation.count!==7||performanceValidation.imageSha256!==imageSha256||performanceValidation.results.length!==7||performance.results.some(r=>!performanceValidation.results.some(v=>v.name===r.name&&v.sourceSha256===r.sourceSha256&&v.referenceMatched)))throw Error('Performance reference comparison incomplete');
const reproduced=json(input+'/reproduction-final/report.json');
if(!reproduced.passed||!reproduced.artifacts['bank/runtime/image.json']?.identical||reproduced.artifacts['bank/runtime/image.json'].sha256!==imageSha256)throw Error('Incomplete reproduction');
const current=sourceSnapshot();if(current.fingerprint!==reproduced.source.fingerprint)throw Error('Executable source changed after reproduction');
function tests(text){
 const groups=[...text.matchAll(/^(?:ℹ|#) tests (\d+)\r?\n(?:ℹ|#) suites \d+\r?\n(?:ℹ|#) pass (\d+)\r?\n(?:ℹ|#) fail (\d+)\r?\n(?:ℹ|#) cancelled (\d+)\r?\n(?:ℹ|#) skipped (\d+)\r?\n(?:ℹ|#) todo (\d+)/gm)].map(m=>m.slice(1).map(Number));
 if(groups.length!==5||groups.some(([n,p,...failures])=>n!==p||failures.some(Boolean)))throw Error('Fresh full test log is not complete');
 const dependency=[...text.matchAll(/^\s*Tests\s+(\d+) passed \(\d+\)/gm)];
 if(dependency.length!==1||Number(dependency[0][1])!==397)throw Error('Dependency result missing');
 return {dependency:397,groups:groups.map(g=>g[0]),total:397+groups.reduce((n,g)=>n+g[0],0)};
}
const freshLog=fs.readdirSync(input+'/reproduction-final').find(p=>p.endsWith('-all-tests.log'));
const fullTests=tests(fs.readFileSync(input+'/reproduction-final/'+freshLog,'utf8'));
const processes=json(input+'/corpus-processes.json');if(processes.length!==8||processes.some(p=>p.signal||![0,1].includes(p.code)))throw Error('Corpus process incomplete');
const browser=json(input+'/browser-final.json');
if(browser.stdout!=='item:Perl, item:Z80, item:OP\nsum=28; count=3\nshared=13\n'||browser.ramPages!=='64'||browser.observationIssues?.length)throw Error('Browser evidence incomplete');
const browserComparison=json(input+'/browser-cli-comparison.json');
if(!browserComparison.passed||!browserComparison.wholeObservationEqual||browserComparison.imageSha256!==imageSha256||browserComparison.source!==browser.source||browserComparison.stdout!==browser.stdout||browserComparison.reference.status!==0||browserComparison.reference.stdout!==browser.stdout||browserComparison.reference.stderr!=='')throw Error('Browser/CLI/reference comparison incomplete');
const manifest={phase:'B7',abi:24,imageSha256,gitHead:execFileSync('git',['rev-parse','HEAD'],{encoding:'utf8'}).trim(),source:current,
 tests:fullTests,migration:{count:corpus.count,exact:corpus.migrationExact,identity:corpus.migrationIdentity,corrected:corpus.migrationCorrected,unresolved:corpus.migrationUnresolved},reference:corpus.referenceOutcomes,
 capacityCases:17,performanceCases:7,pages:image.pages.map(p=>({id:p.id,sha256:hash(Buffer.from(p.bytes))})),artifacts:{}};
fs.mkdirSync(destination,{recursive:true});
const sanitize=t=>t.replaceAll(process.cwd(),'<repository>').replace(/\/var\/folders\/[^\s"']*?\/z80-perl-bank-b7-[^\s"']*/g,'<fresh-checkout>').replace(/\/private\/var\/folders\/[^\s"']*?\/z80-perl-bank-b7-[^\s"']*/g,'<fresh-checkout>');
function save(name,bytes){const out=path.join(destination,name);fs.mkdirSync(path.dirname(out),{recursive:true});fs.writeFileSync(out,bytes);manifest.artifacts[name]=hash(bytes);}
function copy(from,to,{gzip=false,text=false}={}){let bytes=fs.readFileSync(from);if(text)bytes=Buffer.from(sanitize(bytes.toString()));save(to,gzip?gzipSync(bytes):bytes);}
copy(input+'/image.json','image.json');
for(const name of ['corpus-summary','capacity-comparison','performance','performance-before-input-limit','performance-large','performance-validation','corpus-processes','observer-probe','browser-result','browser-final','browser-observation','browser-cli-comparison','initial-attempt-stop','measurement-attempt-stop'])copy(input+'/'+name+'.json',name+'.json.gz',{gzip:true,text:true});
for(let i=0;i<8;i++)copy(input+`/corpus-${i}.json`,`corpus-${i}.json.gz`,{gzip:true,text:true});
for(const dir of ['reproduction','reproduction-intermediate','reproduction-final'])for(const name of fs.readdirSync(input+'/'+dir))copy(input+'/'+dir+'/'+name,dir+'/'+name+'.gz',{gzip:true,text:true});
for(const [name,file] of [['initial-all','/tmp/bank-b7-all.log'],['kernel-failure','/tmp/bank-b7-kernel-failure.log'],['kernel-fixed','/tmp/bank-b7-kernel-fixed.log'],['measurement','/tmp/bank-b7-measurement.log'],['observation','/tmp/bank-b7-observation.log']])copy(file,name+'.log.gz',{gzip:true,text:true});
copy(input+'/observation-contention.log','observation-host-timeout.log.gz',{gzip:true,text:true});
copy('/tmp/bank-b7-worker-recheck.log','worker-host-timeout.log.gz',{gzip:true,text:true});
copy(input+'/worker-extended-host.log','worker-extended-host.log.gz',{gzip:true,text:true});
copy(input+'/performance-input-limit.log','performance-input-limit.log.gz',{gzip:true,text:true});
copy(input+'/measure-acceptance-before-input-limit.mjs','measure-acceptance-before-input-limit.mjs.gz',{gzip:true,text:true});
copy(input+'/validate-performance.mjs','validate-performance.mjs.gz',{gzip:true,text:true});
copy(input+'/browser-final.png','browser.png');
save('README.md',Buffer.from(`# B7の保存成果\n\nABI24、image SHA-256: \`${imageSha256}\`。新checkoutの全試験${fullTests.total}件、移行1,706原本、旧容量17原本、性能7入力を記録する。固定Perlの一致・相違・参照未完了はmanifestとcorpus-summaryで分ける。B6で中止したブラウザfile picker復帰とdownload完了は確認済みに含めない。\n\n初回のABI期待値の失敗、観測の0 ID問題と修正後、原本hash、生成物hashも保持する。全条件と制約は[B7記録](../../bank-b7.md)を参照。\n`));
fs.writeFileSync(destination+'/manifest.json',JSON.stringify(manifest,null,2)+'\n');console.log('Saved '+destination);
