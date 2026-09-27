// A separate corrective-work record: do not overwrite historical M19-M21 evidence.
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {execFileSync,spawnSync} from 'node:child_process';
import {hash} from '../m7/snapshot.mjs';
const out='build/constant-folding';fs.mkdirSync(out,{recursive:true});
const fd=fs.openSync(out+'/validation.log','w');
const result=spawnSync(process.execPath,['tools/m21/record.mjs'],{stdio:['ignore',fd,fd],env:{...process.env,NO_COLOR:'1'}});
fs.closeSync(fd);
if(result.status!==0)throw Error('Validation failed; see '+out+'/validation.log');
const perl=path.resolve('build/m0/reference/perl-5.44.0');
const env=Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL')));
const samples=[
 ['literal-concat','print substr("ab"."cd",1,2,"X");'],
 ['arithmetic','print 1+2*3;'],
 ['length-join','print length("abc"),join("-","a","b");'],
 ['ordinary-sub','sub BAR {43}print BAR();'],
 ['constant-sub','sub BAR (){43}print BAR();'],
 ['explicit-return','sub BAR (){return 43}print BAR();'],
 ['folded-argument','sub f{$_[0]++}f(1+2);'],
 ['constant-pragma-reference-only','use constant FOO=>1;print FOO;'],
];
const optrees=samples.map(([name,source])=>{
 const r=spawnSync(perl+'/perl',['-I'+perl+'/lib','-MO=Concise,-exec','-e',source],{env,encoding:'utf8'});assert.equal(r.status,0);
 if(['ordinary-sub','explicit-return'].includes(name))assert.match(r.stdout,/entersub/);
 if(name==='constant-sub')assert.doesNotMatch(r.stdout,/entersub/);
 return {name,source,stdout:r.stdout,stderr:r.stderr,status:r.status};
});
fs.writeFileSync(out+'/native-optrees.json',JSON.stringify(optrees,null,2)+'\n');
const summary=JSON.parse(fs.readFileSync('build/m21/summary.json'));
assert.equal(summary.referenceKnownDifferences,0);
const focused=JSON.parse(fs.readFileSync('build/m20/constant-folding-observations.json'));
summary.stage='Constant folding and constant subroutine correction after M21';
summary.focusedComparisons=focused.filter(x=>x.kind==='Perl 5.44.0 comparison').length;
summary.referenceOptrees=optrees.length;
summary.freshCheckoutRepeated=false;
fs.writeFileSync(out+'/summary.json',JSON.stringify(summary,null,2)+'\n');
const files={
 'summary.json':out+'/summary.json','native-optrees.json':out+'/native-optrees.json',
 'constant-folding-observations.json':'build/m20/constant-folding-observations.json',
 'string-builtins-observations.json':'build/m20/string-builtins-observations.json',
 'tests.tap':'build/m20/tests.tap','integration.tap':'build/m21/integration.tap',
 'integration.json':'build/m21/integration.json','cpan-audit.json':'build/m21/cpan-audit.json',
 'dependency-tests.json':'build/m20/dependency-tests.json',
 ...Object.fromEntries(['interpreter.bin','interpreter.sym','build-report.json','parser-report.json','memory-map.json'].map(n=>[n,'build/m20/'+n])),
};
if(process.argv.includes('--save')){
 const dest='docs/development/results/constant-folding';fs.mkdirSync(dest,{recursive:true});
 for(const [name,file]of Object.entries(files))fs.copyFileSync(file,dest+'/'+name);
 fs.writeFileSync(dest+'/manifest.json',JSON.stringify({command:'node tools/constant-folding/record.mjs --save',files:Object.fromEntries(Object.keys(files).map(n=>[n,hash(dest+'/'+n)]))},null,2)+'\n');
}
console.log(JSON.stringify({passed:summary.passed,total:summary.total,comparisons:summary.referenceComparisons,focused:summary.focusedComparisons,knownDifferences:summary.referenceKnownDifferences,binary:summary.binarySha256}));
