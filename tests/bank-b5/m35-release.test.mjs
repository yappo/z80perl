import test from 'node:test';
import assert from 'node:assert/strict';
import {fixture,add,pause,owners,release,readU32} from './fixture.mjs';
import {cases} from '../../tools/m35/destructor-reference.mjs';
for(const name of ['data','nested','resurrection','rebless','local','closure-owner','global','unwind'])test('M35 reclaims all records after '+name,()=>{
 const code=cases.find(c=>c[0]===name)[1],f=fixture([code],add+'\nlive:\nNOP',{pages:256});pause(f);owners(f);release(f);
});

test('M35 snapshot page exhaustion releases the pinned object and permits full cleanup',()=>{
 const code='package A;sub DESTROY{print "bad"}package main;our $x=bless {},"A";';
 const body=add+`
 live:
 NOP
 LD IY,0xE900
 LD BC,0
 hold_pages:
 PUSH BC
 CALL mm_page_alloc
 POP BC
 JR C,held
 LD (IY+0),L
 LD (IY+1),H
 INC IY
 INC IY
 INC BC
 JR hold_pages
 held:
 LD (0xE81A),BC
 LD HL,(0xE850)
 LD DE,(0xE852)
 CALL sv32_raw_view
 JP C,failed
 LD (HL),0
 LD DE,8
 ADD HL,DE
 CALL sv32_clear_owner
 LD (0xE854),A
 LD IY,0xE900
 LD BC,(0xE81A)
 return_pages:
 PUSH BC
 LD L,(IY+0)
 LD H,(IY+1)
 CALL mm_page_free
 JP C,failed
 POP BC
 INC IY
 INC IY
 DEC BC
 LD A,B
 OR C
 JR NZ,return_pages
 `;
 const f=fixture([code],body,{pages:128});pause(f);const v=owners(f);
 // The fixture's A object is the empty blessed HV. M39 also creates
 // the non-empty global version object during startup.
 const object=[...v.all.get('V32').values()].find(r=>r.bytes[0]===f.symbols.V32_HV&&readU32(r.bytes,24)&&v.vector(readU32(r.bytes,8)).length===0);assert(object);
 const reference=[...v.all.get('V32').values()].find(r=>r.bytes[0]===8&&new DataView(r.bytes.buffer,r.bytes.byteOffset).getUint32(8,true)===object.id);assert(reference);
 for(let i=0;i<4;i++)f.memory.write(0xE850+i,Math.floor(reference.id/256**i)&255);
 release(f);assert.equal(f.memory.read(0xE854),1);assert.equal(Buffer.from(f.machine.stdout).toString(),'');
});

import {cases as anonymousCases} from '../../tools/m35/anonymous-reference.mjs';
for(const [name,code] of anonymousCases)test('M35 fully reclaims anonymous CV '+name,()=>{
 const f=fixture([code],add+'\nlive:\nNOP',{pages:256});pause(f);owners(f);release(f);
});
