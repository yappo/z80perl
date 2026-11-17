import test from 'node:test';import assert from 'node:assert/strict';import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';import {reference} from '../../tools/m41/reference.mjs';import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const[name,code]of [
 ['core-length','sub CORE::length {42}my$f=\\&CORE::length;print $f->("abc");'],
 ['core-chr','sub CORE::chr($) {42}my$f=\\&CORE::chr;print $f->(65);'],
 ['core-index','sub CORE::index($$) {42}my$f=\\&CORE::index;print $f->("a","b");'],
 ['core-substr','sub CORE::substr($$;$$) {42}my$f=\\&CORE::substr;print $f->("a",0);'],
 ['none-empty','sub f{1}sub f(){2}print f();'],
 ['two','sub f($$){1}sub f($){2}print f(1);'],
 ['optional','sub f($;@){1}sub f($;%){2}print f(1);'],
 ['space-equal','sub f($ $ ; $){1}sub f($$;$){2}print f(1,2);'],
 ['default','sub f(_){1}sub f($){2}print f(1);'],
 ['glob','sub f($$){1}sub g($){2}*f=\\&g;print f(1,2);'],
 ['glob-native','sub f($){1}*f=\\&CORE::length;print f("abc");'],
 ['hook','BEGIN{$SIG{__WARN__}=sub{print "W:",$_[0]}}sub f($$){1}sub f($){2}print f(1);'],
 ['fatal','BEGIN{${^WARNING_BITS}="\\xff"x21;}eval q{sub f($$){1}sub f($){2}};print $@;'],
])test('M56 prototype diagnostic '+name,async()=>{const p=reference('m56-proto-'+name,code);const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:250000000});const r=run(a);assert.equal(r.exitCode===0,p.status===0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
// Perl 5.44.0 cv_ckproto_len_flags prints the stripped pointer with the
// original length. Preserve this discrepancy explicitly; do not imitate
// reading beyond the normalized prototype's end to produce padding bytes.
test('M56 records the pinned Perl prototype diagnostic length defect',async()=>{const code='sub f($){1}sub f($ $){2}print f(1,2);',p=reference('m56-proto-reference-defect',code);assert.equal(p.stderr,'Prototype mismatch: sub main::f ($) vs ($$\0) at case.pl line 1.\n');const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150000000});const r=run(a);assert.equal(r.exitCode,0);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,'Prototype mismatch: sub main::f ($) vs ($$) at case.pl line 1.\n');assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
