// Isolated Z80 experiments; does not replace the runtime or its image.
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {assembleSource, symbolsOf, loadBankImage, PerlComputer} from '../../build/bank/tools.mjs';

const imageBytes=fs.readFileSync('build/m39/final/image.json');
assert.equal(createHash('sha256').update(imageBytes).digest('hex'),'70c76f63148370b06c344bad39d87fb2ac984cef64433543105f282fa6f1f9e2');
// Historical experiment: use the saved pre-optimization source, never the
// current implementation as a purported baseline.
const sourceRoot=process.env.M39_BASELINE_SOURCE??'build/m39/optimization-start/bank';
const sourceHashes={"numeric64": "83ab8d02d71350d7e49fc297d65155328a81a4e20318779ee2dfcaa5bff145b9", "numeric-float": "1b3360a82d9b45c994660cad04a52ce0d299eed9bba2a0c17b4489565becf7d1"};
function baselineSource(name){const bytes=fs.readFileSync(sourceRoot+'/'+name+'.inc');assert.equal(createHash('sha256').update(bytes).digest('hex'),sourceHashes[name]);return bytes.toString();}
const image=JSON.parse(imageBytes), original=baselineSource('numeric64');
const shorterMultiply=original.replace('    LD A,64\n    LD (N39_COUNT),A',`    LD HL,N39_U+7
    LD C,64
probe_mul_scan:
    LD A,(HL)
    OR A
    JR NZ,probe_mul_bits
    DEC HL
    LD A,C
    SUB 8
    LD C,A
    JR NZ,probe_mul_scan
    RET
probe_mul_bits:
    BIT 7,A
    JR NZ,probe_mul_ready
    ADD A,A
    DEC C
    JR probe_mul_bits
probe_mul_ready:
    LD A,C
    LD (N39_COUNT),A`);
const shorterDiv10=original.replace(`    LD B,8
    XOR A
u64_div10_byte:`,`    LD B,8
probe_div_scan:
    LD A,(HL)
    OR A
    JR NZ,probe_div_ready
    DEC HL
    DJNZ probe_div_scan
    RET
probe_div_ready:
    XOR A
u64_div10_byte:`);
assert.notEqual(shorterMultiply,original);assert.notEqual(shorterDiv10,original);
const floatSource=baselineSource('numeric-float');
const shiftBody=floatSource.slice(floatSource.indexOf('    LD A,55\n'),floatSource.indexOf('    LD HL,N39_R\n',floatSource.indexOf('    LD A,55\n')));
assert.ok(shiftBody.includes('f64_multiply_right:'));
const originalShift=original+'\nprobe_shift:\n'+shiftBody+'    RET\n';
const shorterShift=original+'\nprobe_shift:\n'+shiftBody.replace('    LD A,55',`    LD HL,N39_P
    LD B,6
    XOR A
probe_sticky:
    OR (HL)
    INC HL
    DJNZ probe_sticky
    PUSH AF
    LD HL,N39_P+6
    LD DE,N39_P
    LD BC,10
    LDIR
    LD HL,N39_P+10
    LD B,6
    XOR A
probe_clear:
    LD (HL),A
    INC HL
    DJNZ probe_clear
    POP AF
    OR A
    JR Z,probe_shift_ready
    LD HL,N39_P
    SET 0,(HL)
probe_shift_ready:
    LD A,7`)+'    RET\n';
