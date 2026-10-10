import test from 'node:test';
import assert from 'node:assert/strict';
import {sourceLocation} from '../../web/source-location.mjs';

test('source identity survives module-first ordering, duplicate filenames and repeated compilation',()=>{
  const sources=[{name:'same.pl',bytes:new Uint8Array(2)},{name:'A.pm',kind:'module',bytes:new Uint8Array(3)},{name:'same.pl',bytes:new Uint8Array(4)}];
  const input={sources:[sources[1],sources[0],sources[2]].map((s,index)=>({...s,index,length:s.bytes.length})),associations:[{unitId:5,inputIndex:2},{unitId:7,inputIndex:0},{unitId:8,inputIndex:0}]};
  for(const [unit,index] of [[5,2],[7,1],[8,1]]){
    const r={input,phase:3,activeOp:{unit,line:2},compiler:{unit:5,line:9}};
    assert.equal(sourceLocation(r,sources).sourceIndex,index);
    assert.equal(sourceLocation(r,sources).line,2);
    assert.equal(sourceLocation({...r,activeOp:{unit,line:null}},sources).line,null);
  }
  assert.equal(sourceLocation({input,phase:1,compiler:{unit:5,line:9},activeOp:{unit:7,line:2}},sources).line,9);
  assert.equal(sourceLocation({input,phase:3,activeOp:{unit:99,line:1}},sources),null);
});
