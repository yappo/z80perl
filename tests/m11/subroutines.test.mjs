import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession} from '../../build/m11/session.mjs';
import {execute,comparePerl,save,observations,image,abi,word} from './helpers.mjs';
const cases=[
 ['answer','sub answer{return 42;}my $n=answer();print $n;','42'],
 ['empty','sub f{}my $n=f();print "[$n]";','[]'],
 ['return-empty','sub f{return;}my $n=f();print "[$n]";','[]'],
 ['return-empty-parens','sub f{return();}my $n=f();print "[$n]";','[]'],
 ['return-parens','sub f{return(42);}print f();','42'],
 ['tail-expression','sub f{40+2}print f();','42'],
 ['tail-my','sub f{my $x=7;}print f();','7'],
 ['tail-my-undef','sub f{my $x;}print "[",f(),"]";','[]'],
 ['tail-assign','sub f{$x=7;}print f();','7'],
 ['tail-preinc','sub f{my $x=7;++$x;}print f();','8'],
 ['tail-postinc','sub f{my $x=7;$x++;}print f();','7'],
 ['tail-postundef','sub f{my $x;$x++;}print f();','0'],
 ['tail-predec','sub f{my $x=7;--$x;}print f();','6'],
 ['tail-postdec','sub f{my $x=7;$x--;}print f();','7'],
 ['tail-postundef-dec','sub f{my $x;$x--;}print f();',''],
 ['tail-print','sub f{print "x";}print f();','x1'],
 ['tail-warn','sub f{warn "w\n";}print f();','1','w\n'],
 ['if-true','sub f{if(1){7}}print f();','7'],
 ['if-false','sub f{if(0){7}}print f();','0'],
 ['if-comparison-false','sub f{if(1<0){7}}my $x=f();print "[$x]",$x+0;','[]0'],
 ['if-false-increment','sub f{if(1<0){7}}my $x=f();$x++;print $x;','1'],
 ['false-postinc','sub f{if(1<0){7}}sub g{my $x=f();$x++;}print "[",g(),"]";','[]'],
 ['false-postdec','sub f{if(1<0){7}}sub g{my $x=f();$x--;}print "[",g(),"]";','[]'],
 ['if-false-warn','sub f{if(1<0){7}}warn "[",f(),"]\n";','','[]\n'],
 ['if-false-concat','sub f{if(1<0){7}}my $x="[".f()."]";print $x;','[]'],
 ['if-empty','sub f{if(1){}}my $x=f();print "[$x]";','[]'],
 ['elsif-false','sub f{if(0){7}elsif(0){8}}print f();','0'],
 ['elsif-true','sub f{if(0){7}elsif(1){8}else{9}}print f();','8'],
 ['else','sub f{if(0){7}elsif(0){8}else{9}}print f();','9'],
 ['early-return-if','sub f{my $s="kept"."!";if(1){my $x=$s;return $x;}return "bad";}print f();','kept!'],
 ['early-return-while','sub f{my $i=0;while($i<3){my $s="n=$i";if($i==2){return $s;}$i++;}return "bad";}print f();','n=2'],
 ['forward','print f();sub f{return 9;}','9'],
 ['redefine','sub f{1}my $x=f();sub f{2}print $x,f();','22'],
 ['redefine-local','sub f{my $a=1;$a}sub f{my $b=2;$b}print f();','2'],
 ['false-definition','if(0){sub f{9}}print f();','9'],
 ['nested-definition','sub outer{sub inner{8}return inner();}print inner(),outer();','88'],
 ['name-namespaces','$f=7;sub f{8}print $f,f();','78'],
 ['repeated-call','sub f{my $x=1;$x++;return $x;}print f(),f();','22'],
 ['caller-operands','sub f{7}print 3*f()+2*f(),":",f()+f();','35:14'],
 ['caller-output','sub f{print "x";return 2;}print "a",f(),"b",f();','xxa2b2'],
 ['nested-call','sub a{4}sub b{a()+1}print b();','5'],
 ['implicit-call','sub a{4}sub b{a()}print b();','4'],
 ['implicit-if-call','sub a{4}sub b{if(1){a()}else{0}}print b();','4'],
 ['implicit-else-call','sub a{4}sub b{if(0){0}else{a()}}print b();','4'],
 ['implicit-elsif-call','sub a{4}sub b{if(0){0}elsif(1){a()}}print b();','4'],
 ['explicit-call','sub a{4}sub b{return a();}print b();','4'],
 ['void-loop','sub a{while(0){7}}a();print "ok";','ok'],
 ['nonterminal-void-loop','sub a{while(0){7}}sub b{a();42}print b();','42'],
 ['implicit-void-chain','sub a{while(0){7}}sub b{a()}b();print "ok";','ok'],
 ['explicit-void-chain','sub a{while(0){7}}sub b{return a();}b();print "ok";','ok'],
 ['recursive-factorial','$n=4;sub f{my $x=$n;$n--;if($x<1){return 1;}return $x*f();}print f();','24'],
 ['mutual-recursion','$n=5;sub a{if($n<1){return 0;}$n--;return b()+1;}sub b{if($n<1){return 0;}$n--;return a()+1;}print a();','5'],
 ['recursive-PV','$n=3;sub f{my $s="[$n]";if($n==0){return $s;}$n--;return $s.f();}print f();','[3][2][1][0]'],
 ['returned-PV','sub f{my $n=42;return "n=$n";}my $s=f();my $t=$s;$s="x";print $t;','n=42'],
 ['tail-PV','sub f{my $n=42;"n=$n"}print f();','n=42'],
 ['return-global-snapshot','$g=1;sub f{return $g;}sub c{$g=2;return 3;}print f().c();','13'],
 ['tail-global-snapshot','$g=1;sub f{$g}sub c{$g=2;return 3;}print f().c();','13'],
 ['return-caller-shadow','my $x=8;sub f{my $x=2;return $x;}print f(),$x;','28'],
 ['call-in-condition','sub f{2}if(f()+1==3){print "yes";}','yes'],
 ['return-outside-unreached','if(0){return 4;}print 7;','7'],
 ['call-comment','sub f{9}print f # gap\n();','9'],
];
for(const [name,source,stdout,stderr='']of cases)test('subroutine: '+name,()=>{
 execute(name,source,{stdout,stderr});comparePerl(name,source,stdout,{stderr});
});
for(const [name,source,stderr,code,stdout='']of [
 ['undefined','print "before";missing();','Undefined subroutine &main::missing called at case.pl line 1.\n',39,'before'],
 ['undefined-nested','sub f{\nmissing();}\nf();','Undefined subroutine &main::missing called at case.pl line 2.\n',39],
 ['return-outside','return 4;',"Can't return outside a subroutine at case.pl line 1.\n",40],
 ['return-side-effect','return print "x";',"Can't return outside a subroutine at case.pl line 1.\n",40,'x'],
 ['die-inside','sub f{my $s="hel"."lo";die $s;}f();print "never";','hello at case.pl line 1.\n',35],
])test('subroutine diagnostic: '+name,()=>{
 execute(name,source,{stdout,stderr,code});comparePerl(name,source,stdout,{stderr,abnormal:true});
});
for(const source of [
 'my $x=2;sub f{return $x;}','my $x=2;sub f{$x=3;}','my $x=2;sub f{return "$x";}',
 'sub a{my $x=2;sub b{return $x;}}', 'my $x=2;sub f{my $x=$x;}',
 'sub f{my $x=2;sub f{return $x;}}'
])test('reject external lexical capture: '+source,()=>execute('capture',source,{code:23,compileError:true,message:'Z80 unsupported lexical capture'}));
for(const source of ['sub f($x){return 1;}','sub f{1}print f(2);','sub f{1}f 2;','my $f=sub{1};','sub f{return 1,2;}'])test('reject later sub syntax: '+source,()=>{
 // Rejection stage varies between unsupported bare names and parser errors.
 execute('sub-syntax',source,{code:source.includes('f 2')?23:22,compileError:true,message:source.includes('f 2')?'Z80 unsupported syntax':'Z80 syntax error'});
});
for(const source of ['sub f{while(0){7}}print f();','sub f{my $i=0;while($i<2){$i++;}}my $r=f();','sub f{if(1){while(0){7}}}print f();'])test('explicit error for unspecified scalar loop result',()=>
 execute('loop-result',source,{code:44,message:'Z80 unspecified loop return value; use explicit return'}));
