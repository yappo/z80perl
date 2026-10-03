import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {execFileSync} from 'node:child_process';
import {createBankMachine} from '../../tools/bank/run.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const image=JSON.parse(fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json'));
const perl=source=>execFileSync('build/m0/reference/perl-5.44.0/perl',['-Ibuild/m0/reference/perl-5.44.0/lib','-e',source]);
const check=source=>{
 const m=createBankMachine(image,source,{name:'case.pl',maxTstates:400_000_000,traceLimit:0}).run();
 assert.equal(m.fault,null);assert.equal(m.termination,'normal');assert.equal(m.exitCode,0);
 assert.deepEqual(Buffer.from(m.stdout),perl(source));assert.deepEqual(m.stderr,[]);
 assert.deepEqual(checkBankOwnership(m.memory,image.kernel.symbols,{machineRoots:true}).problems,[]);
 assert.equal(m.memory.mapping[6],6);assert.equal(m.memory.mapping[8],8);
};
for(const length of [15,16,17,255,256,257,4095,4096,4097,65535,65536,65537])test(`quoted PV preserves every byte across prefix, chunk and source-page boundaries (${length})`,()=>{
 check(`print '${'a'.repeat(length)}';`);
});
for(const length of [255,4095])test(`bulk quote scanning stops at interpolation, escaping, paired delimiters and a newline (${length})`,()=>{
 const text='b'.repeat(length);
 check(`my $x=7; print "${text}$x\\n${text}\\\\${text}"; print q{${text}{${text}}${text}}; print '${text}\\'${text}';`);
});

for(const nameLength of [1,254])for(const commentLength of [7,4097])test(`comments preserve unfinished name storage (${nameLength}, ${commentLength})`,()=>{
 const name='n'.repeat(nameLength),comment='#'+'c'.repeat(commentLength)+'\n';
 check(`my $${name} ${comment} = 7;print($${name} ${comment}, ":");my %h=(foo ${comment} => 3);print $h{foo};`);
});
test('lexer token state remains separate from source scanning scratch',()=>{
 const s=image.kernel.symbols;
 assert(s.CC32_LEX_SPILLED<s.STREAM32_START||s.CC32_LEX_SPILLED>s.STREAM32_KIND);
});