const bytes=(n,size=8)=>Array.from({length:size},(_,i)=>Number((n>>BigInt(i*8))&255n));
const read=(memory,at,size)=>Array.from(memory.peekCpu(at,size)).reduce((v,x,i)=>v+(BigInt(x)<<BigInt(i*8)),0n);
function probe(source,a,b,kind){
  const call=kind==='multiply'?'CALL u64_multiply':kind==='right55'?'LD HL,probe_a\nLD DE,N39_P\nLD BC,16\nLDIR\nCALL probe_shift':'LD HL,N39_A\nCALL u64_div10\nLD (probe_remainder),A';
  const assembly=`ORG 0x4000
DI
LD SP,0xFFFE
LD HL,probe_a
LD DE,0xF020
LD BC,8
LDIR
LD HL,probe_b
LD DE,0xF030
LD BC,8
LDIR
${call}
XOR A
OUT (0xF2),A
HALT
probe_remainder: DB 0
probe_a: DB ${bytes(a,kind==='right55'?16:8).join(',')}
probe_b: DB ${bytes(b).join(',')}
${source}`;
  const assembled=assembleSource(assembly,'runtime/bank/measurement.asm');
  const symbols=symbolsOf(assembled),memory=loadBankImage(image,{ramPages:128});
  for(const row of assembled.listing){assert.ok(row.address+row.bytes.length<=0x5000);for(let i=0;i<row.bytes.length;i++)memory.load(4,(row.address+i)&4095,Uint8Array.of(row.bytes[i]));}
  const machine=new PerlComputer({memory,entry:0x4000,maxTstates:2_000_000,traceLimit:0});
  machine.run();const result=machine.result();assert.equal(result.termination,'normal');assert.equal(result.exitCode,0);
  assert.equal(read(memory,symbols.N39_B,8),b);
  if(kind==='multiply'){
    assert.equal(read(memory,symbols.N39_A,8),a);
    assert.equal(read(memory,symbols.N39_P,16),a*b);
  }else if(kind==='right55'){
    assert.equal(read(memory,symbols.N39_P,16),(a>>55n)|((a&((1n<<55n)-1n))===0n?0n:1n));
  }else{
    assert.equal(read(memory,symbols.N39_A,8),a/10n);
    assert.equal(read(memory,symbols.PROBE_REMAINDER,1),a%10n);
  }
  return result.state.tstates;
}
const mask=(1n<<64n)-1n;
const pairs=[[0n,0n],[144n,12n],[255n,33n],[1_000_000_000_000n,12n],[12n,1_000_000_000_000n],[mask,mask],[mask,1n<<63n],[1n<<55n,1n<<55n]];
// Deterministic full-width and bit-boundary coverage, in addition to examples.
let seed=0x85fd27n;
for(let i=0;i<64;i++){
  seed=(seed*6364136223846793005n+1442695040888963407n)&mask;
  pairs.push([seed,1n<<BigInt(i)],[mask,(1n<<BigInt(i))-1n]);
}
for(let i=0;i<32;i++){
  seed=(seed*6364136223846793005n+1442695040888963407n)&mask;const a=seed;
  seed=(seed*6364136223846793005n+1442695040888963407n)&mask;pairs.push([a,seed]);
}
const records=[];
for(const [a,b]of pairs){
  const old=probe(original,a,b,'multiply'),candidate=probe(shorterMultiply,a,b,'multiply');
  records.push({kind:'multiply',a:String(a),b:String(b),old,candidate,saved:old-candidate});
}
const values=[0n,1n,144n,32768n,65535n,65536n,1_000_000_000_000n,mask,...Array.from({length:64},(_,i)=>1n<<BigInt(i)),...pairs.slice(-32).map(p=>p[0])];
for(const a of values){
  const old=probe(original,a,0n,'div10'),candidate=probe(shorterDiv10,a,0n,'div10');
  records.push({kind:'div10',a:String(a),old,candidate,saved:old-candidate});
}
const shiftValues=[0n,1n,1n<<54n,1n<<55n,(1n<<128n)-1n,...pairs.map(([a,b])=>a*b)];
for(const a of shiftValues){
  const old=probe(originalShift,a,0n,'right55'),candidate=probe(shorterShift,a,0n,'right55');
  records.push({kind:'right55',a:String(a),old,candidate,saved:old-candidate});
}
fs.mkdirSync('build/m39/optimization-probes',{recursive:true});
fs.writeFileSync('build/m39/optimization-probes/records.json',JSON.stringify(records,null,2)+'\n');
console.log(JSON.stringify({pairs:pairs.length,divisionInputs:values.length,shiftInputs:shiftValues.length,machineRuns:records.length*2,examples:records.filter((r,i)=>i<8||(i>=pairs.length&&i<pairs.length+8)||(i>=pairs.length+values.length&&i<pairs.length+values.length+5)),worstSlowdowns:Object.fromEntries(['multiply','div10','right55'].map(k=>[k,Math.max(...records.filter(r=>r.kind===k).map(r=>r.candidate/r.old))]))},null,2));
