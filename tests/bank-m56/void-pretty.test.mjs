import test from 'node:test';import assert from 'node:assert/strict';import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';import {reference} from '../../tools/m41/reference.mjs';import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const[name,literal]of [
 ['quotes',String.raw`"a\"b\\c"`],['controls',String.raw`"\n\r\t\f\x0b\x01\x7f"`],
 ['nul-digit',String.raw`"\x001\x012\x073"`],['latin1',String.raw`"\xe9\xff"`],['unicode',String.raw`"\x{100}\x{1f600}"`],
 ['utf8-bytes',String.raw`"\xc3\xa9\xe3\x81\x82"`],['long','"'+'a'.repeat(33)+'"'],['exact','"'+'a'.repeat(32)+'"'],
 ['escape-boundary','"'+'a'.repeat(31)+String.raw`\n"`],['unicode-boundary','"'+'a'.repeat(28)+String.raw`\x{100}"`],
])test('M56 void PV formatting '+name,async()=>{const code='BEGIN{${^WARNING_BITS}="U" x 21;}'+literal+';print "ok";',p=reference('m56-pretty-'+name,code);const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});const r=run(a);assert.equal(r.exitCode===0,p.status===0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
