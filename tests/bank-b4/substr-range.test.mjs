import test from 'node:test';
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {allocatorFixture,word} from './fixture.mjs';
const options={pages:128,maxTstates:100_000_000,extraIncludes:['substr-range.inc']};
const rows=[];
for(const size of [0,1,3,7])for(let offset=-10;offset<=10;offset++)for(const count of [undefined,...Array.from({length:21},(_,i)=>i-10)])rows.push({size,offset,count});
for(const size of [4095,4096,4097,65535,65536,65537])for(const [offset,count] of [[-1,undefined],[-32768,undefined],[-32768,-1],[32767,32767],[0,-32768]])rows.push({size,offset,count});
const source=n=>'ABCDEFG'.repeat(Math.ceil(n/7)).slice(0,n);
const oracle=JSON.parse(execFileSync('build/m0/reference/perl-5.44.0/perl',['-Ibuild/m0/reference/perl-5.44.0/lib','-MJSON::PP','-e',`my $rows=decode_json(do{local $/;<STDIN>});my @out;for my $r(@$rows){my $s=substr('ABCDEFG' x int(($r->{size}+6)/7),0,$r->{size});my $v=exists $r->{count}?substr($s,$r->{offset},$r->{count}):substr($s,$r->{offset});push @out,$v;}print encode_json([@out]);`],{input:JSON.stringify(rows),encoding:'utf8',maxBuffer:16*1024*1024}));
assert.equal(oracle.length,rows.length);
const words=n=>`${n%65536},${Math.floor(n/65536)}`;
function probe(rows){
 const asm=`LD HL,rows\nLD (0xE800),HL\nLD BC,${rows.length}\nLD IX,0x1234\nLD IY,0xABCD
loop:\nPUSH BC\nLD HL,(0xE800)\nLD DE,SB32_LENGTH\nLD BC,13\nLDIR\nLD (0xE800),HL\nCALL substr32_range\nOUT (0xF0),A
LD HL,SB32_START\nLD B,4\nCALL output\nLD HL,SB32_SIZE\nLD B,4\nCALL output\nPOP BC\nDEC BC\nLD A,B\nOR C\nJP NZ,loop
LD (0xE804),IX\nLD (0xE806),IY\nXOR A\nOUT (0xF2),A\nHALT
output:\nLD A,(HL)\nOUT (0xF0),A\nINC HL\nDJNZ output\nRET
rows:\n${rows.map(r=>`DW ${words(r.size)},${words(Math.abs(r.offset))},${words(Math.abs(r.count??0))}\nDB ${r.flags??((r.offset<0?1:0)|(r.count<0?2:0)|(r.count===undefined?0:4))}`).join('\n')}`;
 const f=allocatorFixture(asm,options);f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(word(f.memory,0xE804),0x1234);assert.equal(word(f.memory,0xE806),0xabcd);return Buffer.from(f.machine.stdout);
}
for(let first=0;first<rows.length;first+=160)test(`substr range batch ${first}..${Math.min(first+160,rows.length)-1} matches fixed Perl`,()=>{
 const selected=rows.slice(first,first+160),bytes=probe(selected);assert.equal(bytes.length,selected.length*9);
 selected.forEach((r,i)=>{const error=bytes[i*9],start=bytes.readUInt32LE(i*9+1),length=bytes.readUInt32LE(i*9+5);assert.equal(error,oracle[first+i]===null?19:0,JSON.stringify(r));if(!error){assert.ok(start<=r.size&&length<=r.size-start,JSON.stringify(r));assert.equal(source(r.size).slice(start,start+length),oracle[first+i],JSON.stringify(r));}});
});

for(const [r,start,length] of [
 [{size:0xFFFFFFFF,offset:-1},0xFFFFFFFE,1],
 [{size:0xFFFFFFFF,offset:1,count:0xFFFFFFFF},1,0xFFFFFFFE],
 [{size:0xFFFFFFFF,offset:-0xFFFFFFFF,count:0xFFFFFFFF},0,0xFFFFFFFF],
 [{size:65537,offset:-65537,count:65537},0,65537],
 [{size:3,offset:-0xFFFFFFFF,count:0xFFFFFFFF},0,3],
 [{size:3,offset:0,count:-0xFFFFFFFF},0,0],
 [{size:3,offset:0,count:0,flags:1},0,3],
])test(`internal range magnitudes keep all u32 bits: ${JSON.stringify(r)}`,()=>{
 const bytes=probe([r]);assert.equal(bytes[0],0);assert.equal(bytes.readUInt32LE(1),start);assert.equal(bytes.readUInt32LE(5),length);
});
