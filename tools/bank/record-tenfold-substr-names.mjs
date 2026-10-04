// Intermediate evidence only. Preserve failed trials separately from the
// checked current image; never overwrite B7/B8 or a previous checkpoint.
import fs from 'node:fs';
import path from 'node:path';
import {gzipSync} from 'node:zlib';
import {createHash} from 'node:crypto';
import assert from 'node:assert/strict';
import {sourceSnapshot} from '../m7/snapshot.mjs';
const root='build/bank/b8-tenfold',dest='docs/development/results/b8-tenfold-substr-names';
assert(!fs.existsSync(dest),'Refusing to overwrite evidence');
const hash=b=>createHash('sha256').update(b).digest('hex');
const read=p=>JSON.parse(fs.readFileSync(p));
const image=fs.readFileSync('build/bank/runtime/image.json');
assert(image.equals(fs.readFileSync(root+'/stage48-context-clear/image.json')));
const performance=read(root+'/stage48-context-clear/performance-all.json');
assert(performance.complete&&performance.imageSha256===hash(image));
assert.equal(performance.results.length,7);
assert(performance.results.every(r=>r.fixedPerlMatch&&r.baselineOutputMatch&&r.exitCode===0&&!r.ownership.length));
const assessment=read(root+'/stage48-context-clear/assessment.json');
assert(assessment.complete&&assessment.imageSha256===hash(fs.readFileSync(root+'/stage48-context-clear/image.json')));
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
const logFiles={fullFinal:'/tmp/z80-perl-stage48-bank-all.log',focused:'/tmp/z80-perl-stage48-focused.log',snapshot:'/tmp/z80-perl-stage48-name-snapshot.log',web:'/tmp/z80-perl-stage48-web.log'};
const tests={};
for(const [name,file] of Object.entries(logFiles)){
 const s=fs.readFileSync(file,'utf8'),count=k=>[...s.matchAll(new RegExp(`ℹ ${k} (\\d+)`, 'g'))].map(m=>Number(m[1]));
 const total=count('tests'),pass=count('pass'),fail=count('fail');
 assert.equal(total.length,name==='fullFinal'?2:1,file);
 tests[name]=total.map((n,i)=>({total:n,pass:pass[i],fail:fail[i]}));
 assert(tests[name].every(x=>x.fail===0&&x.total===x.pass),file);
}
fs.mkdirSync(dest,{recursive:true});const artifacts={};
function save(from,name){const b=Buffer.from(fs.readFileSync(from,'utf8').replaceAll(process.cwd(),'<repository>').replaceAll(path.dirname(process.cwd()),'<workspace-parent>')),gz=gzipSync(b);
 fs.mkdirSync(path.dirname(dest+'/'+name),{recursive:true});fs.writeFileSync(dest+'/'+name,gz);artifacts[name]={sourceSha256:hash(b),gzipSha256:hash(gz)};}
for(const entry of fs.readdirSync(root,{withFileTypes:true})){
 if(!entry.isDirectory()||!/^stage(4[2-9]|5[01])-/.test(entry.name))continue;
 const dir=root+'/'+entry.name;
 for(const f of fs.readdirSync(dir))if(f.endsWith('.mjs')||f.endsWith('.json')&&!f.includes('.listing.')||f.endsWith('.asm')||entry.name.endsWith('-source'))save(dir+'/'+f,entry.name+'/'+f+'.gz');
}
for(const name of fs.readdirSync(root))if(/^stage(4[2-9]|5[01])-.*\.mjs$/.test(name))save(root+'/'+name,'tools/'+name+'.gz');
for(const [name,file] of Object.entries(logFiles))save(file,'tests/'+name+'.log.gz');
for(const name of fs.readdirSync('/tmp'))if(/^z80-perl-stage(4[2-9]|5[01])/.test(name)&&name.endsWith('.log'))save('/tmp/'+name,'attempts/'+name+'.gz');
for(const i of [0,1])save(root+`/assessment-b7-${i}.json`,`baseline/assessment-b7-${i}.json.gz`);
const manifest={phase:'B8 additional intermediate checkpoint',abi:read('build/bank/runtime/image.json').abi,imageSha256:hash(image),source:sourceSnapshot(),tests,
 assessment:{imageSha256:assessment.imageSha256,stage:'stage48 production image',count:rows.length,categories,regressions:rows.filter(r=>r.speedup<1),rows},
 fixedPerformance:performance.results.map(({name,tstates,totalSpeedup})=>({name,tstates,totalSpeedup})),
 limits:['Four of seven fixed inputs meet the total T-state target; work continues for the other three','Controlled wall-time acceptance remains','Final 1706 corpus, 17 capacity inputs and fresh checkout remain','No browser file-picker retry','Stages45,49,50,51 are prototypes not adopted in production; stages49/50 have no ownership inspection'],artifacts};
fs.writeFileSync(dest+'/manifest.json',JSON.stringify(manifest,null,2)+'\n');
fs.writeFileSync(dest+'/README.md',`# B8追加改善：文字列更新・変数名・ページ初期化

ABI27、image \`${hash(image)}\`。D154〜D156の実装・検証とstage42〜51の試作を保存する。最終候補stage48の全bank1,980件・分割ROM249件、別途追加した解析中の保存復帰1件、CLI/Web/Worker26件は成功した。集中190件は重なる検証を含むため、全体件数へ合算しない。

固定7原本の出力・終了状態・所有関係は一致し、4原本が総T-stateの10倍目標を満たす。追加63原本もB7との出力・終了状態・固定Perlの分類に変化はなく、速度低下は0件だった。改善倍率は2.55〜79.69倍。原本ごとの値と機能群別の集計はmanifestを参照する。制御した実時間、全1,706原本、容量17原本、新しい作業ディレクトリでの最終受け入れは残る。

stage45の空padの再利用、stage49/50のソース位置配列、stage51のID索引の最下段の再利用は本体へ採用していない。特にstage49/50は新しい位置表現を表示・所有者検査・保存形式へ接続していない。3入力の出力確認を機能受け入れ済みと扱わない。stage49の初回build失敗、stage44と47の初回試験失敗も保存した。stage46の試験は存在しないglobのため開始できず、試験結果は存在しない。

当初のimmutable PVという内部方針はD154で変更した。共有するバッファの内容は維持し、参照数が1で同じ長さの更新だけをZ80が直接書き換える。言語上の別名やコピーの見え方を変更しない。

詳細は[開発記録](../../bank-b8-tenfold.md)。過去の候補の成功数を今回の成功数へ繰り越さない。
`);
console.log(JSON.stringify({saved:dest,imageSha256:hash(image),artifacts:Object.keys(artifacts).length,tests,assessment:{minimum:Math.min(...rows.map(r=>r.speedup)),maximum:Math.max(...rows.map(r=>r.speedup)),regressions:rows.filter(r=>r.speedup<1)}}));
