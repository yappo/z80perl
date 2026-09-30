import fs from 'node:fs';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {gzipSync} from 'node:zlib';
import {execFileSync} from 'node:child_process';

// Preserve evidence only after the complete source set and phase checks pass.
// Each older run keeps its own image hash; it is not relabelled as current.
const destination=process.argv[2]??'docs/development/results/bank-b4';
if(fs.existsSync(destination))throw Error('Refusing to overwrite evidence');
const read=p=>JSON.parse(fs.readFileSync(p,'utf8'));
const hash=b=>createHash('sha256').update(b).digest('hex');
const currentPath='build/bank/runtime/image.json',image=read(currentPath),currentHash=hash(fs.readFileSync(currentPath));
const oldPath='build/bank/b4-before-lookup/image.json';
const lookupPath='build/bank/lookup-runtime/image.json';
const oldHash=hash(fs.readFileSync(oldPath)),lookupHash=hash(fs.readFileSync(lookupPath));
const diagnosticPath='build/bank/corrected-runtime/image.json';
const diagnosticHash=hash(fs.readFileSync(diagnosticPath));
const pages=image.pages.map(p=>({id:p.id,sha256:hash(Uint8Array.from(p.bytes))}));
const rebuilt=read('build/bank/rebuild-visibility.json');
if(rebuilt.imageSha256!==currentHash||JSON.stringify(rebuilt.pages)!==JSON.stringify(pages))throw Error('Stale rebuilt image/page evidence');
const prefixPaths=Array.from({length:8},(_,i)=>`build/bank/acceptance-corpus-${i}-of-8.json`);
const balancedPaths=Array.from({length:8},(_,i)=>`build/bank/acceptance-balanced-${i}-of-8.json`);
const corpusPaths=[...prefixPaths,...balancedPaths],seenSources=new Set();
const exclusions=prefixPaths.map(p=>({path:p,sha256:hash(fs.readFileSync(p))}));
for(const p of corpusPaths){
 const report=read(p);
 const finalGroup=balancedPaths.includes(p);
 if(report.imageSha256!==currentHash||report.count!==report.results.length||
    !Number.isInteger(report.expectedCount)||report.count>report.expectedCount||
    (!report.interrupted&&report.count!==report.expectedCount))throw Error('Invalid or stale corpus report: '+p);
 if(finalGroup&&(report.interrupted||report.schedule!=='balanced'||
    JSON.stringify(report.exclusionReports)!==JSON.stringify(exclusions)||
    JSON.stringify(report.assignment.map(r=>r.sha256))!==JSON.stringify(report.results.map(r=>r.sha256))))throw Error('Incomplete redistribution: '+p);
 for(const row of report.results){
  if(hash(row.source)!==row.sha256)throw Error('Changed comparison source: '+row.name);
  if(seenSources.has(row.sha256))throw Error('Duplicate accepted source: '+row.name);
  seenSources.add(row.sha256);
 }
}
execFileSync(process.execPath,['tools/bank/report-corpus.mjs',...corpusPaths],{
 env:{...process.env,BANK_REQUIRE_COMPLETE:'1',BANK_REQUIRE_IMAGE:currentHash,BANK_REPORT:'build/bank/corpus-summary.json'},stdio:'inherit'});
const summary=read('build/bank/corpus-summary.json');
if(summary.count!==1706||summary.migrationUnresolved!==0)throw Error('Incomplete B4 language migration');
const capacityPath='build/bank/capacity-visibility.json',capacity=read(capacityPath);
if(capacity.count!==17||capacity.results.length!==17||capacity.failures||capacity.imageSha256!==currentHash||
 capacity.results.some(r=>!r.passed||r.ownership.length||hash(r.source)!==r.sha256))throw Error('Incomplete capacity comparison');
const history='docs/development/results/review-corrections-2026-09-29',historical=new Map();
for(const file of fs.readdirSync(history).filter(n=>n.endsWith('-observations.json')).sort()){
 for(const row of read(history+'/'+file))if(typeof row.source==='string'&&row.code!==undefined&&!historical.has(row.source))historical.set(row.source,row);
}
const oldLimits=new Set([26,36,38,41,42,43,47,52]);
const capacityHashes=[...historical.values()].filter(r=>oldLimits.has(r.code)).map(r=>hash(r.source)).sort();
if(JSON.stringify(capacityHashes)!==JSON.stringify(capacity.results.map(r=>r.sha256).sort()))throw Error('Capacity source coverage changed');
const performancePaths=['build/bank/runtime-cost-visibility-short.json','build/bank/runtime-cost-visibility-sort.json'];
const measurements=performancePaths.flatMap(p=>{
 const report=read(p);if(report.imageSha256!==currentHash)throw Error('Stale performance report: '+p);
 return report.results;
});
const representative=['expression','sort-64','constants-200','string-update','closure-repeat'].sort();
if(JSON.stringify(measurements.map(r=>r.name).sort())!==JSON.stringify(representative))throw Error('Missing representative measurements');
for(const r of measurements)if(r.exitCode!==0||r.fault||r.termination!=='normal'||r.stdout!==r.baseline.stdout||
 r.stderr!==r.baseline.stderr||r.baseline.exitCode!==0||hash(r.source)!==r.sourceSha256)throw Error('Invalid performance observation: '+r.name);

