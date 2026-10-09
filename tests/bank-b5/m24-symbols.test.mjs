import test from 'node:test';
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {fixture,add,pause,owners,root,release,readU32} from './fixture.mjs';

test('M24 registered CODE and prior CODE references survive source release and later registration',()=>{
 const sources=[
  'package A;our $n=1;my $v=10;*{"A::f"}=sub{$n+$v};$main::old=\\&A::f;',
  'package A;{local $n=2;print f(),":";}*{"A::f"}=sub{99};',
  'print A::f(),":",$old->(),":",$A::n;'
 ];
 const f=fixture(sources,`${add}\nfirst:\nNOP\n${add}\nsecond:\nNOP\n${add}\nlive:\nNOP`);
 pause(f,'FIRST');owners(f);pause(f,'SECOND');owners(f);pause(f);const v=owners(f);
 for(const {bytes} of v.all.get('U32').values())assert.equal(readU32(bytes,24),0);
 const expected=execFileSync('build/m0/reference/perl-5.44.0/perl',['-e','for(@ARGV){eval $_;die $@ if $@}',...sources],{encoding:'utf8'});
 assert.equal(expected,'12:99:11:1');assert.equal(Buffer.from(f.machine.stdout).toString(),expected);release(f);
});
