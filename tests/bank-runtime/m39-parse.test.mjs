import test from 'node:test';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
const inputs=['+123','000123','123\x00x','+','-','9'.repeat(80),'0','-0','32768','65536','9223372036854775807','9223372036854775808','18446744073709551615','18446744073709551616','-9223372036854775808','-9223372036854775809','1.5','.125','1.','1e2','1.06','5.044000','  -12.5  ','12abc','abc','1e','1e+','0.0000000000000000000000001','1e308','1.7976931348623157e308','1.7976931348623159e308','1e-308','5e-324','2.4703282292062327e-324','2.4703282292062328e-324','-1e-99999','0e99999999999999999999','1e9999999999999999999999','Inf','-Infinity','NaN','infinite'];
for(const source of inputs)test(`M39 decimal parse ${JSON.stringify(source)}`,()=>{
 const p=spawnSync('build/m0/reference/perl-5.44.0/perl',['-e','my $v=pack("H*",$ARGV[0]);my $bits=unpack("H*",pack("d<",$v));my $n=0+$v;print $n,"\\n", $bits;','--',Buffer.from(source).toString('hex')],{encoding:'utf8'});assert.equal(p.status,0,p.stderr);
 const f=kernelFixture(`LD HL,128\nCALL mm_init\nCALL mm_small_init\nCALL buf_init
LD HL,${source.length}\nLD DE,0\nCALL buf_new\nJP C,failed
LD (N39_ORIGINAL_A),HL\nLD (N39_ORIGINAL_A+2),DE
LD HL,0\nLD (BF_POS),HL\nLD (BF_POS+2),HL
LD HL,(N39_ORIGINAL_A)\nLD DE,(N39_ORIGINAL_A+2)\nCALL buf_page\nJP C,failed\nCALL byte32_map
EX DE,HL\nLD HL,input\nLD BC,${source.length}\nLDIR
LD HL,${source.length}\nLD (N39_ORIGINAL_A+8),HL
XOR A\nLD (N39_PARSE_MODE),A\nCALL n39_parse\nJP C,failed
LD HL,N39_R\nLD DE,0xE800\nLD BC,9\nLDIR\nLD HL,N39_A\nLD DE,N39_R\nCALL n39_copy_slot\nCALL n39_format\nJP C,failed
XOR A\nfailed:\nOUT (0xF2),A\nHALT
input:\nDB ${[...Buffer.from(source)].join(',')}`,{maxTstates:200_000_000});
 f.machine.run();assert.equal(f.machine.exitCode,0,JSON.stringify(f.machine.result()));
 const s=f.symbols,len=f.memory.read(s.S32_LOCAL_LENGTH)+256*f.memory.read(s.S32_LOCAL_LENGTH+1);
 assert.equal(Buffer.from(f.memory.peekCpu(s.S32_BYTES,len)).toString(),p.stdout.split('\n')[0]);
 // Compare the parsed value as binary64 as well as its user-facing output.
 const value=Buffer.from(f.memory.peekCpu(0xE800,9));let number;
 if(value[8]===2)number=value.readDoubleLE();else number=Number(value[8]===1?value.readBigUInt64LE():value.readBigInt64LE());
 const bits=Buffer.alloc(8);bits.writeDoubleLE(number);
 if(!Number.isNaN(number))assert.equal(bits.toString('hex'),p.stdout.split('\n')[1]);
 assert.equal(f.memory.read(s.N39_PAGE),0);
});
