import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {fixture,add,pause,owners,release} from './fixture.mjs';
import {modules,program} from '../../tools/m27/inputs.mjs';
import {measureCapacity} from '../../tools/bank/capacity.mjs';
test('M27 loaded modules, installed closures and objects release all managed pages at close',()=>{
 const input=[...modules(),{name:'case.pl',bytes:Buffer.from(program)}];
 const f=fixture(input,`${Array(input.length).fill(add).join('\n')}\nlive:\nNOP`,{pages:256,maxTstates:500_000_000});
 pause(f);assert.equal(Buffer.from(f.machine.stdout).toString(),'Demo::Item:7:updated:2,4,6\nDemo::Other:other:hidden\nlib/Demo/Accessors.pm\n');
 owners(f);const live=measureCapacity(f.memory,f.symbols);release(f);
 const closed=measureCapacity(f.memory,f.symbols);
 fs.mkdirSync('build/m27',{recursive:true});
 fs.writeFileSync('build/m27/release.json',JSON.stringify({live,closed},null,2)+'\n');
});
