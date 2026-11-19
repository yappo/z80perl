import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['Q',String.raw`print unpack('H*',pack('Q*',0,1,0x123456789abcdef0,18446744073709551615));`],
 ['q',String.raw`print join(':',unpack('q*',pack('q*',0,1,-1,-9223372036854775808,9223372036854775807)));`],
 ['Q-roundtrip',String.raw`print join(':',unpack('Q*',pack('Q*',0,9223372036854775807,9223372036854775808,18446744073709551615)));`],
 ['32',String.raw`for my$t ('l','L','N','V'){my$p=pack($t.'*',0,1,-1,0x12345678,4294967295);print unpack('H*',$p),':',join(',',unpack($t.'*',$p)),';';}`],
 ['counts',String.raw`print unpack('H*',pack('Q2 N V q',1,2,0x12345678,0x12345678,-5));`],
 ['missing',String.raw`print unpack('H*',pack('Q3',7));`],
 ['partial',String.raw`for my$t ('Q','L'){for my$n (0,1,3,4,7,8,9){my@a=unpack($t.'*',"\x01" x $n);print scalar(@a),':',join(',',@a),';';}}`],
 ['scalar',String.raw`my$x=unpack('Q*',pack('Q*',3,4));print $x;`],
 ['config',String.raw`my$i=ord(8);foreach my$c (7,6,5,4,3,2,1){$i<<=8;$i|=ord($c)}print join('',unpack('aaaaaaaa',pack('Q',$i)));`],
];
for(const[name,code]of cases)test('M59 wide pack '+name,async()=>{
 const p=reference('m59-pack-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:250000000});
 const r=run(a);assert.equal(r.stdout,p.stdout,r.stderr);assert.equal(r.stderr,p.stderr);assert.equal(r.exitCode===0,p.status===0);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