const logSpecs=[
 ['all-before-lookup','/tmp/bank-b4-abi23-all.log',1537,oldHash],
 ['all-after-lookup','/tmp/bank-b4-lookup-all.log',1543,lookupHash],
 ['linked-components','/tmp/bank-b4-final-linked.log',233,diagnosticHash],
 ['diagnostic-location','/tmp/bank-b4-diagnostic-location-after.log',8,diagnosticHash],
 ['boot-after-diagnostic-fix','/tmp/bank-b4-final-boot.log',19,diagnosticHash],
 ['visibility-and-diagnostics','/tmp/bank-b4-visibility-final.log',46,currentHash],
 ['definition-regression','/tmp/bank-b4-definition-regression.log',185,currentHash],
 ['op-boundary-ownership','/tmp/bank-b4-ownership-visibility.log',15,currentHash],
 ['comparison','/tmp/bank-b4-comparison-final.log',4,null],
 ['corpus-schedule','/tmp/bank-b4-schedule.log',3,null],
];
const logs=logSpecs.map(([name,p,requiredCount,imageSha256])=>{
 const text=fs.readFileSync(p,'utf8').replaceAll(process.cwd(),'<repository>');
 // Node 25's spec reporter and TAP use different summary prefixes. Keep
 // the original logs; require one unambiguous complete summary in either.
 const statistic=key=>{const matches=[...text.matchAll(new RegExp('^(?:# |ℹ )'+key+' (\\d+)$','gm'))];return matches.length===1?Number(matches[0][1]):NaN;};
 const count=statistic('tests');
 if(!count||(requiredCount!==null&&count!==requiredCount)||statistic('pass')!==count||
    ['fail','cancelled','skipped','todo'].some(key=>statistic(key)!==0))throw Error('Missing complete successful test log: '+p);
 return {name,count,imageSha256,text};
});
const failedLogs=[
 ['diagnostic-location-before','/tmp/bank-b4-diagnostic-location-before.log'],
 ['prototype-before','/tmp/bank-b4-prototype-before.log'],
 ['definition-first-fix','/tmp/bank-b4-definition-focused.log'],
 ['lexical-before','/tmp/bank-b4-lexical-before.log'],
 ['visibility-before-boolean-fix','/tmp/bank-b4-visibility-focused.log'],
].map(([name,p])=>({name,text:fs.readFileSync(p,'utf8').replaceAll(process.cwd(),'<repository>')}));
const evidencePaths=[...corpusPaths,'build/bank/corpus-summary.json',capacityPath,...performancePaths,
 'build/bank/runtime-cost-expression.json','build/bank/runtime-cost-string.json','build/bank/runtime-cost-closure.json',
 'build/bank/runtime-cost-sort64.json','build/bank/runtime-cost-final-short.json','build/bank/runtime-cost-final-sort.json',
 'build/bank/capacity-comparison.json',...['10','100','1000'].map(n=>`build/bank/runtime-cost-args${n}.json`),
 'build/bank/compiler-cost-200-before-sweep.json','build/bank/compiler-cost-200-after-sweep.json',
 'build/bank/observation-equivalence.json','build/bank/observation-equivalence-final.json',
 'build/bank/rebuild-b4.json','build/bank/rebuild-visibility.json','build/bank/rom-assembly-check.json',
 ...Array.from({length:8},(_,i)=>`build/bank/final-corpus-${i}-of-8.json`),
 ...Array.from({length:3},(_,i)=>`build/bank/retry-early-${i}.json`),
 ...Array.from({length:3},(_,i)=>`build/bank/initial-corpus-${i}.json`)];
