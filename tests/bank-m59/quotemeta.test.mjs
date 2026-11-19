import test from 'node:test';import assert from 'node:assert/strict';
import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';
import{reference}from'../../tools/m41/reference.mjs';import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
const cases=[
 ['builtin',String.raw`print quotemeta("a.b [c] _9 \\ !" );`],
 ['default',String.raw`$_="a.b";print quotemeta(),":",quotemeta;`],
 ['precedence',String.raw`print quotemeta "a.b",":","c.d";`],
 ['core',String.raw`print CORE::quotemeta("a.b");`],
 ['empty',String.raw`my$x="";utf8::upgrade($x);my$y=quotemeta($x);print utf8::is_utf8($y)?1:0,":",length($y);`],
 ['nul',String.raw`print unpack("H*",quotemeta(chr(0)."a\n"));`],
 ['byte',String.raw`print unpack("H*",quotemeta(chr(0xe9).chr(0xa0)));`],
 ['unicode',String.raw`my$x=chr(0xe9).chr(0x100).chr(0x300).chr(0x200b).chr(0x1f600);my$r=quotemeta$x;while(length$r){print ord($r),":";substr($r,0,1)="";}`],
 ['bytes',String.raw`BEGIN{$^H|=8}my$x=chr(0x100);print unpack("H*",quotemeta$x);`],
 ['undef','BEGIN{${^WARNING_BITS}="U"x21}my$x;print quotemeta($x);'],
 ['hook','BEGIN{${^WARNING_BITS}="U"x21}$SIG{__WARN__}=sub{die "hook\\n"};eval{my$x;my$r=quotemeta($x)};print $@;'],
 ['literal',String.raw`print "a\Qx.y\Ez";`],
 ['variable',String.raw`my$x="a.b";print "start:\Q$x\E:end";`],
 ['end',String.raw`my$x="a.b";print "\Q$x",":end";`],
 ['nested',String.raw`print "a\Qx.y\Qz.w\Eend\E";`],
 ['array',String.raw`my@a=("a.b","c+d");print "\Q@a\E";`],
 ['element',String.raw`my@a=("a.b");my%h=(a=>"c+d");print "\Q$a[0]:$h{a}\E";`],
 ['nested-element',String.raw`my%h=("a.b"=>"c.d");print "\Q$h{qq(a.b)}\E";`],
 ['escape',String.raw`print unpack("H*","\Qfoo\tbar\E");`],
 ['single',String.raw`print '\Qa.b\E';`],
 ['qq',String.raw`my$x="a.b";print qq[\Q$x\E];`],
 ['regex',String.raw`my$x="a.b";print "a.b"=~/^\Q$x\E$/?1:0,":","axb"=~/^\Q$x\E$/?1:0;`],
 ['regex-end',String.raw`my$x="a.b";print "a.b"=~/\Q$x/?1:0;`],
 ['regex-escape',String.raw`print '\s\t'=~/\Q\s\t/?1:0;`],
 ['substitute',String.raw`my$x="a.b";my$s="a.b a.b";$s=~s/\Q$x\E/\Q$x\E/g;print $s;`],
 ['eval-roundtrip',String.raw`my$x=".\0\n\\\"";my$q="\"\Q$x\E\"";my$y=eval $q;print unpack("H*",$y),":",$@;`],
 ['page',String.raw`my$x=("."x4096);my$r=quotemeta$x;print length$r,":",substr($r,-4);`],
];
for(const[name,code]of cases)test('M59 quotemeta '+name,async()=>{
 const p=reference('m59-quotemeta-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:250000000}),r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
