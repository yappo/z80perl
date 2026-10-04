import test from 'node:test';
import assert from 'node:assert/strict';
import {program,run,constant,output,perl} from './fixture.mjs';
const print=[{kind:2,operand:1},{kind:29}];
const read=b=>({kind:3,binding:b});
const assign=b=>({kind:5,binding:b,flags:1});
const discard={kind:29};
const alias=(offset=1,length=2)=>[read(0),constant(offset),...(length===null?[]:[constant(length)]),{kind:90,flags:1,operand:length===null?2:3}];
const lit=v=>v===null?'undef':typeof v==='number'?String(v):JSON.stringify(v);
const opts={bindingRows:[{name:'$s'},{name:'$r'},{name:'$copy'}]};
const text=f=>Buffer.from(f.machine.stdout).toString();
for(const [off,len,repl] of [[0,1,'X'],[1,2,'XYZ'],[-2,1,'X'],[2,-1,''],[-9,5,'X'],[6,0,'X'],[0,null,'X'],[1,0,''],[1,2,99],[1,2,null]])test(`persistent substr updates its target and range (${off}, ${len}, ${repl})`,()=>{
 const f=program(['abcdef',off,len,repl],[constant(0),assign(0),...alias(),{kind:79},assign(1),read(1),{kind:76},constant(3),{kind:57,flags:1},discard,read(0),...print,read(1),{kind:76},...output],opts);
 run(f);assert.equal(text(f),perl(`my $s="abcdef";my $r=\\substr($s,${lit(off)},${lit(len)});$$r=${lit(repl)};print $s,$$r;`));
});

test('a substring reference reports LVALUE and rereads externally changed storage',()=>{
 const f=program(['abcdef',1,2,'XYZ'],[constant(0),assign(0),...alias(),{kind:79},assign(1),read(1),{kind:82},...print,read(1),{kind:76},...print,constant(3),{kind:6,binding:0},read(1),{kind:76},...output],opts);
 run(f);assert.equal(text(f),perl('my $s="abcdef";my $r=\\substr($s,1,2);print ref($r),$$r;$s="XYZ";print $$r;'));
});

test('negative-origin zero remains a numeric zero offset on later reads and writes',()=>{
 const f=program(['abc',-1,1,'','X','[',']'],[constant(0),assign(0),...alias(),{kind:79},assign(1),read(1),{kind:76},constant(3),{kind:57,flags:1},discard,...[0,1].flatMap(b=>[constant(5),...print,read(b),...(b?[{kind:76}]:[]),...print,constant(6),...print]),read(1),{kind:76},constant(4),{kind:57,flags:1},discard,...[0,1].flatMap(b=>[constant(5),...print,read(b),...(b?[{kind:76}]:[]),...print,constant(6),...print]),{kind:24}],opts);
 run(f);assert.equal(text(f),perl('my $s="abc";my $r=\\substr($s,-1,1);$$r="";print "[$s][$$r]";$$r="X";print "[$s][$$r]";'));
});

test('omitted substring length keeps following the end after replacement',()=>{
 const f=program(['abcdef',2,'X','abcdefghijkl'],[constant(0),assign(0),...alias(1,null),{kind:79},assign(1),read(1),{kind:76},constant(2),{kind:57,flags:1},discard,read(0),...print,read(1),{kind:76},...print,constant(3),{kind:6,binding:0},read(1),{kind:76},...output],opts);
 run(f);assert.equal(text(f),perl('my $s="abcdef";my $r=\\substr($s,2);$$r="X";print $s,$$r;$s="abcdefghijkl";print $$r;'));
});

test('copying a substring value preserves a snapshot rather than its update target',()=>{
 const f=program(['abcdef',1,2,'X'],[constant(0),assign(0),...alias(),assign(2),...alias(),constant(3),{kind:57,flags:1},discard,read(0),...print,read(2),...output],opts);
 run(f);assert.equal(text(f),perl('my $s="abcdef";my $copy=substr($s,1,2);substr($s,1,2)="X";print $s,$copy;'));
});

test('nested substring writes propagate through both retained update targets',()=>{
 const f=program(['abcdefgh',1,5,2,'XYZ'],[constant(0),assign(0),...alias(),{kind:79},assign(1),read(1),{kind:76},constant(3),constant(3),{kind:90,flags:1,operand:3},{kind:79},assign(2),read(2),{kind:76},constant(4),{kind:57,flags:1},discard,read(0),...print,read(1),{kind:76},...print,read(2),{kind:76},...output],opts);
 run(f);assert.equal(text(f),perl('my $s="abcdefgh";my $r=\\substr($s,1,5);my $copy=\\substr($$r,2,2);$$copy="XYZ";print $s,$$r,$$copy;'));
});