const evidence=evidencePaths.map(p=>({name:path.basename(p)+'.gz',source:p,value:read(p)}));
// Preserve the actual generated sections of earlier images. Do not collect
// arbitrary *.asm files: the build directory can contain obsolete B2 sections.
const assemblyArchives=[
 ['rom-assembly-current','build/bank/runtime',currentHash],
 ['rom-assembly-after-lookup','build/bank/lookup-runtime',lookupHash],
 ['rom-assembly-after-diagnostic-fix','build/bank/corrected-runtime',diagnosticHash],
].map(([name,directory,imageSha256])=>{
 const snapshot=read(directory+'/image.json');
 if(hash(fs.readFileSync(directory+'/image.json'))!==imageSha256)throw Error('Stale assembly archive image');
 const names=['resident.asm',...snapshot.kernel.sections.map((_,i)=>`kernel-${i}.asm`)];
 const files=Object.fromEntries(names.map(n=>[n,fs.readFileSync(directory+'/'+n,'utf8')]));
 const checked=read('build/bank/rom-assembly-check.json').results.find(r=>r.imageSha256===imageSha256);
 if(!checked||checked.sections.length!==names.length||checked.sections.some(s=>!files[s.file]||
    hash(files[s.file])!==s.sourceSha256||s.comparedBytes<1))throw Error('Missing generated assembly comparison: '+directory);
 return {name:name+'.json.gz',value:{imageSha256,files}};
});
for(const e of evidence)for(const row of e.value.results??[]){
 if(typeof row.reference?.error==='string')row.reference.error=row.reference.error.replaceAll(process.cwd(),'<repository>');
}
const walk=dir=>fs.readdirSync(dir,{withFileTypes:true}).flatMap(e=>e.isDirectory()?walk(dir+'/'+e.name):[dir+'/'+e.name]);
const sources=[...['runtime/bank','tools/bank','tools/shared','tests/bank','tests/bank-b3','tests/bank-b4','tests/bank-runtime','tests/bank-compiler'].flatMap(walk),
 'grammar/perly-m20.y','tools/m20/generate_tables.py','package.json','package-lock.json','reference-perl.json'];
const manifest={phase:'B4',abi:image.abi,currentImageSha256:currentHash,
 earlierImages:{beforeLookup:oldHash,afterLookupBeforeDiagnosticFix:lookupHash,beforeVisibilityFix:diagnosticHash},
 gitHead:execFileSync('git',['rev-parse','HEAD'],{encoding:'utf8'}).trim(),
 dependencyCommit:execFileSync('git',['-C','z80emuweb','rev-parse','HEAD'],{encoding:'utf8'}).trim(),
 reference:read('reference-perl.json'),nodeVersion:process.version,
 sourceSha256:Object.fromEntries(sources.map(p=>[p,hash(fs.readFileSync(p))])),
 tests:logs.map(({text,...entry})=>entry),
 corpus:{count:summary.count,migrationExact:summary.migrationExact,migrationIdentity:summary.migrationIdentity,migrationCorrected:summary.migrationCorrected,
  referenceExact:summary.referenceExact,referenceIdentity:summary.referenceIdentity,referenceDifferentOrUnverified:summary.referenceDifferentOrUnverified},
 referenceOutcomes:summary.referenceOutcomes,
 capacity:{count:capacity.count,imageSha256:capacity.imageSha256,ramPages:capacity.ramPages},
 placements:image.placements,sections:image.kernel.sections,
 pages,
 artifacts:{}};
