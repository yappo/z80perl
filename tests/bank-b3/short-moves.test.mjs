import test from 'node:test';
import assert from 'node:assert/strict';
import {generateWordMoves} from '../../tools/bank/word-moves.mjs';
import {assembleSource, MemoryController, standardMemoryProfile, PerlComputer} from '../../build/bank/tools.mjs';

function execute(lines, alias) {
  const profile = standardMemoryProfile(32);
  if (alias) profile.reset[7] = profile.reset[5];
  const memory = new MemoryController(profile);
  for (const page of [5, 6, 7, 8, 15]) {
    const bytes = Uint8Array.from({length:4096}, (_, i) => (i * 17 + (i >>> 8) + page) & 255);
    memory.load(page, 0, bytes);
  }
  const program = ['ORG 0','DI','LD SP,0xFFFE','XOR A','DEC A','SCF',...lines,'HALT'].join('\n');
  for (const row of assembleSource(program,'word-copy-test.asm').listing) {
    if (row.bytes.length) memory.load(0x8000,row.address,Uint8Array.from(row.bytes));
  }
  const machine = new PerlComputer({memory,maxTstates:2000,traceLimit:0});
  machine.run();
  assert.equal(machine.fault,null);
  assert.equal(machine.cpu.getState().halted,true);
  const state=machine.cpu.getState().registers;
  const registers=Object.fromEntries(['a','f','b','c','d','e','h','l','ix','iy','sp'].map(k=>[k,state[k]]));
  return {registers, bytes:[5,6,7,8,15].map(page=>memory.peekPhysical(page,0,4096))};
}

for (const count of [8, 16, 17, 32, 33]) {
  for (const [source,target] of [[0xf82c,0x7000],[0x5000,0xf82c],[0x5050,0x5051]]) {
    test(`inline copy of ${count} bytes from ${source} to ${target} keeps stack and flags`,()=>{
      const lines=['LD SP,0xf830',`LD HL,${source}`,`LD DE,${target}`,`LD BC,${count}`,'LDIR'];
      const candidate=[...lines];
      assert.equal(generateWordMoves(candidate,[],128).longMoves,1);
      assert.doesNotMatch(candidate.join('\n'),/CALL|PUSH/i);
      assert.deepEqual(execute(candidate,false),execute(lines,false));
    });
  }
}

const cases=[
  {name:'four bytes with final pointers and count live',mode:'word',after:['OR A']},
  {name:'register pairs overwritten after the copy',mode:'word',after:['LD H,3','LD L,2','LD B,8','LD C,1','LD DE,1','OR A']},
  {name:'partially overwritten pointer is read',mode:'word',after:['LD H,3','LD A,L','XOR A']},
  {name:'flags consumed before overwrite',mode:'short',after:['PUSH AF','POP IY','OR A']},
  {name:'intervening branch label',mode:'short',after:['join_here:','OR A']},
  {name:'possibly overlapping physical aliases',mode:'short',target:0x7081,alias:true},
  {name:'word crosses page boundary',mode:'short',source:0x5ffe},
  {name:'overlapping fill',mode:'short',target:0x5081,count:7},
  {name:'insufficient free ROM',mode:'none',room:0},
];
for(const c of cases) test(c.name,()=>{
  const original=['LD HL,'+(c.source??0x5080),'LD DE,'+(c.target??0x70a0),'LD BC,'+(c.count??4),'LDIR',...(c.after??['OR A'])];
  const candidate=[...original];
  const {wordMoves,shortMoves}=generateWordMoves(candidate,[],c.room??64);
  assert.equal(wordMoves,c.mode==='word'?1:0);
  assert.equal(shortMoves,c.mode==='short'?1:0);
  assert.deepEqual(execute(candidate,c.alias),execute(original,c.alias));
});
