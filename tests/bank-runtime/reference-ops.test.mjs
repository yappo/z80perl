import test from 'node:test';
import assert from 'node:assert/strict';
import {record,buffer,u32,storedId} from '../bank-b4/inspect.mjs';
import {program,run,constant,output,perl,load,save,set} from './fixture.mjs';
const op=(kind,flags=0)=>({kind,flags});
const b=(kind,binding=0,flags=0)=>({kind,binding,flags});
const mark=op(53),drop=op(29),print=[op(2),drop];print[0].operand=1;
const ref=op(82),rv=op(79),sv=op(76),av=op(77,1),hv=op(78,1);
const read=i=>b(3,i),slot=i=>b(56,i),declare=(i,flags=1)=>b(5,i,flags);
const assign=(i,ids,fresh=true)=>[mark,...ids.map(constant),op(59),mark,b(55,i,fresh?4:0),op(58),drop];
const anon=(kind,ids)=>[mark,...ids.map(constant),op(kind)];
const stdout=f=>Buffer.from(f.machine.stdout).toString();
const check=(values,rows,source,names=['$x','$r'],settings={})=>{const f=program(values,rows,{bindingRows:names.map(name=>({name,...(name.startsWith('@')?{flags:2}:name.startsWith('%')?{flags:4}:{})})),...settings});run(f);assert.equal(stdout(f),perl(source));return f;};
const live=f=>{f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,f.machine.fault);};

for(const highIds of [false,true])test(`a scalar reference updates its original storage and keeps full managed IDs (high=${highIds})`,()=>{
  check([3,4],[constant(0),declare(0),slot(0),rv,declare(1),read(1),sv,...print,constant(1),read(1),sv,op(57),drop,read(0),...print,read(1),ref,...output],
    'my $x=3;my $r=\\$x;print $$r;$$r=4;print $x,ref $r;',undefined,{highIds});
});

test('RV copies share an anonymous array while copied scalar elements remain independent',()=>{
  check([1,0,9],[constant(0),declare(0),mark,read(0),op(80),declare(1),read(1),declare(2),constant(2),read(2),av,constant(1),op(83,1),op(57),drop,read(1),av,constant(1),op(83),...print,read(0),...print,read(1),ref,...output],
    'my $x=1;my $r=[$x];my $s=$r;$s->[0]=9;print $r->[0],$x,ref $r;',['$x','$r','$s']);
});

test('anonymous hash copies its values and shares nested references',()=>{
  check(['x',3,4],[constant(1),declare(0),mark,constant(0),read(0),op(81),declare(1),read(1),declare(2),constant(2),read(2),hv,constant(0),op(84,1),op(57),drop,read(1),hv,constant(0),op(84),...print,read(0),...print,read(1),ref,...output],
    'my $x=3;my $r={x=>$x};my $s=$r;$s->{x}=4;print $r->{x},$x,ref $r;',['$x','$r','$s']);
});

for(const kind of [80,81])test(`empty anonymous container OP ${kind} produces the appropriate reference and zero elements`,()=>{
  check([],[...anon(kind,[]),declare(0),read(0),ref,...print,read(0),op(kind===80?77:78),...output],`my $r=${kind===80?'[]':'{}'};print ref($r),scalar ${kind===80?'@':'%'}{$r};`,['$r']);
});

test('anonymous hashes retain the last duplicate key and initialize an odd final value as mutable undef',()=>{
  check(['x',3,4,'y',7],[...anon(81,[0,1,0,2,3]),declare(0),read(0),hv,constant(0),op(84),...print,read(0),hv,constant(3),op(86),...print,constant(4),read(0),hv,constant(3),op(84,1),op(57),drop,read(0),hv,constant(3),op(84),...output],
    'my $r={x=>3,x=>4,"y"};print $r->{x},exists $r->{y};$r->{y}=7;print $r->{y};',['$r']);
});

for(const [kind,label,source] of [[76,'SCALAR','defined $$r'],[77,'ARRAY','defined $r->[2]'],[78,'HASH','defined $r->{x}']])test(`reading through an undefined reference vivifies ${label} storage but no terminal element`,()=>{
  const follow=kind===76?[]:[constant(0),op(kind===77?83:84)];
  check([kind===77?2:'x'],[declare(0,0),slot(0),op(kind,kind===76?0:1),...follow,op(39),...print,read(0),ref,...print,...(kind===76?[]:[read(0),op(kind),...print]),op(24)],
    `my $r;print ${source},ref $r;${kind===76?'':`print scalar ${kind===77?'@':'%'}{$r};`}`,['$r']);
});

