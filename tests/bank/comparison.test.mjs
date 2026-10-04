import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {compareObservable,compareMigration} from '../../tools/bank/comparison.mjs';
const source='my $f=sub{7};my $s="$f";print $f,"|",$s,"|","".$f;warn $f,"\n";';
const observation=(a,b=a)=>({stdout:[a,a,a].join('|'),stderr:b+'\n',code:0,termination:'normal',fault:null});
test('reference display comparison keeps identity across stdout and stderr',()=>{
 const a=observation('CODE(0x4004)'),b=observation('CODE(0x0000001b)');
 assert.equal(compareObservable(source,a,b).equal,true);
 assert.equal(compareObservable(source,a,b).exact,false);
 assert.equal(compareObservable(source,a,observation('CODE(0x1b)','CODE(0x1c)')).equal,false);
 assert.equal(compareObservable(source,a,{...b,code:9}).equal,false);
});
test('a reviewed old prototype error requires exact new output and fixed Perl agreement',()=>{
 const source='sub F (){F(1)}';
 const old={stdout:'',stderr:'Z80 syntax error at case.pl line 1.\n',code:29,termination:'abnormal',fault:null};
 const corrected={stdout:'',stderr:'',code:0,termination:'normal',fault:null};
 const reference={status:0,stdout:'',stderr:'',signal:null};
 const r=compareMigration(source,corrected,old,reference);
 assert.equal(r.equal,true);assert.equal(r.exact,false);assert.equal(r.correction,'D119');
 assert.equal(compareMigration(source,{...corrected,stdout:'wrong'},old,reference).equal,false);
 assert.equal(compareMigration(source,corrected,old,{...reference,status:null}).equal,false);
 assert.equal(compareMigration(source,corrected,old,{...reference,stderr:'unexpected'}).equal,false);
 assert.equal(compareMigration(source+' ',corrected,old,reference).equal,false);
});
test('a literal or another program receives no address normalization',()=>{
 const a=observation('CODE(0x4004)'),b=observation('CODE(0x1b)');
 assert.equal(compareObservable('print "CODE(0x4004)";',a,b).equal,false);
 assert.equal(compareObservable(source+' ',a,b).equal,false);
 assert.equal(compareObservable(source.replace('\n','\\n'),a,b).equal,false);
});
test('both reference display fixtures match the saved original source bytes',()=>{
 const directory='docs/development/results/review-corrections-2026-09-29';
 for(const [file,name] of [['closures-observations.json','code-text'],['references-observations.json','reference-text']]){
  const r=JSON.parse(fs.readFileSync(directory+'/'+file)).find(r=>r.name===name&&r.code!==undefined);
  assert.ok(r);
  const actual={stdout:r.stdout,stderr:r.stderr};
  const other={stdout:r.stdout.replace(/0x[0-9a-f]+/gi,'0x123'),stderr:r.stderr.replace(/0x[0-9a-f]+/gi,'0x123')};
  const compared=compareObservable(r.source,actual,other);
  assert.equal(compared.exact,false);assert.equal(compared.equal,true);
 }
});