for(const off of [4,-9])test(`outside substring alias ${off} can be constructed and read as undef`,()=>{
 const f=program(['abc',off,1],[constant(0),assign(0),...alias(),{kind:79},assign(1),read(1),{kind:76},{kind:39},...output],opts);run(f);assert.equal(text(f),perl(`my $s="abc";my $r=\\substr($s,${off},1);print defined $$r;`));
});
for(const off of [4,-9])test(`outside substring alias ${off} fails on write and releases owners`,()=>{
 const f=program(['abc',off,1,'X'],[constant(0),assign(0),...alias(),constant(3),{kind:57,flags:1}],opts);run(f,19);
});
test('readonly substring target fails on write after freeing intermediate PVs',()=>{
 const f=program(['abc',0,1,'X'],[constant(0),constant(1),constant(2),{kind:90,flags:1,operand:3},constant(3),{kind:57,flags:1}]);run(f,10);
});
test('lvalue substr rejects an impossible four-argument flag combination',()=>{const f=program(['abc',0,1,'X'],[...[0,1,2,3].map(constant),{kind:90,flags:1,operand:4}]);run(f,16);});

for(const type of ['array','hash'])test(`substring of a missing ${type} element reads without creation and materializes on write`,()=>{
 const array=type==='array',container=array?55:71,element=array?51:70,count=array?50:69,key=array?2:'x';
 const f=program([key,0,1,'X'],[{kind:container,binding:0,flags:4},discard,constant(0),{kind:element,binding:0,flags:2},constant(1),constant(2),{kind:90,flags:1,operand:3},{kind:79},assign(1),{kind:count,binding:0},...print,read(1),{kind:76},...print,{kind:count,binding:0},...print,read(1),{kind:76},constant(3),{kind:57,flags:1},discard,{kind:count,binding:0},...print,constant(0),{kind:element,binding:0},...output],{bindingRows:[{name:array?'@a':'%a',flags:array?2:4},{name:'$r'}]});
 run(f);assert.equal(text(f),perl(array?'my @a;my $r=\\substr($a[2],0,1);print scalar(@a),$$r,scalar(@a);$$r="X";print scalar(@a),$a[2];':'my %a;my $r=\\substr($a{x},0,1);print scalar(%a),$$r,scalar(%a);$$r="X";print scalar(%a),$a{x};'));
});

test('a substring target survives lexical scope exit through its reference',()=>{
 const f=program(['abcdef',1,2,'XYZ'],[{kind:5,binding:1},{kind:15,operand:1},constant(0),assign(0),...alias(),{kind:79},{kind:6,binding:1},{kind:16},read(1),{kind:76},...print,read(1),{kind:76},constant(3),{kind:57,flags:1},discard,read(1),{kind:76},...output],{bindingRows:[{name:'$s',scope:1},{name:'$r'}]});run(f);assert.equal(text(f),perl('my $r;{my $s="abcdef";$r=\\substr($s,1,2);}print $$r;$$r="XYZ";print $$r;'));
});

test('four-argument substr can replace part of a retained substring target',()=>{
 const f=program(['abcdef',1,3,0,2,'XYZ'],[constant(0),assign(0),...alias(),{kind:79},assign(1),read(1),{kind:76},constant(3),constant(4),constant(5),{kind:90,operand:4},...print,read(0),...print,read(1),{kind:76},...output],opts);run(f);assert.equal(text(f),perl('my $s="abcdef";my $r=\\substr($s,1,3);print substr($$r,0,2,"XYZ"),$s,$$r;'));
});

test('substring replacement snapshots another alias before changing their shared scalar',()=>{
 const f=program(['abcdef',1,2,3],[constant(0),assign(0),...alias(),read(0),constant(3),constant(2),{kind:90,flags:1,operand:3},{kind:57,flags:1},discard,read(0),...output],opts);run(f);assert.equal(text(f),perl('my $s="abcdef";substr($s,1,2)=substr($s,3,2);print $s;'));
});

for(const offset of [1,-2])test(`replacing a persistent range with 65537 bytes updates full-width metadata (offset ${offset})`,()=>{
 const f=program(['abcd',offset,1,{length:65537,byte:88},'Z'],[constant(0),assign(0),...alias(),{kind:79},assign(1),read(1),{kind:76},constant(3),{kind:57,flags:1},discard,read(1),{kind:76},...print,read(1),{kind:76},constant(4),{kind:57,flags:1},discard,read(0),...print,read(1),{kind:76},...output],{...opts,pages:256});run(f);assert.equal(text(f),perl(`my $s="abcd";my $r=\\substr($s,${offset},1);$$r="X" x 65537;print $$r;$$r="Z";print $s,$$r;`));
});