for(const kind of [77,78])for(const flags of [0,64])test(`whole-container read of undef (OP ${kind}, flags ${flags}) does not vivify`,()=>{
  const rows=flags?[mark,slot(0),op(kind,flags),op(2,16),drop]:[slot(0),op(kind),op(39),...print];
  check([],[declare(0,0),...rows,read(0),ref,...output],`my $r;${flags?`print ${kind===77?'@':'%'}{$r};`:`print defined scalar ${kind===77?'@':'%'}{$r};`}print ref $r;`,['$r']);
});

test('nested autovivification retains intermediate references and leaves the final array hole absent',()=>{
  check(['x',2],[declare(0,0),slot(0),hv,constant(0),op(84,1),av,constant(1),op(83),op(39),...print,read(0),ref,...print,read(0),hv,constant(0),op(84),ref,...print,read(0),hv,constant(0),op(84),op(77),...output],
    'my $r;print defined $r->{x}->[2],ref $r,ref $r->{x},scalar @{$r->{x}};',['$r']);
});

test('a reference to an array element survives replacement of the array contents',()=>{
  check([3,0,7],[...assign(0,[0]),constant(1),b(51,0,1),rv,declare(1),...assign(0,[2],false),read(1),sv,...print,constant(1),b(51),...output],
    'my @a=(3);my $r=\\$a[0];@a=(7);print $$r,$a[0];',['@a','$r']);
});

test('a reference to a deleted hash value retains the old value while a new value uses a new scalar',()=>{
  check(['x',3,7],[...anon(81,[0,1]),declare(0),read(0),hv,constant(0),op(84,1),rv,declare(1),read(0),hv,constant(0),op(87),drop,constant(2),read(0),hv,constant(0),op(84,1),op(57),drop,read(1),sv,...print,read(0),hv,constant(0),op(84),...output],
    'my $h={x=>3};my $r=\\$h->{x};delete $h->{x};$h->{x}=7;print $$r,$h->{x};',['$h','$r']);
});

test('reference formation materializes a deferred array hole and stops following the container',()=>{
  check([2,7],[b(55,0,4),drop,constant(0),b(51,0,2),rv,declare(1),b(50),...print,constant(1),read(1),sv,op(57),drop,constant(0),b(51),...output],
    'my @a;my $r=\\$a[2];print scalar @a;$$r=7;print $a[2];',['@a','$r']);
});

test('ref of a scalar reference follows changes to the scalar tag',()=>{
  check([3],[declare(0,0),slot(0),rv,declare(1),read(1),ref,...print,...anon(80,[]),b(6),read(1),ref,...print,constant(0),b(6),read(1),ref,...output],
    'my $x;my $r=\\$x;print ref $r;$x=[];print ref $r;$x=3;print ref $r;');
});

for(const kind of [77,78])test(`list dereference OP ${kind} enumerates contents with existing owners`,()=>{
  check(kind===77?[3,4]:['x',3],[...anon(kind===77?80:81,[0,1]),declare(0),mark,read(0),op(kind,64),op(2,16),drop,op(24)],
    kind===77?'my $r=[3,4];print @$r;':'my $r={x=>3};print %$r;',['$r']);
});

for(const [kind,mode,expected] of [[78,1,'x'],[78,2,'3']])test(`indirect hash enumeration supports mode ${mode}`,()=>{
  const f=program(['x',3],[...anon(81,[0,1]),declare(0),mark,read(0),{kind,flags:64,operand:mode},op(2,16),drop,op(24)],{bindingRows:[{name:'$r'}]});run(f);assert.equal(stdout(f),expected);
});

for(const [an,kind] of [[80,76],[81,76],[80,78],[81,77]])test(`a wrong referent tag from OP ${an} is rejected by OP ${kind}`,()=>{
  const f=program([],[...anon(an,[]),op(kind),drop]);run(f,9);
});

for(const value of [3,'x'])for(const kind of [76,77,78])test(`symbolic or numeric name reads an absent package slot (value ${value}, OP ${kind})`,()=>{
  const f=program([value],[constant(0),op(kind),drop]);run(f);
});

