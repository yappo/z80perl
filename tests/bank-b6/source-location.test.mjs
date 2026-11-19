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

test('virtual module source follows its retained compile unit without an input index',()=>{
  const generated={unit:9,name:'lib/A.pm',origin:'file',text:'package A;\n1;',length:13};
  const result={phase:3,input:{sources:[],associations:[]},activeOp:{unit:9,line:2},generatedSource:generated};
  assert.deepEqual(sourceLocation(result,[]),{sourceIndex:null,unit:9,name:'lib/A.pm',generated,line:2,kind:'実行'});
});

test('line directives retain physical editor positions',()=>{
  const text='#line 80 "logical.pl"\nprint "x";';
  const bytes=new TextEncoder().encode(text),offset=text.indexOf('print');
  const sources=[{name:'case.pl',bytes}];
  const input={sources:[{name:'case.pl',length:bytes.length}],associations:[{unitId:2,inputIndex:0}]};
  const activeOp={unit:2,line:80,lineDirected:true,sourceOffset:offset};
  assert.equal(sourceLocation({phase:3,input,activeOp},sources).line,2);
  assert.equal(sourceLocation({phase:1,input,compiler:{...activeOp,position:offset}},sources).line,2);
  const generated={unit:2,name:'(eval 1)',origin:'eval',text,length:bytes.length};
  assert.equal(sourceLocation({phase:3,input,activeOp,generatedSource:generated},[]).line,2);
});
