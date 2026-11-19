import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

const cases = [
  ['quotes', String.raw`my$x='byteorder="1234"';$x=~s/(byteorder=)(['"]).*?\2/$1$2new$2/;print $x;`],
  ['branches', String.raw`for my$x ("aa","ab","abab","abcabc","a"){print $x=~/^(a|ab|abc)\1$/?"Y":"N"}`],
  ['unmatched-empty', String.raw`for my$x ("","a","b"){print $x=~/^(a)?\1$/?"Y":"N";print $x=~/^(a*)\1$/?"Y":"N"}`],
  ['repeat', String.raw`for my$x ("aba","abb","abab"){print $x=~/^(a|b)+\1$/?"Y":"N"}`],
  ['nested', String.raw`print "abcabcabc"=~/^((abc)\2)\2$/?"Y":"N";`],
  ['ascii-fold', String.raw`for my$x ("abAB","Abba","ababc"){print $x=~/^(ab)\1$/i?"Y":"N"}`],
  ['unicode', String.raw`my$x=chr(0x100).chr(0x100);print $x=~/^(.)\1$/?"Y":"N";`],
  ['unicode-fold', String.raw`for my$x (chr(0xdf)."ss","ss".chr(0xdf),chr(0xdf)."s",chr(0x100).chr(0x101)){print $x=~/^(.+)\1$/i?"Y":"N"}`],
  ['capture-9', String.raw`print "abcdefghiia"=~/^(a)(b)(c)(d)(e)(f)(g)(h)(i)\9\1$/?"Y":"N";`],
];
for (const [name,code] of cases) test('M59 regex backreference '+name, async()=>{
  const p=reference('m59-ref-'+name,code);
  const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});
  const r=run(a);
  assert.equal(r.stdout,p.stdout,r.stderr);
  assert.equal(r.stderr,p.stderr);
  assert.equal(r.exitCode===0,p.status===0);
  assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
