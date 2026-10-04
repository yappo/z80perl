// Intermediate evidence only. Preserve failed trials separately from the
// checked current image; never overwrite B7/B8 or a previous checkpoint.
import fs from 'node:fs';
import {gzipSync} from 'node:zlib';
import {createHash} from 'node:crypto';
import assert from 'node:assert/strict';
import {sourceSnapshot} from '../m7/snapshot.mjs';
const root='build/bank/b8-tenfold',dest='docs/development/results/b8-tenfold-known-rom';
assert(!fs.existsSync(dest),'Refusing to overwrite evidence');
const hash=b=>createHash('sha256').update(b).digest('hex');
const read=p=>JSON.parse(fs.readFileSync(p));
const image=fs.readFileSync('build/bank/runtime/image.json');
assert(image.equals(fs.readFileSync(root+'/stage29-known-rom/image.json')));
const performance=read(root+'/stage29-known-rom/performance-all.json');
assert(performance.complete&&performance.imageSha256===hash(image));
assert.equal(performance.results.length,7);
assert(performance.results.every(r=>r.fixedPerlMatch&&r.baselineOutputMatch&&r.exitCode===0&&!r.ownership.length));
const assessment=read(root+'/stage29-known-rom/assessment.json');
assert(assessment.complete&&assessment.imageSha256===hash(fs.readFileSync(root+'/stage29-known-rom/image.json')));
const old=[0,1].flatMap(i=>read(root+`/assessment-b7-${i}.json`).results);
assert.equal(old.length,63);assert.equal(assessment.results.length,63);
const rows=assessment.results.map(r=>{
 const b=old.find(x=>x.name===r.name);assert(b&&b.sourceSha256===r.sourceSha256);
 return {name:r.name,category:r.category,tstates:r.tstates,baselineTstates:b.tstates,speedup:b.tstates/r.tstates,
  outputMatch:JSON.stringify(r.actual)===JSON.stringify(b.actual),referenceClassificationUnchanged:r.fixedPerlMatch===b.fixedPerlMatch};
});
assert(rows.every(r=>r.outputMatch&&r.referenceClassificationUnchanged));
const categories=Object.fromEntries([...new Set(rows.map(r=>r.category))].map(c=>{
 const a=rows.filter(r=>r.category===c).map(r=>r.speedup).sort((a,b)=>a-b),mid=Math.floor(a.length/2);
 return [c,{count:a.length,minimum:a[0],median:a.length%2?a[mid]:(a[mid-1]+a[mid])/2,maximum:a.at(-1)}];
}));
const logFiles={
 fullFinal:'/tmp/z80-perl-stage29-all-bank.log',
 web:'/tmp/z80-perl-stage29-web.log',
 focused:'/tmp/z80-perl-stage29-tests.log',
 buffers:'/tmp/z80-perl-stage28-tests.log',
 corrected:'/tmp/z80-perl-stage27-recheck.log',
};
const tests={};
for(const [name,file] of Object.entries(logFiles)){
 const s=fs.readFileSync(file,'utf8'),count=k=>[...s.matchAll(new RegExp(`ℹ ${k} (\\d+)`, 'g'))].map(m=>Number(m[1]));
 const total=count('tests'),pass=count('pass'),fail=count('fail');
 assert.equal(total.length,name==='fullFinal'?2:1,file);
 tests[name]=total.map((n,i)=>({total:n,pass:pass[i],fail:fail[i]}));
 if(name!=='fullInitial')assert(tests[name].every(x=>x.fail===0),file);
}
fs.mkdirSync(dest,{recursive:true});const artifacts={};
function save(from,name){const b=Buffer.from(fs.readFileSync(from,'utf8').replaceAll(process.cwd(),'<repository>')),gz=gzipSync(b);
 fs.mkdirSync(dest+'/'+name.substring(0,name.lastIndexOf('/')),{recursive:true});fs.writeFileSync(dest+'/'+name,gz);artifacts[name]={sourceSha256:hash(b),gzipSha256:hash(gz)};}
for(const entry of fs.readdirSync(root,{withFileTypes:true})){
 if(!entry.isDirectory()||!/^stage(2[1-9]|3[01])-/.test(entry.name))continue;
 const dir=root+'/'+entry.name;
 for(const f of fs.readdirSync(dir))if(f.endsWith('.mjs')||f.endsWith('.json')&&!f.includes('.listing.')||f.endsWith('.asm')||f.endsWith('-before-jump.inc')||entry.name.endsWith('-source')||entry.name==='stage15-substr-source')save(dir+'/'+f,entry.name+'/'+f+'.gz');
}
for(const [name,file] of Object.entries(logFiles))save(file,'tests/'+name+'.log.gz');
for(const name of fs.readdirSync('/tmp'))if(/^z80-perl-stage(2[1-9]|3[01])/.test(name)&&name.endsWith('.log'))save('/tmp/'+name,'attempts/'+name+'.gz');
for(const i of [0,1])save(root+`/assessment-b7-${i}.json`,`baseline/assessment-b7-${i}.json.gz`);
const manifest={phase:'B8 additional intermediate checkpoint',abi:read('build/bank/runtime/image.json').abi,imageSha256:hash(image),source:sourceSnapshot(),tests,
 assessment:{imageSha256:assessment.imageSha256,stage:"stage29 production image",count:rows.length,categories,regressions:rows.filter(r=>r.speedup<1),rows},
 fixedPerformance:performance.results.map(({name,tstates,totalSpeedup})=>({name,tstates,totalSpeedup})),
 limits:['Four of seven fixed inputs meet the total T-state target; work continues for the other three','Controlled wall-time acceptance remains','Generic comparator still uses insertion sort','Final 1706 corpus, 17 capacity inputs and fresh checkout remain','No browser file-picker retry'],artifacts};
fs.writeFileSync(dest+'/manifest.json',JSON.stringify(manifest,null,2)+'\n');
fs.writeFileSync(dest+'/README.md',`# B8追加改善：確定した格納先とROM呼び出し

ABI26、image \`${hash(image)}\`。stage29の固定7原本と追加63原本、stage21〜29の試作・失敗を保存する。全bank1,880件・分割ROM243件・CLI/Web26件が成功した。7原本のうち4原本が総T-stateの10倍を満たす。実時間と全原本の最終受け入れは継続中。

D148〜D151で、生成直後の値の直接参照、空引数の遅延生成、コメント走査領域の衝突修正、呼び出し元と先のROMが確定する場合の切り替えを記録した。各候補の成功件数を最終試験へ合算しない。stage30の単一規則還元とstage31のvectorページキャッシュは、測定した3原本の改善が小さく、本体へ採用していない。stage31は範囲検査の不足があり、機能の検証も完了していない。

原本ごとの倍率、出力・終了状態、固定Perlの分類、機能群ごとの集計はmanifestを参照する。[開発記録](../../bank-b8-tenfold.md)に理由と残る作業を記載した。
`);
console.log(JSON.stringify({saved:dest,imageSha256:hash(image),artifacts:Object.keys(artifacts).length,tests,assessment:{minimum:Math.min(...rows.map(r=>r.speedup)),maximum:Math.max(...rows.map(r=>r.speedup)),regressions:rows.filter(r=>r.speedup<1)}}));
