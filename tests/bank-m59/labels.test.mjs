import test from'node:test';import assert from'node:assert/strict';import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';import{reference}from'../../tools/m41/reference.mjs';import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
for(const[name,code]of [
 ['block','OUT:{print "A";for(1..3){print $_;last OUT;}print "B";}print "C";'],
 ['next','OUT:for my$x(1..3){for my$y(1..2){print $x,$y;next OUT;}print "X";}'],
 ['redo','my$n=0;OUT:while($n<3){$n++;if($n==1){redo OUT;}print $n;}'],
 ['nested','A:{B:{print "x";last B;}print "y";last A;print "n";}print "z";'],
 ['plain','HERE:print "ok";'],
 ['cross-sub','sub skip_block {last SKIP}SKIP:{print "before";skip_block();print "bad";}print ":after";'],
 ['cross-sub-local','our$x="outer";sub skip_block {local$x="inner";last SKIP}SKIP:{local$x="block";skip_block();}print $x;'],
 ['cross-sub-next','sub next_outer {next OUTER}OUTER:for my$x(1..3){print $x;next_outer();print "bad";}print ":done";'],
 ['dynamic-code','sub f {my$n="g";goto \\&$n}sub g {print $_[0]}f(9);'],
 ['return-code','sub f { print "a"; goto \\&g } sub g { print "b",$_[0] } f(3);'],
])test('M59 label '+name,async()=>{let p=reference('m59-label-'+name,code);let a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150000000});let r=run(a);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.equal(r.exitCode===0,p.status===0);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
