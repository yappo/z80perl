// Intermediate evidence only. Preserve failed trials separately from the
// checked current image; never overwrite B7/B8 or a previous checkpoint.
import fs from 'node:fs';
import path from 'node:path';
import {gzipSync} from 'node:zlib';
import {createHash} from 'node:crypto';
import assert from 'node:assert/strict';
import {sourceSnapshot} from '../m7/snapshot.mjs';
const root='build/bank/b8-tenfold',dest='docs/development/results/b8-tenfold-sort-continuation';
assert(!fs.existsSync(dest),'Refusing to overwrite evidence');
const hash=b=>createHash('sha256').update(b).digest('hex');
const read=p=>JSON.parse(fs.readFileSync(p));
const image=fs.readFileSync('build/bank/runtime/image.json');
assert(image.equals(fs.readFileSync(root+'/stage38-single-result/image.json')));
const performance=read(root+'/stage38-single-result/performance-all.json');
assert(performance.complete&&performance.imageSha256===hash(image));
assert.equal(performance.results.length,7);
assert(performance.results.every(r=>r.fixedPerlMatch&&r.baselineOutputMatch&&r.exitCode===0&&!r.ownership.length));
const assessment=read(root+'/stage38-single-result/assessment.json');
assert(assessment.complete&&assessment.imageSha256===hash(fs.readFileSync(root+'/stage38-single-result/image.json')));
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
 fullFinal:'/tmp/z80-perl-stage38-bank-all.log',
 web:'/tmp/z80-perl-stage38-web.log',
 sortPrevious:'/tmp/z80-perl-stage36-sort-tests.log',
 calls:'/tmp/z80-perl-stage38-calls.log',
 returns:'/tmp/z80-perl-stage38-returns.log',
 snapshotPrevious:'/tmp/z80-perl-stage37-snapshot.log',
 bufferPrototype:'/tmp/z80-perl-stage39-buffers.log',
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
function save(from,name){const b=Buffer.from(fs.readFileSync(from,'utf8').replaceAll(process.cwd(),'<repository>').replaceAll(path.dirname(process.cwd()),'<workspace-parent>')),gz=gzipSync(b);
 fs.mkdirSync(dest+'/'+name.substring(0,name.lastIndexOf('/')),{recursive:true});fs.writeFileSync(dest+'/'+name,gz);artifacts[name]={sourceSha256:hash(b),gzipSha256:hash(gz)};}
for(const entry of fs.readdirSync(root,{withFileTypes:true})){
 if(!entry.isDirectory()||!/^stage(3[2-9]|4[01])-/.test(entry.name))continue;
 const dir=root+'/'+entry.name;
 for(const f of fs.readdirSync(dir))if(f.endsWith('.mjs')||f.endsWith('.json')&&!f.includes('.listing.')||f.endsWith('.asm')||f.endsWith('-before-jump.inc')||entry.name.endsWith('-source')||entry.name==='stage15-substr-source')save(dir+'/'+f,entry.name+'/'+f+'.gz');
}
for(const name of fs.readdirSync(root))if(/^stage(3[2-9]|4[01])-.*\.mjs$/.test(name))save(root+'/'+name,'tools/'+name+'.gz');
for(const [name,file] of Object.entries(logFiles))save(file,'tests/'+name+'.log.gz');
for(const name of fs.readdirSync('/tmp'))if(/^z80-perl-stage(3[2-9]|4[01])/.test(name)&&name.endsWith('.log'))save('/tmp/'+name,'attempts/'+name+'.gz');
for(const i of [0,1])save(root+`/assessment-b7-${i}.json`,`baseline/assessment-b7-${i}.json.gz`);
const manifest={phase:'B8 additional intermediate checkpoint',abi:read('build/bank/runtime/image.json').abi,imageSha256:hash(image),source:sourceSnapshot(),tests,
 assessment:{imageSha256:assessment.imageSha256,stage:"stage38 production image",count:rows.length,categories,regressions:rows.filter(r=>r.speedup<1),rows},
 fixedPerformance:performance.results.map(({name,tstates,totalSpeedup})=>({name,tstates,totalSpeedup})),
 limits:['Four of seven fixed inputs meet the total T-state target; work continues for the other three','Controlled wall-time acceptance remains','Final 1706 corpus, 17 capacity inputs and fresh checkout remain','No browser file-picker retry'],artifacts};
fs.writeFileSync(dest+'/manifest.json',JSON.stringify(manifest,null,2)+'\n');
fs.writeFileSync(dest+'/README.md',`# B8追加改善：一般のsortと単一戻り値

ABI27、image \`${hash(image)}\`。固定7原本と追加63原本、stage32〜38の試作・失敗・検証を保存する。全bank・分割ROM・CLI/Webの件数はmanifestを参照する。固定7原本のうち4原本が総T-stateの10倍を満たす。実時間と全原本の最終受け入れは継続中。

D152では、一般の比較ブロックをPerl 5.44.0の区間検出と併合手順へ移した。最初の試作で生じた比較回数の差は採用せず、比較ブロックへ渡す値の順序を照合した。状態を管理配列へ保存することで、入れ子の比較ブロックと実行状態の保存・復帰を扱う。D153では、単一戻り値を渡すためだけの一時配列を省いた。値のコピーとreadonly属性の意味は維持する。

stage39〜41は本体へ採用していない試作である。バッファの必要な欄だけを操作するstage39は関連115件に成功したが、測定した3原本の全体短縮は約0.7〜1.2%だった。OP・ソース位置のレコードを128件ずつ同じ領域へまとめるstage40は3原本すべてで遅くなった。既存のIDキャッシュを併用したstage41も改善が小さく、クロージャでは遅くなった。これらの測定を完成版や全面的な機能検証と扱わない。

原本別の比較、機能群ごとの集計、試作のログはmanifestと各保存ファイルを参照する。各候補の成功件数を最終試験へ合算しない。詳細は[開発記録](../../bank-b8-tenfold.md)。
`);

console.log(JSON.stringify({saved:dest,imageSha256:hash(image),artifacts:Object.keys(artifacts).length,tests,assessment:{minimum:Math.min(...rows.map(r=>r.speedup)),maximum:Math.max(...rows.map(r=>r.speedup)),regressions:rows.filter(r=>r.speedup<1)}}));
