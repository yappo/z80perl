import test from 'node:test';import assert from 'node:assert/strict';
import {fixture,add,call,pause,owners,release} from '../bank-b5/fixture.mjs';
import {load,save} from '../bank-runtime/fixture.mjs';
const args=0x4F00,method=0x4F04,result=0x4F08;
const body=`${add}
${call('av32_new')}
${save(args)}
LD A,65
LD (S32_BYTES),A
LD HL,1
LD (S32_LOCAL_LENGTH),HL
${call('scalar32_local_pv')}
LD (A32_VALUE),HL
LD (A32_VALUE+2),DE
PUSH DE
PUSH HL
LD HL,0
LD (A32_INDEX),HL
LD (A32_INDEX+2),HL
${load(args)}
CALL av32_set
POP HL
POP DE
JP C,failed
${call('sv32_release')}
LD HL,fetch_name
LD DE,S32_BYTES
LD BC,5
LDIR
LD HL,5
LD (S32_LOCAL_LENGTH),HL
${call('scalar32_local_pv')}
${save(method)}
${load(args)}
LD (CB59_ARGS),HL
LD (CB59_ARGS+2),DE
${load(method)}
LD (CB59_METHOD),HL
LD (CB59_METHOD+2),DE
${call('callback59_method')}
${save(result)}
called: NOP
LD A,0xF0
LD (S32_PORT),A
${call('scalar32_print')}
${load(result)}
${call('sv32_release')}
${load(method)}
${call('sv32_release')}
${load(args)}
${call('sv32_release')}
JP live
fetch_name: DB "FETCH"
live: NOP`;
for(const[name,code,out]of[
 ['scalar','package A;sub FETCH { return 42; }','42'],
 ['arguments','package A;sub FETCH { return $_[0].":".(wantarray?"L":"S"); }','A:S'],
 ['autoload','package A;sub AUTOLOAD {return $AUTOLOAD;}','A::FETCH'],
 ['nested-call','package A;sub value {7}sub FETCH {return value();}','7'],
])test('M59 synchronous method '+name,()=>{const f=fixture([code],body,{pages:128,maxTstates:200000000});pause(f);assert.equal(Buffer.from(f.machine.stdout).toString(),out);owners(f);release(f);});
