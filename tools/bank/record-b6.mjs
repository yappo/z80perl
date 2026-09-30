import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {gzipSync} from 'node:zlib';
import {execFileSync} from 'node:child_process';
const destination=process.argv[2]??'docs/development/results/bank-b6';
if(fs.existsSync(destination))throw Error('Refusing to overwrite evidence');
const hash=b=>createHash('sha256').update(b).digest('hex'),read=p=>{try{return JSON.parse(fs.readFileSync(p));}catch{throw Error('Invalid JSON evidence: '+p);}};
const imageText=fs.readFileSync('build/bank/runtime/image.json'),image=JSON.parse(imageText),imageSha256=hash(imageText),check=read('build/bank/b6-image-check.json');
if(image.abi!==24||check.imageSha256!==imageSha256||!check.b5PagesEqual||JSON.stringify(read('docs/development/results/bank-b5/image.json').pages)!==JSON.stringify(image.pages))throw Error('B6 machine bytes differ');
const output=read('build/bank/b6-cli-comparison.json'),resumed=read('build/bank/b6-cli-restored.json'),timeout=read('build/bank/b6-cli-timeout.json');
for(const r of [output,resumed,timeout])if(r.build.imageSha256!==imageSha256)throw Error('Stale CLI evidence');
if(output.stdout!=='5'||output.stderr!=='ok\n'||output.status!=='normal'||resumed.stdout!=='saved'||resumed.status!=='normal'||timeout.status!=='timeout'||timeout.exitCode!==0)throw Error('Unexpected CLI result');
const logs=[['acceptance','/tmp/bank-b6-acceptance.log',23],['related','/tmp/bank-b6-related.log',74]].map(([name,path,count])=>{
 const text=fs.readFileSync(path,'utf8').replaceAll(process.cwd(),'<repository>');
 const stat=k=>{const rows=[...text.matchAll(new RegExp('^(?:#|ℹ) '+k+' (\\d+)$','gm'))];return rows.length===1?Number(rows[0][1]):NaN;};
 if(stat('tests')!==count||stat('pass')!==count||['fail','cancelled','skipped','todo'].some(k=>stat(k)!==0))throw Error('Incomplete test log: '+path);
 return {name,text,count};
});
const snapshot=read('build/bank/b6-browser-snapshot.json');if(snapshot.format!=='z80perl-machine-snapshot'||hash(snapshot.data)!==snapshot.sha256||JSON.parse(snapshot.data).imageSha256!==imageSha256)throw Error('Invalid browser-visible snapshot evidence');
const walk=d=>fs.readdirSync(d,{withFileTypes:true}).flatMap(e=>e.isDirectory()?walk(d+'/'+e.name):[d+'/'+e.name]);
const sources=[...['runtime/bank','tools/bank','tools/shared','tools/web','web','tests/bank-b6'].flatMap(walk),'package.json','package-lock.json','reference-perl.json'];
const manifest={phase:'B6',abi:24,imageSha256,gitHead:execFileSync('git',['rev-parse','HEAD'],{encoding:'utf8'}).trim(),dependencyCommit:execFileSync('git',['-C','z80emuweb','rev-parse','HEAD'],{encoding:'utf8'}).trim(),node:process.version,
 tests:logs.map(({text,...l})=>l),pages:check.pages,sourceSha256:Object.fromEntries(sources.map(p=>[p,hash(fs.readFileSync(p))])),artifacts:{}};
fs.mkdirSync(destination,{recursive:true});
function save(name,bytes){fs.writeFileSync(destination+'/'+name,bytes);manifest.artifacts[name]=hash(bytes);}
save('image.json',imageText);save('image-check.json',fs.readFileSync('build/bank/b6-image-check.json'));
for(const log of logs)save(log.name+'.log',log.text);
for(const name of ['b6-cli-comparison','b6-cli-restored','b6-cli-timeout','b6-browser-snapshot'])save(name+'.json.gz',gzipSync(fs.readFileSync('build/bank/'+name+'.json')));
save('fixture-failure.log.gz',gzipSync(fs.readFileSync('/tmp/bank-b6-final2-tests.log','utf8').replaceAll(process.cwd(),'<repository>')));
save('browser-check.md',fs.readFileSync('build/bank/b6-browser-check.md'));
save('web-multiple.png',fs.readFileSync('build/bank/b6-web-multiple-final.png'));
save('README.md',`# B6の保存成果

ABI24、image SHA-256: \`${imageSha256}\`。B5からZ80機械語の全33ページは同一。各ROM組のシンボル情報を追加したためimage全体のhashは変わった。

追加23件、関連74件が成功。CLIとWeb用の共通sessionで出力・主要状態が一致し、JSON保存からの続行も全機械状態が一致した。Nodeの独立環境で実際のWorker bundleを動かした2件は23件に含む。これはブラウザのファイル読込みを代行した試験ではない。

実ブラウザでは解析停止、命令境界、保存JSONの表示、複数入力と古い単位のOP、正常/異常/timeout、電源resetを確認した。保存JSONは表示されたtextareaから記録した。download完了通知は得られず、ファイル選択による復帰は権限拒否で中止した。この操作を成功扱いしない。詳細はbrowser-check.mdと[B6記録](../../bank-b6.md)。

fixture-failure.log.gzは4 KiB超を意図した入力が4,096 Bだった時点の失敗原本。入力長を正確に4,097 Bへ直して再実行した。成功ログや過去B4/B5の成果で失敗を消していない。

機械形式と操作は[B6契約](../../../memory-bank-b6.md)、全体受け入れは後続B7。\n`);
fs.writeFileSync(destination+'/manifest.json',JSON.stringify(manifest,null,2)+'\n');console.log('Saved '+destination);
