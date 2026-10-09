import test from 'node:test';
import assert from 'node:assert/strict';
import {fixture,add,pause,owners,release} from './fixture.mjs';
import {spawnSync} from 'node:child_process';
for(const length of [4095,4096,4097,65537])test(`M26 POD preserves code after ${length} documentation bytes`,()=>{
 const source='print 1;\n=head1 Title\n'+'x'.repeat(length)+'\n=cut\nprint 2;';
 const ref=spawnSync('build/m0/reference/perl-5.44.0/perl',['-e',source],{encoding:'utf8'});
 assert.equal(ref.status,0,ref.stderr);
 const f=fixture([source],add+'\nlive:\nNOP',{pages:256,maxTstates:500_000_000});pause(f);owners(f);
 assert.equal(Buffer.from(f.machine.stdout).toString(),ref.stdout);release(f);
});
test('M26 __END__ state belongs to its compilation unit',()=>{
 const f=fixture(['print 1; __END__ ignored','print 2;'],add+'\n'+add+'\nlive:\nNOP');pause(f);owners(f);
 assert.equal(Buffer.from(f.machine.stdout).toString(),'12');release(f);
});

 test('M26 POD works with a spilled parser stack and preserves following scope',()=>{
 const source='{'.repeat(30)+'\n=head1 Deep\ntext\n=cut\nprint 1;'+'}'.repeat(30)+'print 2;';
 const ref=spawnSync('build/m0/reference/perl-5.44.0/perl',['-e',source],{encoding:'utf8'});assert.equal(ref.status,0,ref.stderr);
 const f=fixture([source],add+'\nlive:\nNOP',{pages:256,maxTstates:500_000_000});pause(f);owners(f);
 assert.equal(Buffer.from(f.machine.stdout).toString(),ref.stdout);release(f);
 });
