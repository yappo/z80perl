import fs from 'node:fs';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {gzipSync} from 'node:zlib';
import {execFileSync,spawnSync} from 'node:child_process';
const destination=process.argv[2]??'docs/development/results/bank-b5';
if(fs.existsSync(destination))throw Error('Refusing to overwrite evidence');
const hash=b=>createHash('sha256').update(b).digest('hex'),read=p=>JSON.parse(fs.readFileSync(p));
const imagePath='build/bank/runtime/image.json',imageBytes=fs.readFileSync(imagePath),image=JSON.parse(imageBytes),imageHash=hash(imageBytes);
if(image.abi!==24)throw Error('Expected B5 ABI24');
const long=read('build/bank/b5-long-inputs.json'),units=read('build/bank/b5-large-units.json'),cpan=read('build/bank/b5-cpan-original.json'),rebuild=read('build/bank/rebuild-b5.json'),cost=read('build/bank/runtime-cost-b5-expression.json');
for(const report of [long,units,cpan,rebuild,cost])if(report.imageSha256!==imageHash)throw Error('Stale B5 report');
if(long.count!==12||long.results.length!==12||long.expectedCount!==12)throw Error('Incomplete long-input checks');
for(const r of long.results){
 if(hash(r.source)!==r.sourceSha256||Buffer.byteLength(r.source)!==r.sourceBytes||r.finalFreePages!==239||
    (r.status===0)!==(r.reference.status===0)||hash(r.reference.stdout)!==r.stdoutSha256||Buffer.byteLength(r.reference.stdout)!==r.stdoutBytes)throw Error('Invalid source result: '+r.name);
}
for(const size of [4097,6801,8193,65537])if(!long.results.some(r=>r.name===`source-${size}.pl`&&r.sourceBytes===size&&r.status===0))throw Error('Missing source size '+size);
if(!long.results.some(r=>r.name==='pv-65537.pl'&&r.stdoutBytes===65537&&r.status===0))throw Error('Missing large PV');
if(units.sourceBytes!==66009||units.sources.length!==3||units.liveUnits.length!==3||units.finalFreePages!==239||units.stdout!=='12:13:2'||units.retainedOldOps<1)throw Error('Incomplete shared units');
for(const r of units.sources)if(hash(r.source)!==r.sha256||Buffer.byteLength(r.source)!==r.bytes)throw Error('Changed unit source');
// Each unit has its own lexical scope. Retain every original source byte,
// including the padding comments; only add braces and a trailing newline.
const referenceSource=units.sources.map(r=>'{'+r.source+'\n}').join('\n');
const reference=spawnSync('build/m0/reference/perl-5.44.0/perl',['-Ibuild/m0/reference/perl-5.44.0/lib','-e',referenceSource],{encoding:'utf8',env:{...process.env,LC_ALL:'C'}});
if(reference.error||reference.status!==0||reference.stdout!==units.stdout||reference.stderr!=='')throw Error('Original multi-unit Perl comparison failed');
if(cpan.bytes!==6801||hash(cpan.source)!==cpan.sha256||cpan.sha256!=='75483b63aa55ff6ee416106b7a9c5147c636e07b0d2b846fd7eec11d862342c1'||cpan.status!==32||cpan.line!==1||cpan.position!==8||cpan.inputPosition!==cpan.inputBytes)throw Error('Changed or incomplete CPAN observation');
const pages=image.pages.map(p=>({id:p.id,sha256:hash(Uint8Array.from(p.bytes))}));
if(JSON.stringify(rebuild.pages)!==JSON.stringify(pages))throw Error('Different rebuilt pages');
if(cost.results.length!==1||cost.results[0].name!=='expression'||cost.results[0].exitCode!==0||cost.results[0].fault)throw Error('Invalid cost measurement');
const logSpecs=[['contexts','/tmp/bank-b5-context-final.log',28],['input-failure','/tmp/bank-b5-input-final.log',9],['long-inputs','/tmp/bank-b5-long-first.log',13],['folding-global','/tmp/bank-b5-folding-global.log',1],['related-regression','/tmp/bank-b5-regression.log',210]];
const logs=logSpecs.map(([name,p,count])=>{
 const text=fs.readFileSync(p,'utf8').replaceAll(process.cwd(),'<repository>');
 const stat=k=>{const matches=[...text.matchAll(new RegExp('^# '+k+' (\\d+)$','gm'))];return matches.length===1?Number(matches[0][1]):NaN;};
 if(stat('tests')!==count||stat('pass')!==count||['fail','cancelled','skipped','todo'].some(k=>stat(k)!==0))throw Error('Incomplete log: '+p);
 return {name,text,count};
});
const walk=d=>fs.readdirSync(d,{withFileTypes:true}).flatMap(e=>e.isDirectory()?walk(d+'/'+e.name):[d+'/'+e.name]);
const sources=[...['runtime/bank','tools/bank','tools/shared','tests/bank-b5','tests/bank','tests/bank-b4','tests/bank-runtime','tests/bank-compiler'].flatMap(walk),'package.json','package-lock.json','reference-perl.json'];
const manifest={phase:'B5',abi:image.abi,imageSha256:imageHash,gitHead:execFileSync('git',['rev-parse','HEAD'],{encoding:'utf8'}).trim(),dependencyCommit:execFileSync('git',['-C','z80emuweb','rev-parse','HEAD'],{encoding:'utf8'}).trim(),reference:read('reference-perl.json'),nodeVersion:process.version,tests:logs.map(({text,...r})=>r),pages,sourceSha256:Object.fromEntries(sources.map(p=>[p,hash(fs.readFileSync(p))])),artifacts:{}};
fs.mkdirSync(destination,{recursive:true});const save=(name,b)=>{fs.writeFileSync(destination+'/'+name,b);manifest.artifacts[name]=hash(b);};
save('image.json',imageBytes);
save('units-reference.json',JSON.stringify({sourceSha256:hash(referenceSource),sourceBytes:Buffer.byteLength(referenceSource),unitSourceSha256:units.sources.map(r=>r.sha256),status:reference.status,stdout:reference.stdout,stderr:reference.stderr},null,2)+'\n');
for(const name of ['b5-long-inputs','b5-large-units','b5-cpan-original','rebuild-b5','runtime-cost-b5-expression'])save(name+'.json.gz',gzipSync(fs.readFileSync('build/bank/'+name+'.json')));
for(const l of logs)save(l.name+'.log',l.text);
const assembly=Object.fromEntries(['resident.asm',...image.kernel.sections.map((_,i)=>`kernel-${i}.asm`)].map(p=>[p,fs.readFileSync('build/bank/runtime/'+p,'utf8')]));
save('rom-assembly.json.gz',gzipSync(JSON.stringify({imageSha256:imageHash,files:assembly},null,2)+'\n'));
const readme=`# B5の保存成果

ABI24、イメージSHA-256: \`${imageHash}\`。33物理ROMページ。実行契約は[B5](../../../memory-bank-b5.md)、経緯は[実施記録](../../bank-b5.md)。

追加51試験（context 28、入力/失敗9、長い入力13、定数評価のglobal分離1）と関連回帰210試験が成功した。各ログと原本hash、版をmanifestへ保存した。旧段階の試験件数は合算しない。

- 対応済み構文とコメントを含む4,097 / 6,801 / 8,193 / 65,537 Bの原本を受信・解析・実行した。
- 65,537 BのPVを全byte出力して固定Perlと比較した。入力は65,556 B。65,537行目のOP位置とページ境界のtoken/名前/引用/CRLFも確認した。
- 合計66,009 Bの3単位で、過去のOP・closure・入れ子の値を保持した。ソースを解放しても名前と動作は残り、終了時は予約17ページ以外の239ページを全回収した。
- 未完了の外側compilerページとparser stackを、内側の成功・解析失敗・実行失敗の前後でbyte比較した。退避frame 3段/300段ともCPU stackは98 B。これは300個の完成モジュールを試験したという意味ではない。
- 原本C::A::L 0.08は6,801 Bを受信し、1行目のpackageに対してstatus32、位置8で停止した。pragma等を除去していない。

大きい入力のT-stateはZ80 driverの初期化・入力・解析・実行・全回収を含む。通常bootと同じ開始/終了条件の測定ではない。原本・終了・固定Perl出力・最終回収・区間値は圧縮JSONにある。長い入力組では途中のRAMピークを測っていない。

通常bootの短い二変数加算は${cost.results[0].tstates.toLocaleString('en-US')} T-state、最大CPU stack${cost.results[0].cpuStack} B、動的ピーク${cost.results[0].peakDynamicRamBytes.toLocaleString('en-US')} B。B4の同原本は11,198,480 T-state。異なるsourceやdriverの測定値を倍率へ混ぜない。

同じcheckoutの別出力先で全image/page byteが一致した。標準CLI/Webと新checkout/実ブラウザの全体受け入れは後続B6/B7。package/require/use等を実装した成果ではない。
`;
save('README.md',readme);fs.writeFileSync(destination+'/manifest.json',JSON.stringify(manifest,null,2)+'\n');console.log('Saved '+destination);
