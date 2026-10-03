// Preserve this intermediate B8 checkpoint and failed candidates without
// replacing B7/B8 acceptance evidence. This script is not final acceptance.
import fs from 'node:fs';
import {gzipSync} from 'node:zlib';
import {createHash} from 'node:crypto';
import assert from 'node:assert/strict';
import {sourceSnapshot} from '../m7/snapshot.mjs';
const root='build/bank/b8-tenfold',dest='docs/development/results/b8-tenfold-sort-host';
assert(!fs.existsSync(dest),'Refusing to overwrite evidence');
const hash=b=>createHash('sha256').update(b).digest('hex');
const read=p=>JSON.parse(fs.readFileSync(p));
const current=fs.readFileSync('build/bank/runtime/image.json');
assert(current.equals(fs.readFileSync(root+'/stage8-vector-init/image.json')));
const baseline=[0,1].map(i=>read(root+`/assessment-b7-${i}.json`));
assert(baseline.every(r=>r.complete));assert.equal(baseline.reduce((n,r)=>n+r.results.length,0),63);
const assessment=read(root+'/stage8-vector-init/assessment-comparison.json');
assert.equal(assessment.count,63);assert.equal(assessment.outputMismatch.length,0);assert.equal(assessment.referenceClassificationChanged.length,0);
const performance=[read(root+'/stage8-vector-init/performance.json'),read(root+'/stage8-vector-init/performance-large.json')];
assert(performance.every(p=>p.complete&&p.imageSha256===hash(current)));
const rows=performance.flatMap(p=>p.results);assert.equal(new Set(rows.map(r=>r.name)).size,7);
assert(rows.every(r=>r.fixedPerlMatch&&r.baselineOutputMatch&&!r.exitCode&&!r.ownership.length));
const logGroups={
 full:['/tmp/z80-perl-tenfold-checkpoint-bank.log',1845,1844,1],
 correctedLoops:['/tmp/z80-perl-tenfold-checkpoint-loop-corrected.log',32,32,0],
 linked:['/tmp/z80-perl-tenfold-checkpoint-linked.log',241,241,0],
 web:['/tmp/z80-perl-tenfold-checkpoint-web.log',26,26,0],
 earlierFull:['/tmp/z80-perl-tenfold-sort-draft-all.log',1805,1805,0],
};
for(const [p,n,pass,fail] of Object.values(logGroups)){
 const s=fs.readFileSync(p,'utf8');for(const [key,value] of [['tests',n],['pass',pass],['fail',fail]])assert(s.includes(`ℹ ${key} ${value}\n`),p+' '+key);
}
fs.mkdirSync(dest,{recursive:true});const artifacts={};
function save(from,name){const bytes=Buffer.from(fs.readFileSync(from,'utf8').replaceAll(process.cwd(),'<repository>'));
 const compressed=gzipSync(bytes);fs.mkdirSync(dest+'/'+name.substring(0,name.lastIndexOf('/')),{recursive:true});fs.writeFileSync(dest+'/'+name,compressed);artifacts[name]={sourceSha256:hash(bytes),gzipSha256:hash(compressed)};}
for(const name of ['stage4-sort','stage5-record-cache-v2','stage5-record-cache-v3','stage5-record-cache-v4','stage6-integer-draft','stage7-integer-temporary','stage8-vector-init','stage9-cache','stage10-radix']){
 for(const file of ['image.json','source.json','performance.json','performance-large.json','assessment.json','assessment-comparison.json'])if(fs.existsSync(`${root}/${name}/${file}`))save(`${root}/${name}/${file}`,`${name}/${file}.gz`);
}
for(const i of [0,1])save(`${root}/assessment-b7-${i}.json`,`baseline/assessment-b7-${i}.json.gz`);
for(const [name,[file]] of Object.entries(logGroups))save(file,`tests/${name}.log.gz`);
for(const name of ['sort-test','sort-short','sort-corrected','sort-failure','sort-regression','sort-map-grep-corrected','record-cache-test','record-cache-test-corrected','record-cache-focused','draft-tests','temp-tests','temp-tests-corrected','vector-tests','host-sampling','cache-read-tests','radix-build','radix-directory','radix-measure-initial']){
 const file=`/tmp/z80-perl-tenfold-${name}.log`;if(fs.existsSync(file))save(file,`attempts/${name}.log.gz`);
}
for(const candidate of ['stage9-cache-source','stage10-radix-source'])for(const name of fs.readdirSync(root+'/'+candidate))save(`${root}/${candidate}/${name}`,`${candidate}/${name}.gz`);
const manifest={phase:'B8 additional intermediate checkpoint',abi:read('build/bank/runtime/image.json').abi,imageSha256:hash(current),source:sourceSnapshot(),
 tests:Object.fromEntries(Object.entries(logGroups).map(([name,[file,total,pass,fail]])=>[name,{total,pass,fail}])),
 testCorrection:'Full run had one stale allocation-budget expectation. Implementation unchanged; corrected loop group passed 32 tests. Not reported as a second full run.',
 assessment:{count:assessment.count,regressions:assessment.regressions,categories:assessment.categories},
 fixedPerformance:rows.map(({name,tstates,totalSpeedup})=>({name,tstates,totalSpeedup})),
 limits:['All-seven tenfold target remains active','No controlled wall-time acceptance','Generic comparison blocks still use insertion sort','Full 1706 corpus, capacity and fresh-checkout acceptance remain','Stage9 cache is an isolated candidate','Stage10 radix16 is rejected for regressions; its four directory test failures include layout and allocation assumptions','No browser file-picker retry'],artifacts};
fs.writeFileSync(dest+'/manifest.json',JSON.stringify(manifest,null,2)+'\n');
fs.writeFileSync(dest+'/README.md',`# B8追加改善：sort・整数結果・ホスト接続の途中成果\n\nABI25、image \`${hash(current)}\`。通常実装はstage8-vector-initに対応する。全回帰は1,845件中1,844件成功で、残る1件は整数一時値の再利用後に古くなったID残数の期待値だった。実装を変更せず期待値を修正し、関連32件、分割ROM241件、CLI/Web26件が成功した。再度の全回帰とは数えない。\n\n63原本はB7と出力・終了状態が全件一致し、T-stateの悪化は0件。固定Perlとの差1件は16ビットlengthによる既知差で、B7から分類は変わらない。全7入力の総T-stateと未完了条件はmanifestを参照する。\n\n各候補のimageと測定は別々に保存した。stage4-sortはmap/grepのcarry不具合を含む。stage9-cacheは検索命令列の候補で、標準実装へ未反映。stage10-radixは小さく分割した管理表の試作で、4入力中3入力が前の候補より遅くなったため採用しない。試作品のソースと失敗も保存する。\n\n実時間10倍・全1,706原本・最終再構築の受け入れではない。詳細は[開発記録](../../bank-b8-tenfold.md)。\n`);
console.log(JSON.stringify({saved:dest,imageSha256:hash(current),artifacts:Object.keys(artifacts).length}));
