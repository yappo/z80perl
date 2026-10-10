import test from 'node:test';
import assert from 'node:assert/strict';
import {ByteInput,encodeSources} from '../../tools/shared/byte-input.mjs';

test('byte input availability is non-consuming and data reads consume exactly one byte',()=>{
 const d=new ByteInput(Uint8Array.of(0,255,65));
 assert.equal(d.input(0x12e1),1);assert.equal(d.input(0x55e1),1);assert.equal(d.position,0);
 assert.deepEqual([d.input(0xe0),d.input(0xa0e0),d.input(0xe0)],[0,255,65]);
 assert.equal(d.input(0xe1),0);assert.equal(d.input(0xe0),255);assert.equal(d.position,3);
 assert.throws(()=>d.input(0xef));assert.equal(d.ownsPort(0xffe0),true);assert.equal(d.ownsPort(0xef),false);
});
test('byte input snapshot owns detached bytes, restores cursor, and reset rewinds',()=>{
 const bytes=Uint8Array.of(1,2),d=new ByteInput(bytes);bytes[0]=9;assert.equal(d.input(0xe0),1);
 const saved=d.snapshot(),r=ByteInput.restore(saved);saved.bytes[1]=8;assert.equal(r.input(0xe0),2);assert.equal(d.input(0xe0),2);
 r.reset();assert.equal(r.input(0xe0),1);
 for(const change of [s=>s.version=2,s=>s.position=-1,s=>s.position=3,s=>s.position=0.5,s=>s.bytes=[1,2]]){const s=d.snapshot();change(s);assert.throws(()=>ByteInput.restore(s));}
});
test('named input framing contains the source role, byte lengths and original bytes',()=>{
 const bytes=Uint8Array.of(35,255,10),packed=encodeSources([{name:'a.pl',bytes},{name:'',bytes:new Uint8Array()}]);
 assert.deepEqual([...packed],[0,4,0,0,0,3,0,0,0,97,46,112,108,35,255,10,0,0,0,0,0,0,0,0,0]);
 assert.equal(bytes[1],255);assert.deepEqual(encodeSources([]),new Uint8Array());
 assert.throws(()=>encodeSources([{name:'a',bytes:[1]}]));
});

test('module input tags raw bytes without interpreting source',()=>{
 const bytes=Uint8Array.of(255,0,65);const packed=encodeSources([{name:'X',kind:'module',bytes}]);
 assert.deepEqual([...packed],[1,1,0,0,0,3,0,0,0,88,255,0,65]);
 assert.throws(()=>encodeSources([{name:'X',kind:'other',bytes}]),/Unknown source kind/);
});
