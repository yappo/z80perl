// Explicit capacity acceptance, kept outside routine test globs.
import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {createBankMachine} from '../../tools/bank/run.mjs';
import {reference} from '../../tools/m31/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const imageText=fs.readFileSync('build/bank/runtime/image.json','utf8'),image=JSON.parse(imageText);
test('M31 parses and executes the 601-constant list',()=>{
 const source=`(undef,my @p)=(${Array.from({length:601},(_,i)=>i).join(',')},);print scalar @p,":",$p[0],":",$p[599];`;
 assert.equal(Buffer.byteLength(source),2349);
 const m=createBankMachine(image,source,{name:'case.pl',ramPages:256,traceLimit:0,maxTstates:3_000_000_000}).run();
 const record={imageSha256:createHash('sha256').update(imageText).digest('hex'),source,sourceSha256:createHash('sha256').update(source).digest('hex'),tstates:m.cpu.getState().tstates,exitCode:m.exitCode,termination:m.termination,stdout:Buffer.from(m.stdout).toString(),stderr:Buffer.from(m.stderr).toString(),phases:m.phases};
 fs.mkdirSync('build/m31',{recursive:true});fs.writeFileSync('build/m31/601-constants.json',JSON.stringify(record,null,2)+'\n');
 const ref=reference('601-constants',source);assert.equal(ref.status,0);assert.equal(record.stdout,ref.stdout);assert.equal(record.stderr,ref.stderr);
 assert.equal(m.exitCode,0);assert.equal(record.stdout,'600:1:600');assert.equal(record.stderr,'');assert.deepEqual(checkBankOwnership(m.memory,image.kernel.symbols,{machineRoots:true}).problems,[]);
 console.log('M31 601 constants T-states:',record.tstates);
});
