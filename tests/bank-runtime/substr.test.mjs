import test from 'node:test';
import assert from 'node:assert/strict';
import {program,run,constant,output,perl,load,save,set} from './fixture.mjs';
const text=f=>Buffer.from(f.machine.stdout).toString();
const lit=v=>v===null?'undef':typeof v==='number'?String(v):JSON.stringify(v);
const call=values=>[...values.map((_,i)=>constant(i)),{kind:90,operand:values.length}];
const print=[{kind:2,operand:1},{kind:29}];
for(const values of [
 ['abcdef',0],['abcdef',1],['abcdef',-2],['abcdef',6],['abcdef',7],['abcdef',-7],
 ['abcdef',1,2],['abcdef',-3,2],['abcdef',0,-1],['abcdef',2,-1],['abcdef',-9,5],['abcdef',-9,2],
 ['abcdef',1,0],['abcdef',1,null],['abcdef',null,2],['abcdef',3,-9],['abcdef',-3,-9],
 ['',0],['',-1],['',-1,0],[null,0],[12345,1,3],['abcdef',0,32767],['abcdef',-32768,32767]
])test(`SUBSTR read follows fixed Perl for ${JSON.stringify(values)}`,()=>{
 const f=program(values,[...call(values),{kind:62},{kind:39},...print,...output]);run(f);
 assert.equal(text(f),perl('my $r=substr('+values.map(lit).join(',')+');print defined($r),$r;'));
});

for(const [offset,count,replacement] of [[0,0,'X'],[0,2,'XYZ'],[1,2,''],[-2,1,'X'],[-9,5,'Z'],[6,0,'X'],[2,-1,'Z'],[1,null,'X'],[1,2,null],[1,2,99]])test(`four-argument SUBSTR returns the old slice and changes its scalar (${offset},${count},${replacement})`,()=>{
 const values=['abcdef',offset,count,replacement];
 const f=program(values,[constant(0),{kind:5,binding:0,flags:1},{kind:3,binding:0},constant(1),constant(2),constant(3),{kind:90,operand:4},...print,{kind:3,binding:0},...output],{bindingRows:[{name:'$s'}]});run(f);
 assert.equal(text(f),perl('my $s="abcdef";print substr($s,'+[offset,count,replacement].map(lit).join(',')+');print $s;'));
});

test('substr replacement preserves a separate scalar sharing the original PV and returns a frozen old slice',()=>{
 const f=program(['abcdef',1,2,'XYZ'],[constant(0),{kind:5,binding:0,flags:1},{kind:3,binding:0},{kind:5,binding:1,flags:1},{kind:3,binding:0},constant(1),constant(2),constant(3),{kind:90,operand:4},{kind:5,binding:2,flags:1},{kind:3,binding:0},...print,{kind:3,binding:1},...print,{kind:3,binding:2},...output],{bindingRows:[{name:'$s'},{name:'$copy'},{name:'$old'}]});run(f);
 assert.equal(text(f),perl('my $s="abcdef";my $copy=$s;my $old=substr($s,1,2,"XYZ");print $s,$copy,$old;'));
});

for(const [length,offset,count] of [[4097,-2,2],[65535,-1,1],[65536,-1,1],[65537,-2,2],[65537,32767,32767],[65537,0,undefined],[65537,0,-32768]])test(`SUBSTR ${length}/${offset}/${count} clips against the full source length`,()=>{
 const values=[{length,byte:65,tailByte:90},offset,...(count===undefined?[]:[count])];const f=program(values,[...call(values),...output]);run(f);
 assert.equal(text(f),perl(`my $s="A" x ${length-1} . "Z";print substr($s,${offset}${count===undefined?'':','+count});`));
});

test('a replacement crossing 64 KiB retains the full old suffix and new buffer length',()=>{
 const values=[{length:65537,byte:65,tailByte:90},-2,2,'XYZ'];
 const f=program(values,[constant(0),{kind:5,binding:0,flags:1},{kind:3,binding:0},constant(1),constant(2),constant(3),{kind:90,operand:4},...print,{kind:3,binding:0},...output],{bindingRows:[{name:'$s'}],pages:256});run(f);assert.equal(text(f),'AZ'+'A'.repeat(65535)+'XYZ');
});

for(const values of [['abc',4,1,'X'],['abc',-9,1,'X']])test(`wholly outside replacement fails and frees its temporary strings: ${JSON.stringify(values)}`,()=>{
 const f=program(values,[constant(0),{kind:5,binding:0,flags:1},{kind:3,binding:0},constant(1),constant(2),constant(3),{kind:90,operand:4}],{bindingRows:[{name:'$s'}]});run(f,19);
});

test('a readonly literal cannot be a replacement destination',()=>{const values=['abc',0,1,'X'];const f=program(values,call(values));run(f,10);});
for(const values of [['abc','1'],['abc',0,'2']])test(`SUBSTR numeric positions reject PV conversion: ${JSON.stringify(values)}`,()=>{const f=program(values,call(values));run(f,9);});
for(const count of [0,1,5,256,65538])test(`SUBSTR rejects arity ${count}`,()=>{const f=program([],[{kind:90,operand:count}]);run(f,16);});

test('failure allocating a substring snapshot releases its converted source and preserves arguments',()=>{const values=['abc',1,1];const f=program(values,call(values),{before:set('V32_NAMESPACE+4',0xFFFFFFFF)});run(f,7);});