fs.mkdirSync(destination,{recursive:true});
const save=(name,bytes)=>{fs.writeFileSync(destination+'/'+name,bytes);manifest.artifacts[name]=hash(bytes);};
for(const [name,p] of [['image.json',currentPath],['image-before-lookup.json.gz',oldPath],['image-before-diagnostic-fix.json.gz',lookupPath],['image-before-visibility-fix.json.gz',diagnosticPath],
 ['image-definition-first-fix.json.gz','build/bank/definition-runtime/image.json'],
 ['image-before-boolean-fix.json.gz','build/bank/visibility-runtime/image.json']]){
 const b=fs.readFileSync(p);save(name,name.endsWith('.gz')?gzipSync(b):b);
}
for(const {name,value} of evidence)save(name,gzipSync(JSON.stringify(value,null,2)+'\n'));
for(const {name,value} of assemblyArchives)save(name,gzipSync(JSON.stringify(value,null,2)+'\n'));
for(const {name,text} of logs)save(name+'.log',text);
for(const {name,text} of failedLogs)save(name+'.log.gz',gzipSync(text));
const number=n=>n.toLocaleString('en-US');
const resultReadme=[
 '# B4の保存成果', '',
 'このディレクトリは `tools/bank/record-b4.mjs` が、全入力・イメージ・試験結果を検査して保存した。実装の経緯と制限は [B4記録](../../bank-b4.md)、形式は [B4契約](../../../memory-bank-b4.md) を参照。', '',
 `最終イメージ: \`${currentHash}\`。${pages.length}物理ROMページ。固定Perlは5.44.0。`, '',
 '## 実ソースの比較', '',
 '| 比較 | 件数 |', '|---|---:|',
 `| 移行前と出力・終了が一致（内部status番号の対応後） | ${number(summary.migrationExact)} |`,
 `| 参照表示の数値だけを同一性で比較 | ${number(summary.migrationIdentity)} |`,
 `| 旧実装の誤りを固定Perlへ合わせたD119の修正 | ${number(summary.migrationCorrected)} |`,
 `| 未解決の移行差 | ${number(summary.migrationUnresolved)} |`,
 `| 固定Perlとstdout/stderr・正常/異常の区分が一致 | ${number(summary.referenceExact)} |`,
 `| 固定Perlとの参照の同一性比較 | ${number(summary.referenceIdentity)} |`,
 `| 固定Perlとの相違・参照実行未完了 | ${number(summary.referenceDifferentOrUnverified)} |`, '',
 '移行比較ではstdout/stderr、番号対応後のZ80 status、正常/異常の終了、machine faultを照合する。固定Perlとの比較ではstdout/stderrと成功/失敗の区分を照合し、Z80内部のstatus番号をPerlプロセスの終了番号と同じとは扱わない。生の各番号は報告に残す。', '',
 '移行前との一致をPerl全体との互換性へ読み替えない。16ビット算術、暗黙の数値変換を拒否する仕様、未対応構文、診断文言、sort比較呼出し回数には既存の差がある。Perl内部エラーと参照側timeoutも一致に数えない。各原本・観測・分類は `acceptance-corpus-*.json.gz`、`acceptance-balanced-*.json.gz` と `corpus-summary.json.gz` に残る。', '',
 `旧容量制限の${capacity.count}入力は別組で固定Perlと一致し、所有者検査も成功した。実行RAMは${capacity.ramPages}ページ。部品の大容量試験とは件数を混ぜない。`, '',
 '## 同じ入力の性能', '',
 '| 入力 | ABI21 T-state | B4 T-state | 倍率 | バンク選択byte書込み | CPU stack最大 B | 動的RAMピーク B |',
 '|---|---:|---:|---:|---:|---:|---:|',
 ...measurements.map(r=>`| ${r.name} | ${number(r.baseline.tstates)} | ${number(r.tstates)} | ${(r.tstates/r.baseline.tstates).toFixed(2)} | ${number(r.bankWrites)} | ${r.cpuStack} | ${number(r.peakDynamicRamBytes)} |`), '',
 'T-stateは起動から終了までを含み、runopsだけの倍率ではない。phaseごとの値、RAM内訳、原本hash、ホスト壁時計時間は `runtime-cost-visibility-*.json.gz` にある。動的ピークに予約済み17ページは含めない。ホスト壁時計時間は並行試験と観測の費用を含む。CPUのtickを飛ばしたりホストでOPを代行したりしていない。', '',
 '## 試験と履歴', '',
 '| 試験ログ | 成功件数 | Z80イメージの先頭12桁 |', '|---|---:|---|',
 ...logs.map(r=>`| [${r.name}](${r.name}.log) | ${number(r.count)} | ${r.imageSha256?.slice(0,12)??'ホスト比較器'} |`), '',
 '表の異なるイメージを最新版の全体試験へ合算しない。修正前の失敗ログ、旧イメージ、停止時点のコーパス、上限に達した初回試験も保存した。旧イメージの停止結果は最終受け入れへ使用しない。最新版の当初8組は入力の完了境界で閉じ、未実行入力を重い順に再分配した。同じ最新版で完了した元8組と再分配8組の行を合わせ、重複なしで全1,706原本のhashを照合した。中断した組自体を完了した組とは数えない。再分配報告には除外元のファイルhashと割付を保持する。', '',
 '最終版・ID検索改善版・診断修正版の生成assemblyも `rom-assembly-*.json.gz` に保存した。各ファイルは対応するimage hashを持ち、現在のビルドディレクトリに残った旧sectionを混ぜない。解析表の実byteは対応imageに含まれる。', '',
 '同じcheckoutで別出力先へ再構築した全ページとimageは一致した。新checkout・標準CLI/Web・実ブラウザの基盤全体の受け入れは後続B5〜B7で実施する。', '',
 '圧縮JSONは通常のgzipで読める。各成果物のSHA-256、検証時のソースhash、依存commitと版は `manifest.json` にある。原本のstdout/stderrを短縮せず保存し、ローカルのリポジトリ絶対パスだけをログから取り除いた。', '',
].join('\n');
save('README.md',resultReadme);
fs.writeFileSync(destination+'/manifest.json',JSON.stringify(manifest,null,2)+'\n');
console.log(`Saved B4 evidence to ${destination}`);