test('ref(nonref) retains the readonly canonical false attributes',()=>{
  const f=program([3],[constant(0),ref]);live(f);assert.equal(f.memory.read(0xE820),15);
  const ctx=record(f,'X32_NAMESPACE',storedId(f,0xE804)),avValue=record(f,'V32_NAMESPACE',u32(ctx,8)),v=record(f,'VC_NAMESPACE',u32(avValue,8));
  const result=record(f,'V32_NAMESPACE',u32(buffer(f,u32(v,8))));assert.equal(result[0],1);assert.equal(result[1],129);run(f,15);
});

test('a type-name returned by ref is a mutable scalar',()=>{
  check(['changed'],[...anon(80,[]),ref,constant(0),op(57,1),...output],'my $r=[];sub f{$_[0]="changed";print $_[0];}f(ref $r);',[]);
});

test('explicitly breaking a reference cycle allows iterative release of all storage',()=>{
  check([null],[...anon(80,[]),declare(0),mark,read(0),read(0),av,op(60),drop,read(0),av,op(61),drop,constant(0),b(6),op(24)],
    'my $r=[];push @$r,$r;pop @$r;$r=undef;',['$r']);
});

const installCode=`${load('0xE804')}\nCALL exec32_view\n${set('C32_ENTRY',0)}\n${set('C32_FUNCTION',0)}\n${load('0xE800')}\nCALL cv32_new\nJP C,failed\n${save('0xE830')}
CALL sv32_make_rv\nJP C,failed\n${save('0xE834')}\n${save('C32_VALUE')}\n${load('probe_bindings')}\n${save('C32_BINDING')}
LD HL,(X32_PAD_ID)\nLD DE,(X32_PAD_ID+2)\nCALL pad32_set\nJP C,failed\n${load('0xE830')}\nCALL sv32_release\nJP C,failed\n${load('0xE834')}\nCALL sv32_release\nJP C,failed\nLD HL,12\nCALL exec32_map`;

test('an RV to a CV reports CODE while a reference to the scalar storing that RV reports REF',()=>{
  check([],[read(0),ref,...print,slot(0),rv,ref,...output],'my $c=sub{};print ref($c),ref(\\$c);',['$c'],{before:installCode});
});

test('a CV cannot be dereferenced as a scalar',()=>{
  const f=program([],[read(0),sv,drop],{bindingRows:[{name:'$c'}],before:installCode});run(f,9);
});

for(const kind of [76,77,78])test(`failed wrapper allocation during OP ${kind} releases the new referent and leaves the old storage undef`,()=>{
  const before=`${load('0xE804')}\nCALL exec32_view\n${load('probe_bindings')}\n${save('C32_BINDING')}\nLD HL,(X32_PAD_ID)\nLD DE,(X32_PAD_ID+2)\nCALL pad32_ensure\nJP C,failed\n${save('0xE830')}\nLD HL,12\nCALL exec32_map\n${set('V32_NAMESPACE+4',0xFFFFFFFF)}`;
  const f=program([],[slot(0),op(kind,1),drop],{bindingRows:[{name:'$r'}],before});live(f);assert.equal(f.memory.read(0xE820),7);
  const storage=record(f,'V32_NAMESPACE',storedId(f,0xE830));assert.equal(storage[0],0);assert.equal(u32(storage,4),1);run(f,7);
});

test('nested anonymous containers preserve the shared inner reference across outer scalar copies',()=>{
  check(['x',3,0,9],[...anon(80,[1]),declare(0),mark,constant(0),read(0),op(81),declare(1),constant(3),read(1),hv,constant(0),op(84),av,constant(2),op(83,1),op(57),drop,read(0),av,constant(2),op(83),...output],
    'my $a=[3];my $h={x=>$a};$h->{x}->[0]=9;print $a->[0];',['$a','$h']);
});

test('indirect array list enumeration can return a deferred hole that writes back through STORE',()=>{
  check([2,9,0],[declare(0,0),slot(0),av,constant(0),op(83,1),drop,mark,read(0),op(77,66),drop,drop,op(54),constant(1),op(57,1),drop,read(0),av,constant(2),op(83),...output],
    'my $r;my $u=\\$r->[2];sub f{$_[0]=9;}f(@$r);print $r->[0];',['$r']);
});
