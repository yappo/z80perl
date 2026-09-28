// A fresh local clone, with exact source overlay until M21 itself is committed.
// No existing node_modules, compiled Perl, tables or machine code are copied.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {spawnSync} from 'node:child_process';
import {sourceSnapshot,hash,git} from '../m7/snapshot.mjs';
import {snapshot as currentSnapshot} from './snapshot.mjs';
import {evidenceDestination,publishEvidence} from '../shared/evidence.mjs';
const destination=evidenceDestination(process.argv.slice(2),'reproduction');
const root=process.cwd(),snapshot=currentSnapshot();
const summary=JSON.parse(fs.readFileSync('build/m21/summary.json'));
assert.equal(snapshot.fingerprint,summary.source.fingerprint,'Run record:m21 after changing executable inputs');
assert.equal(git('-C','z80emuweb','status','--porcelain'),'','Dependency checkout must be clean');
const scratch=fs.mkdtempSync(path.join(os.tmpdir(),'z80-perl-m21-')),checkout=path.join(scratch,'checkout');
const logs='build/m21/reproduction-logs';fs.mkdirSync(logs,{recursive:true});
const steps=[];
function run(label,command,args,cwd=root){
 console.log('Reproduction: '+label);
 const file=logs+'/'+String(steps.length+1).padStart(2,'0')+'-'+label+'.log',fd=fs.openSync(file,'w');
 const start=Date.now();
 const result=spawnSync(command,args,{cwd,env:{...process.env,NO_COLOR:'1'},stdio:['ignore',fd,fd]});
 fs.closeSync(fd);
 let output=fs.readFileSync(file,'utf8');
 output=output.split(checkout).join('<fresh-checkout>').split(root).join('<original-checkout>').split(scratch).join('<temporary-directory>');
 fs.writeFileSync(file,output);
 steps.push({label,exitCode:result.status,signal:result.signal,wallSeconds:(Date.now()-start)/1000});
 if(result.error||result.status!==0)throw Error(`${label} failed; see ${file}: ${result.error?.message??result.status}`);
}
let report;
try{
 run('clone','git',['clone','--local','--no-hardlinks','--no-checkout',root,checkout]);
 run('checkout','git',['checkout','--detach',snapshot.baseCommit],checkout);
 run('submodule-clone','git',['clone','--local','--no-hardlinks',path.join(root,'z80emuweb'),path.join(checkout,'z80emuweb')]);
 run('submodule-checkout','git',['checkout','--detach',snapshot.submodule],path.join(checkout,'z80emuweb'));
 assert.equal(fs.existsSync(path.join(checkout,'node_modules')),false);
 assert.equal(fs.existsSync(path.join(checkout,'build')),false);
 for(const [file,digest] of Object.entries(snapshot.files)){
  assert.equal(hash(file),digest,'Source changed during reproduction: '+file);
  const dest=path.join(checkout,file);fs.mkdirSync(path.dirname(dest),{recursive:true});fs.copyFileSync(file,dest);
 }
 const lock=JSON.parse(fs.readFileSync('reference-perl.json'));
 const module='build/m21/reference/Class/Accessor/Lite.pm';
 const pin=JSON.parse(fs.readFileSync('docs/development/planning/post-m12/cpan-candidates.json')).modules[0];
 assert.equal(hash(module),pin.sourceSha256);
 const freshModule=path.join(checkout,module);fs.mkdirSync(path.dirname(freshModule),{recursive:true});fs.copyFileSync(module,freshModule);
 const archive=`build/m0/reference/perl-${lock.version}.tar.gz`;
 assert.equal(hash(archive),lock.archive_sha256,'Official Perl archive checksum');
 const freshArchive=path.join(checkout,archive);fs.mkdirSync(path.dirname(freshArchive),{recursive:true});fs.copyFileSync(archive,freshArchive);
 run('npm-ci','npm',['ci','--offline','--no-audit','--no-fund'],checkout);
 run('build-reference','python3',['tools/m0/build_reference.py','--archive',archive],checkout);
 run('acceptance',process.execPath,['tools/m21/record.mjs'],checkout);
 const freshSummary=JSON.parse(fs.readFileSync(path.join(checkout,'build/m21/summary.json')));
 assert.equal(freshSummary.source.fingerprint,snapshot.fingerprint);
 assert.deepEqual(freshSummary.suites,summary.suites);
 const files=['review-corrections-observations.json','substr-alias-observations.json','constant-folding-observations.json','list-operators-observations.json','string-builtins-observations.json','references-observations.json','hashes-observations.json','arguments-observations.json','loops-observations.json','arrays-observations.json','parser-readers.inc','parser-actions.inc','general-expressions-observations.json','closures-observations.json','subroutines-observations.json','strings-observations.json','ownership-observations.json','reference-probes.json','resources-observations.json','session-observations.json','expressions-observations.json','diagnostics-observations.json','interpreter.bin','interpreter.lst','interpreter.sym','parser-report.json','parser-tables.bin','parser-tables.inc','parser.output','acceptance.json','memory-map.json','demo-result.json'];
 const deterministic=files.map(file=>'m20/'+file).concat(['m21/integration.json','m21/cpan-audit.json']);
 const artifacts=Object.fromEntries(deterministic.map(file=>{
  const original=hash('build/'+file),fresh=hash(path.join(checkout,'build',file));
  assert.equal(fresh,original,'Reproduction mismatch: '+file);return [file,{sha256:original,identical:true}];
 }));
 report={passed:true,method:'Fresh local Git clone plus exact source overlay; dependencies installed offline from npm cache; Perl rebuilt from SHA-256 verified archive; pinned module original copied and reverified.',
  source:snapshot,versions:freshSummary.versions,totalTests:freshSummary.total,passedTests:freshSummary.passed,steps,artifacts,
  reused:['local Git objects transferred without hardlinks','npm download cache','verified original Perl source archive','SHA-256 verified Class::Accessor::Lite 0.08 original'],
  rebuilt:['node_modules','Perl executable','Bison tables','Z80 binary/listing/symbols','Web bundles','all acceptance outputs and module probes'],
  limitations:['same macOS host and installed compiler/tool versions; not a second OS or physical Z80','network download availability was not tested','host wall time and TAP timings are not deterministic artifacts']};
}finally{
 // Only remove the temporary directory created by this command.
 fs.rmSync(scratch,{recursive:true,force:true});
}
assert.equal(currentSnapshot().fingerprint,snapshot.fingerprint,'Source changed during reproduction');
fs.writeFileSync('build/m21/reproduction.json',JSON.stringify(report,null,2)+'\n');
publishEvidence(destination,{'reproduction.json':'build/m21/reproduction.json'},{command:'node tools/m21/reproduce.mjs',source:snapshot});
console.log(`Fresh checkout reproduced ${report.passedTests} tests and ${Object.keys(report.artifacts).length} identical artifacts.`);