const metadata={stage:'M11',symbols:abi,origin:image.origin,entry:image.entry,perl:'5.44.0',binarySha256:'test-image'};
function finish(s){while(s.status==='running')s.advance();return s.snapshot();}
test('recursive frames retain caller operands and distinct SVs, then unwind completely',()=>{
 const source='$n=3;sub f{my $x=$n;my $s="n=$x";if($x==0){return $s;}$n--;return $s.f();}my $s=f();print $s;';
 const s=new ExecutionSession(metadata,image.binary,source);s.start('compile');const c=finish(s);
 assert.equal(c.functions.length,1);assert.equal(c.calls.depth,0);assert.equal(c.pool.live,0);
 assert.ok(c.ops.filter(op=>op.kind===abi.OP_RETURN).every(op=>op.flags===1));
 assert.ok(c.ops.filter(op=>op.kind===abi.OP_ENTERSUB).every(op=>op.flags===0));
 const snapshots=[];
 while(!s.machine.done){s.start('op');const o=finish(s);const m=s.machine.memory;
  // Account for all current bindings, saved bindings, frame values and stack entries.
  const counts=new Map();for(const id of [...o.pads,...o.globals].map(p=>p.value.id).concat(o.calls.savedPads.map(p=>p.svId),o.calls.frames.map(f=>f.lastValue),o.valueStack))if(id>256)counts.set(id,(counts.get(id)??0)+1);
  for(const v of o.dynamicSVs)assert.equal(v.refcount,counts.get(v.id),`SV ${v.id} at OP ${o.currentOp}`);
  snapshots.push({op:o.currentOp,calls:o.calls,pads:o.pads,pool:o.pool,heap:o.heap,values:o.valueStack});
 }
 const o=s.snapshot();assert.equal(o.stdout,'n=3n=2n=1n=0');assert.equal(o.calls.depth,0);assert.equal(o.calls.padBytes,0);assert.equal(o.calls.highWaterBytes,64);
 const deep=snapshots.find(x=>x.calls.depth===4&&x.calls.savedPads.filter(p=>p.svId).length===6);assert.ok(deep,'three callers saved both pad values');
 observations.push({name:'recursive-owner-steps',source,snapshots});
});
for(const n of [10,100,1000])test('repeated PV-return calls reclaim all callee resources: '+n,()=>{
 const source=`sub f{my $x=7;my $s="[$x]";return $s;}my $i=0;while($i<${n}){my $x=f();$i++;}print $i;`;
 const {o}=execute('call-loop-'+n,source,{stdout:String(n),traceLimit:0,maxTstates:250_000_000});
 assert.equal(o.calls.highWaterBytes,16);assert.equal(o.calls.padHighWaterBytes,8);assert.equal(o.heap.used,0);assert.equal(o.heap.highWater,7);
 comparePerl('call-loop-'+n,source,String(n));observations.push({name:'call-loop-usage-'+n,source,calls:o.calls,pool:o.pool,heap:o.heap,tstates:o.tstates});
});
for(const n of [31,32])test('call depth boundary with '+(n+1)+' calls',()=>{
 const source=`$n=${n};sub f{if($n==0){return 42;}$n--;return f();}print f();`;
 const code=n===32?41:0;const {o}=execute('call-depth-'+n,source,{stdout:code?'':'42',code,...(code?{message:'Z80 call stack capacity error'}:{})});
 assert.equal(o.calls.highWaterBytes,512);if(!code)comparePerl('call-depth-'+n,source,'42');
});
for(const n of [3,4])test('saved pad capacity boundary '+n,()=>{
 const source=`$n=${n};sub f{if(0){`+Array.from({length:128},(_,i)=>`my $v${i};`).join('')+'}if($n){$n--;return f();}return 7;}print f();';
 const code=n===4?42:0;const {o}=execute('saved-pads-'+n,source,{stdout:code?'':'7',code,...(code?{message:'Z80 saved pad capacity error'}:{})});assert.equal(o.calls.padHighWaterBytes,2048);
 if(!code)comparePerl('saved-pads-'+n,source,'7');
});
for(const n of [64,65])test('function table boundary '+n,()=>{
 const source=Array.from({length:n},(_,i)=>`sub f${i}{}`).join('')+'print "ok";';
 const code=n===65?43:0;execute('functions-'+n,source,{stdout:code?'':'ok',code,...(code?{message:'Z80 function capacity error',compileError:true}:{})});if(!code)comparePerl('functions-'+n,source,'ok');
});
test('partial pad save failure records every saved owner and high water',()=>{
 const source='$n=6;sub f{if(0){'+Array.from({length:100},(_,i)=>`my $v${i};`).join('')+'}if($n){$n--;return f();}return 7;}print f();';
 const {o}=execute('saved-pads-partial',source,{code:42,message:'Z80 saved pad capacity error'});
 assert.equal(o.calls.padBytes,2048);assert.equal(o.calls.padHighWaterBytes,2048);
 assert.equal(o.calls.depth,6);assert.equal(o.calls.savedPads.length,512);
});
after(()=>save('subroutines'));
