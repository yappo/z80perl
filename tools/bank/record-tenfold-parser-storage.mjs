// Intermediate evidence only. Preserve failed trials separately from the
// checked current image; never overwrite B7/B8 or a previous checkpoint.
import fs from 'node:fs';
import {gzipSync} from 'node:zlib';
import {createHash} from 'node:crypto';
import assert from 'node:assert/strict';
import {sourceSnapshot} from '../m7/snapshot.mjs';
const root='build/bank/b8-tenfold',dest='docs/development/results/b8-tenfold-parser-storage';
assert(!fs.existsSync(dest),'Refusing to overwrite evidence');
const hash=b=>createHash('sha256').update(b).digest('hex');
const read=p=>JSON.parse(fs.readFileSync(p));
const image=fs.readFileSync('build/bank/runtime/image.json');
assert(image.equals(fs.readFileSync(root+'/stage20-scratch-layout/image.json')));
const performance=read(root+'/stage20-scratch-layout/performance.json');
assert(performance.complete&&performance.imageSha256===hash(image));
assert.equal(performance.results.length,7);
assert(performance.results.every(r=>r.fixedPerlMatch&&r.baselineOutputMatch&&r.exitCode===0&&!r.ownership.length));
const assessment=read(root+'/stage19-inline-parser/assessment.json');
assert(assessment.complete&&assessment.imageSha256===hash(fs.readFileSync(root+'/stage19-inline-parser/image.json')));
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
 fullInitial:'/tmp/z80-perl-stage19-all-bank.log',
 standaloneCorrected:'/tmp/z80-perl-stage19-standalone-corrected.log',
 fullFinal:'/tmp/z80-perl-stage20-all-bank.log',
 web:'/tmp/z80-perl-stage20-web.log',
 scratch:'/tmp/z80-perl-stage20-focused.log',
 focused:'/tmp/z80-perl-stage19-tests.log',
 retention:'/tmp/z80-perl-stage18-tests.log',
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
 if(!entry.isDirectory()||!/^stage(1[1-9]|20)-/.test(entry.name))continue;
 const dir=root+'/'+entry.name;
 for(const f of fs.readdirSync(dir))if(f.endsWith('.json')&&!f.includes('.listing.')||f.endsWith('.asm')||f.endsWith('-before-jump.inc')||entry.name.endsWith('-source')||entry.name==='stage15-substr-source')save(dir+'/'+f,entry.name+'/'+f+'.gz');
}
for(const [name,file] of Object.entries(logFiles))save(file,'tests/'+name+'.log.gz');
for(const name of fs.readdirSync('/tmp'))if(/^z80-perl-(tenfold-(inline|singleton|parser-borrow|fixed-fields|substr-inline|compact)|compact-debug|stage(1[6-9]|20))/.test(name)&&name.endsWith('.log'))save('/tmp/'+name,'attempts/'+name+'.gz');
for(const i of [0,1])save(root+`/assessment-b7-${i}.json`,`baseline/assessment-b7-${i}.json.gz`);
const manifest={phase:'B8 additional intermediate checkpoint',abi:read('build/bank/runtime/image.json').abi,imageSha256:hash(image),source:sourceSnapshot(),tests,
 assessment:{imageSha256:assessment.imageSha256,stage:"stage19 before scratch relocation; not a repeated stage20 assessment",count:rows.length,categories,regressions:rows.filter(r=>r.speedup<1),rows},
 fixedPerformance:performance.results.map(({name,tstates,totalSpeedup})=>({name,tstates,totalSpeedup})),
 limits:['Four of seven fixed inputs meet the total T-state target; work continues for the other three','Controlled wall-time acceptance remains','Generic comparator still uses insertion sort','Final 1706 corpus, 17 capacity inputs and fresh checkout remain','No browser file-picker retry'],artifacts};
fs.writeFileSync(dest+'/manifest.json',JSON.stringify(manifest,null,2)+'\n');
fs.writeFileSync(dest+'/README.md',`# B8追加改善：解析用の値・管理表・作業領域の途中成果\n\nABI26、image \`${hash(image)}\`。stage20の固定7原本、配置修正前のstage19の追加63原本、各版の試作と失敗を保存する。各原本の総T-state、B7との比較、試験件数はmanifestを参照する。4原本が総T-stateの10倍目標を満たしたが、実時間と全原本の最終受け入れではない。\n\n最初の全回帰には、独立ROMの相対ジャンプ範囲超過による組立て失敗を含む。その修正前後で本番imageの全バイトが同じことを確認し、影響を受けた独立ROM組354件が成功した。配置修正後のstage20では全bank1,861件、分割ROM243件、CLI/Web26件が成功した。最初の失敗を成功件数へ足さない。\n\nstage16の最初の版はcarryの扱いを誤り、修正版はSV管理表を縮めるたびの再確保で既存の実行上限に達した。stage17の回収失敗を経て、stage18ではSV用だけ末端索引を再利用し、他の種類に小さい表を適用した。stage19は構文解析の固定範囲も直接操作する。その後、CPUスタックの予約範囲と重なっていたsubstr作業領域を空き領域へ移したstage20で、全bank回帰と固定7原本を再確認した。63原本の測定は配置修正前のstage19の結果であり、stage20で再実行したとは扱わない。詳細は[開発記録](../../bank-b8-tenfold.md)とD142〜D147。\n`);
console.log(JSON.stringify({saved:dest,imageSha256:hash(image),artifacts:Object.keys(artifacts).length,tests}));
