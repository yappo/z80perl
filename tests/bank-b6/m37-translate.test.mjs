import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m37/reference.mjs';
const cases=[
 ['no-match-position','my $s="aa";$s =~ /a/g;$s =~ tr/b/X/;print defined(pos($s))?pos($s):-1;'],
 ['undef','my $s;$s =~ tr/a/X/;print defined($s)?1:0;'],

 ['default-copy','$_="abc";print tr/a/X/r,":",$_;'],
 ['identity-readonly','print("abc" =~ tr/a/a/);'],
 ['no-actual-change','my $s="aa";$s =~ /a/g;$s =~ tr/ab/aX/;print defined(pos($s))?pos($s):-1;'],

 ['target-substr','my $s="abc";substr($s,1,1) =~ tr/b/X/;print $s;'],
 ['readonly-no-match','sub f{$_[0] =~ tr/z/X/}eval{f("abc")};print length($@)>0?1:0;'],
 ['readonly','sub f{$_[0] =~ tr/a/X/}eval{f("abc")};print length($@)>0?1:0;'],
 ['negative','my $s="aa";print "<",($s !~ tr/a/X/),">",$s;'],
 ['negative-no-match','my $s="aa";print "<",($s !~ tr/z/X/),">",$s;'],
 ['escaped-hyphen',String.raw`my $s="a-b";$s =~ tr/\-a/XY/;print $s;`],
 ['trailing-hyphen','my $s="a-b";$s =~ tr/a-/XY/;print $s;'],
 ['single-quote-range',String.raw`my $s="a-bz";$s =~ tr'a-z'XYZ';print $s;`],
 ['empty-replacement-squeeze','my $s="aaabb";print(($s =~ tr/ab//s),":",$s);'],
 ['identity-position','my $s="aaa";$s =~ /a/g;$s =~ tr/a/a/;print defined(pos($s))?pos($s):-1;'],
 ['empty-search-complement','my $s="abc";$s =~ tr//X/c;print $s;'],
 ['range-255',String.raw`my $s="\xFE\xFF";$s =~ tr/\xFE-\xFF/XY/;print $s;`],

 ['simple','my $s="aba";print(($s =~ tr/a/X/),":",$s);'],
 ['range','my $s="abcXYZ";print(($s =~ tr/a-z/A-Z/),":",$s);'],
 ['short','my $s="abcabc";$s =~ tr/abc/XY/;print $s;'],
 ['delete','my $s="abcabc";print(($s =~ tr/abc/X/d),":",$s);'],
 ['identity','my $s="aabcc";print(($s =~ tr/ac//),":",$s);'],
 ['squeeze','my $s="aaabbbacc";print(($s =~ tr/ab/X/s),":",$s);'],
 ['delete-squeeze','my $s="ababa";print(($s =~ tr/ab/X/ds),":",$s);'],
 ['complement','my $s="a1b2";print(($s =~ tr/a-z/_/c),":",$s);'],
 ['complement-delete','my $s="a1b2";print(($s =~ tr/a-z//cd),":",$s);'],
 ['copy','my $s="aba";print(($s =~ tr/a/X/r),":",$s);'],
 ['constant-copy','print("aba" =~ tr/a/X/r);'],
 ['default','$_="aba";tr/a/X/;print $_;'],
 ['y','my $s="aba";$s =~ y/a/X/;print $s;'],
 ['duplicates','my $s="abc";$s =~ tr/aabc/XYZQ/;print $s;'],
 ['no-interpolation','my $s=q{$a@b};$s =~ tr/$@/XY/;print $s;'],
 ['escapes',String.raw`my $s="a\n\t";$s =~ tr/\n\t/XY/;print $s;`],
 ['hex',String.raw`my $s="abc";$s =~ tr/\x61-\x{63}/XYZ/;print $s;`],
 ['octal',String.raw`my $s="abc";$s =~ tr/\141-\143/XYZ/;print $s;`],
 ['quoted',String.raw`my $s="a-b";$s =~ tr'a-z'XYZ;print $s;`.replace('XYZ;','XYZ\';')],
 ['delimiters','my $s="abc";$s =~ tr{a-c}[X-Z];print $s;'],
 ['empty','my $s="";print(($s =~ tr/a/X/),":",$s);'],
 ['no-search','my $s="abc";print(($s =~ tr///),":",$s);'],
 ['alias','sub f{$_[0] =~ tr/a/X/}my $s="aba";print f($s),":",$s;'],
];
for(const [name,code] of cases)test('M37 translate '+name,async()=>{
 const ref=reference('translate-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const session=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180_000_000});const r=run(session);
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,phase:r.phase,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(session.memory,s,{machineRoots:true}).problems,[]);
});
