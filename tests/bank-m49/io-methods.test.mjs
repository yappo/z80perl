import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';import {formatMedia} from '../../tools/m45/media.mjs';import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const[name,code,stdout]of[
 ['method-after-read','package A;sub value{7}package main;my $o=bless {},"A";open(my $f,"<","file");my $s=<$f>;close($f);print $o->value();','7'],
 ['autoload-after-read','package A;sub AUTOLOAD{8}sub DESTROY{}package main;my $o=bless {},"A";open(my $f,"<","file");my $s=<$f>;close($f);print $o->absent();','8'],
 ['method-after-warning','$^W=1;package A;sub value{9}package main;open(my $f,">","file");read($f,my $s,1);close($f);print A->value();','9'],
])test('M49 '+name,async()=>{const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia([{name:'file',bytes:Buffer.from('text\n')}]),maxTstates:250000000});const r=run(a);assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,stdout);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
