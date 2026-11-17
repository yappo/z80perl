import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const[layer,expected]of [[':raw','perlio'],[':utf8','perlio|utf8'],[':encoding(UTF-8)','perlio|encoding(utf-8-strict)|utf8']])test('M58 virtual layers '+layer,async()=>{
 const code=`binmode STDOUT,"${layer}";my @layers=PerlIO::get_layers(\\*STDOUT);print join("|",@layers),"\\n";open(my$f,">&".fileno(STDOUT)) or die "dup";print binmode($f,join(":","","raw",@layers));print $f "X";close($f);`;
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:250000000}),r=run(a);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,expected+'\n1X');assert.equal(r.stderr,'');assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
test('M58 layer scalar and closed contexts',async()=>{
 const code='print scalar PerlIO::get_layers(\\*STDOUT);open(my$f,">&STDOUT");close($f);my@a=PerlIO::get_layers($f);print scalar(@a),defined(scalar PerlIO::get_layers($f))?1:0;';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000}),r=run(a);assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'perlio00');assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
