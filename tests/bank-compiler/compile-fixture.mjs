import assert from 'node:assert/strict';
import {fixture,run} from './fixture.mjs';
import {record,storedId,u32} from '../bank-b4/inspect.mjs';
import {load,save} from '../bank-runtime/fixture.mjs';
const body=`CALL exec32_init\nJP C,failed\nCALL compiler32_parse\nLD (0xE820),A\nJR C,parsed\n${load('CC32_UNIT_ID')}\nCALL exec32_new\nJP C,failed\n${save('0xE808')}\nCALL exec32_run\nLD (0xE821),A\nparsed:\nlive:\nNOP\n${load('0xE808')}\nLD A,H\nOR L\nOR D\nOR E\nJR Z,no_exec_context\nCALL exec32_delete\nJP C,failed\nno_exec_context:\nNOP`;
export function compile(source,{before='',inspect=()=>undefined,...options}={}){
 const f=fixture(source,before+'\n'+body,{maxTstates:100_000_000,...options});
 f.machine.advance(f.machine.options.maxTstates,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);
 assert.equal(f.machine.done,false,JSON.stringify(f.machine.result()));
 const compileError=f.memory.read(0xE820),runtimeError=f.memory.read(0xE821),unit=record(f,'U32_NAMESPACE',storedId(f,0xE800),64),entry=u32(unit,32),root=u32(unit,36),nodes=[];
 if(!compileError){let id=entry;const visited=new Set();while(id&&!visited.has(id)){visited.add(id);assert.ok(nodes.length<100);const op=record(f,'O32_NAMESPACE',id);nodes.push({id,kind:op[0]|op[1]<<8,bytes:op});id=u32(op,4);}}
 const observed=inspect(f,{unit,nodes,entry,root,compileError,runtimeError});const output=Buffer.from(f.machine.stdout).toString();run(f);return {f,output,compileError,runtimeError,nodes,root,observed};
}
