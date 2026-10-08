import test from 'node:test';
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {fixture,add,pause,owners,root,release,readU32} from './fixture.mjs';

test('M23 package identities, our references and captured lexicals outlive their source units',()=>{
 const sources=[
  'package A;our $n=10;my $x=1;sub value{$n+$x} $main::old=\\&value;$main::closure=sub{++$x};',
  'package B;our $n=20;sub value{$n}print A::value(),":",value(),":";package A;sub value{99}',
  'print $old->(),":",$closure->(),":",A::value(),":",B::value(),":",$A::n;'
 ];
 const f=fixture(sources,`${add}\nfirst:\nNOP\n${add}\nsecond:\nNOP\n${add}\nlive:\nNOP`);
 pause(f,'FIRST');let v=owners(f);const unit=root(f,'M32_UNIT');assert.equal(readU32(v.get('U32',unit),24),0);
 const names=[...v.all.get('B32').values()].map(r=>Buffer.from(v.buffer(readU32(r.bytes))).toString());assert(names.includes('$A::n'));
 const oldOps=v.vector(readU32(v.get('U32',unit),4)).map(b=>readU32(b)).filter(Boolean).map(id=>[id,v.get('O32',id)]);
 pause(f,'SECOND');owners(f);pause(f);v=owners(f);
 for(const [id,bytes] of oldOps)assert.deepEqual(v.get('O32',id),bytes);
 for(const {bytes} of v.all.get('U32').values())assert.equal(readU32(bytes,24),0);
 const expected=execFileSync('build/m0/reference/perl-5.44.0/perl',['-e','for(@ARGV){eval $_;die $@ if $@}',...sources],{encoding:'utf8'});
 assert.equal(expected,'99:20:11:2:99:20:10');assert.equal(Buffer.from(f.machine.stdout).toString(),expected);
 release(f);
});

test('each additional unit starts in main while globals remain shared by qualified name',()=>{
 const f=fixture(['package A;$x=7;','print __PACKAGE__,defined $x,$A::x;package B;$x=8;','print __PACKAGE__,$A::x,$B::x;'],`${add}\n${add}\n${add}\nlive:\nNOP`);
 pause(f);owners(f);assert.equal(Buffer.from(f.machine.stdout).toString(),'main7main78');release(f);
});
