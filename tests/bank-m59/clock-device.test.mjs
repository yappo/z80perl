import test from 'node:test';import assert from 'node:assert/strict';
import {ClockDevice} from '../../tools/shared/clock-device.mjs';
const read=d=>{let n=0n;for(let i=0;i<8;i++)n|=BigInt(d.input(0xb1))<<BigInt(8*i);return BigInt.asIntN(64,n);};
test('M59 real clock captures once and saturates reads',()=>{
 let now=1730000000123,calls=0;const d=new ClockDevice({now:()=>{calls++;return now;}});
 assert.equal(d.input(0xb1),255);assert(d.output(0x12b0,1));now++;
 assert.equal(read(d),1730000000123n);assert.equal(calls,1);assert.equal(d.input(0xb1),255);
 d.output(0xb0,1);assert.equal(read(d),BigInt(now));assert.equal(d.output(0xb2,1),false);
 d.reset();assert.equal(d.input(0xb1),255);
});
test('M59 real clock restores the partial sample but resamples real time',()=>{
 const d=new ClockDevice({now:()=>-1});d.output(0xb0,1);assert.equal(d.input(0xb1),255);
 const q=ClockDevice.restore(d.snapshot(),{now:()=>123456789});
 for(let i=1;i<8;i++)assert.equal(q.input(0xb1),255);
 q.output(0xb0,1);assert.equal(read(q),123456789n);
});
test('M59 clock rejects corrupt snapshots and time sources',()=>{
 const d=new ClockDevice();for(const change of [{cursor:9},{cursor:-1},{bytes:[1]},{bytes:Array(8).fill(256)}])assert.throws(()=>ClockDevice.restore({...d.snapshot(),...change}));
 assert.throws(()=>new ClockDevice({now:()=>NaN}).output(0xb0,1));
});
