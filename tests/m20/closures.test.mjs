import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {ExecutionSession} from '../../build/m20/session.mjs';
import {execute,comparePerl,save,observations,ownershipInvariant,image,abi} from './helpers.mjs';
const reference=JSON.parse(fs.readFileSync('tests/m20/closure-reference-cases.json'));
for(const c of reference)test('closure reference: '+c.name,()=>{
 if(c.name==='bad-iv'||c.name==='bad-pv'){
  execute(c.name,c.source,{code:46,message:'Z80 unsupported symbolic subroutine reference'});
  comparePerl(c.name,c.source,c.stdout,{stderr:c.stderr,abnormal:true});return;
 }
 execute(c.name,c.source,{stdout:c.stdout,stderr:c.stderr,code:c.status?45:0});
 comparePerl(c.name,c.source,c.stdout,{stderr:c.stderr,abnormal:!!c.status});
});
const cases=[
 ['copy','sub c{my $n=0;sub{$n++;return $n}}my $a=c();my $b=$a;print $a->(),$b->();$a=0;print $b->();','123'],
 ['shared-two','$a=0;$b=0;{my $n=0;$a=sub{$n++;return $n;};$b=sub{$n++;return $n;};}print $a->(),$b->(),$a->();','123'],
 ['mutate-after-capture','my $f;{my $n=1;$f=sub{$n;};$n=7;}print $f->();','7'],
 ['loop-independent','my $i=0;my $a;my $b;while($i<2){my $n=$i;if($i==0){$a=sub{$n++;return $n;};}else{$b=sub{$n++;return $n;};}$i++;}print $a->(),$a->(),$b->();','122'],
 ['block-shadow','my $f;my $n=3;{my $n=7;$f=sub{$n++;return $n;};}print $f->(),$n;','83'],
 ['nested-block-shadow','my $f;{my $n=3;{my $n=7;$f=sub{$n;};}}print $f->();','7'],
 ['same-name-global','$n=9;my $f;{my $n=7;$f=sub{$n;};}print $f->(),$n;','79'],
 ['global-late','my $f=sub{$n;};$n=7;print $f->();','7'],
 ['named-shared','sub outer{my $x=8;sub a{$x++;return $x;}sub b{return $x;}}outer();print a(),b();','99'],
 ['named-in-anon-independent','my $m=sub{my $x=8;sub a{$x++;return $x;}sub b{return $x;}};$m->();print "[",a(),"][",b(),"]";','[1][]'],
 ['returned-grandchild','sub make{my $n=3;sub{sub{$n++;return $n}}}my $a=make();my $b=$a->();$a=0;print $b->(),$b->();','45'],
 ['captured-PV','sub make{my $n=7;my $s="n=$n";sub{$s}}my $f=make();print $f->();$f=0;','n=7'],
 ['captured-PV-mutation','my $f;my $g;{my $s="a"."b";$f=sub{$s=$s."x";return $s;};$g=sub{$s};}print $f->(),$g->();','abxabx'],
 ['anon-nesting-call','print sub{sub{7}}->()->();','7'],
 ['named-nesting-call','sub make{sub{7}}print make()->();','7'],
 ['bare-block-tail','sub f{{my $n=8;$n;}}print f();','8'],
 ['bare-block-tail-call','sub a{8}sub f{{a()}}print f();','8'],
 ['return-through-block','sub f{{my $x="a"."b";return sub{$x};}}my $g=f();print $g->();','ab'],
 ['self-overwrite','my $f;my $n=7;$f=sub{$f=0;return $n;};print $f->();','7'],
 ['captured-recursion','my $f;{my $n=4;my $self;$self=sub{my $x=$n;if($x==0){return 1;}$n--;return $x*$self->();};$f=$self;}print $f->();','24'],
 ['callback-void-context','sub make{sub{while(0){7}}}make->();print 1;','1'],
 ['truth','my $f=sub{0};if($f){print 1;}else{print 0;}','1'],
 ['undef-capture','my $f;{my $n;$f=sub{$n++;return $n;};}print $f->(),$f->();','12'],
 ['global-code-copy','$a=sub{7};$b=$a;$a=0;print $b->();','7'],
];
for(const [name,source,stdout]of cases)test('closure: '+name,()=>{execute(name,source,{stdout});comparePerl(name,source,stdout);});
test('original user example with only the two pragmas removed',()=>{
 const original=fs.readFileSync('examples/post-m7/closure-lifetime.pl','utf8'),source=fs.readFileSync('examples/m20/closure-lifetime.pl','utf8');
 assert.equal(source,original.replace('use strict;\nuse warnings;\n',''));
 const stdout='count: 1\ncount: 2\ncount: 3\nhoge\n';execute('user-example',source,{stdout});comparePerl('user-example',source,stdout);
});
const metadata={stage:'M20',symbols:abi,origin:image.origin,entry:image.entry,perl:'5.44.0',binarySha256:'test-image'};
function finish(s){while(s.status==='running')s.advance();return s.snapshot();}
test('all owners balance at every OP while closures share, copy and release captures',()=>{
 const source='sub c{my $n=0;sub{$n++;return $n;}}my $a=c();my $b=c();my $copy=$a;print $a->(),$copy->(),$b->();$a=0;$copy=0;$b=0;';
 const s=new ExecutionSession(metadata,image.binary,source);s.start('compile');let o=finish(s);const snapshots=[];
 ownershipInvariant(o,o.valueStack);
 while(!s.machine.done){s.start('op');o=finish(s);ownershipInvariant(o,o.valueStack);snapshots.push({op:o.currentOp,pool:o.pool,codePool:o.codePool,codes:o.codes,pads:o.pads,calls:o.calls,heap:o.heap,valueStack:o.valueStack});}
 assert.equal(o.stdout,'121');assert.equal(o.codePool.live,1);assert.equal(o.heap.used,8);assert.equal(o.pool.live,3);
 assert.ok(snapshots.some(x=>x.codes.some(c=>c.anonymous&&c.refcount===2)),'code copy shares a captured environment');
 observations.push({name:'owner-steps',source,snapshots});
});
for(const n of [10,100,1000])test('closure creation and release remains bounded: '+n,()=>{
 const source=`sub c{my $n=7;my $s="n=$n";sub{$n++;return $s;}}my $i=0;while($i<${n}){my $f=c();my $s=$f->();$i++;}print $i;`;
 const {o}=execute('closure-loop-'+n,source,{stdout:String(n),maxTstates:350_000_000,traceLimit:0});
 assert.equal(o.codePool.live,1);assert.equal(o.heap.used,8);assert.equal(o.pool.live,1);assert.equal(o.calls.padBytes,0);
 comparePerl('closure-loop-'+n,source,String(n));
 observations.push({name:'closure-loop-usage-'+n,source,pool:o.pool,heap:o.heap,calls:o.calls,codePool:o.codePool});
});
test('unreachable cycle remains visible without claiming cycle collection',()=>{
 const source='{my $f;$f=sub{$f->();};}print "ok";';const {o}=execute('cycle',source,{stdout:'ok'});
 assert.equal(o.pool.live,1);assert.equal(o.codePool.live,1);assert.equal(o.heap.used,12);assert.equal(o.codes[0].captures[0].svId,o.dynamicSVs[0].id);
 comparePerl('cycle',source,'ok');
});
test('explicitly breaking a cycle releases the code environment',()=>{
 const source='{my $f;$f=sub{$f->();};$f=0;}print "ok";';const {o}=execute('cycle-broken',source,{stdout:'ok'});
 assert.equal(o.pool.live,0);assert.equal(o.codePool.live,0);assert.equal(o.heap.used,0);comparePerl('cycle-broken',source,'ok');
});
test('code text uses the Z80 address and works through every output path',()=>{
 const source='my $f=sub{7};my $s="$f";print $f,"|",$s,"|","".$f;warn $f,"\n";';
 // The first object starts at HEAP_BASE+4. Perl uses its own native pointer.
 const label=`CODE(0x${(abi.HEAP_BASE+4).toString(16)})`;
 execute('code-text',source,{stdout:[label,label,label].join('|'),stderr:label+'\n'});
});
for(const source of ['my $f=sub{1};print $f+1;','my $f=sub{1};$f++;'])test('code values are not implicitly converted into numbers',()=>execute('code-numeric',source,{code:5,message:'Z80 numeric type error'}));
for(const n of [64,65])test('anonymous definition capacity '+n,()=>{
 const {o}=execute('units-'+n,'sub{};'.repeat(n),n===64?{}:{code:43,message:'Z80 function capacity error',compileError:true});
 assert.equal(o.units.length,64);
});
for(const n of [128,129])test('capture table capacity '+n,()=>{
 const vars=Array.from({length:8},(_,i)=>'$v'+i);
 const source=vars.map(v=>'my '+v+';').join('')+Array.from({length:16},()=> 'sub{print '+vars.join(',')+';};').join('')+(n===129?'sub{print $v0;};':'');
 const {o}=execute('captures-'+n,source,n===128?{}:{code:47,message:'Z80 capture table capacity error',compileError:true});
 assert.equal(o.templates.length,128);
});
for(const n of [40,100,150])test('cascading release and CPU stack guard '+n,()=>{
 const source=`my $f;my $i=0;while($i<${n}){my $old=$f;$f=sub{$old};$i++;}$f=0;print $i;`;
 const {o,r}=execute('release-chain-'+n,source,{...(n>=100?{code:8,message:'Z80 runtime error'}:{stdout:String(n)}),maxTstates:100_000_000,traceLimit:0});
 assert.ok(o.cpuHighWaterBytes<=abi.CPU_STACK_TOP-abi.CPU_STACK_MIN);
 if(n<100){assert.equal(o.heap.used,0);assert.equal(o.codePool.live,0);comparePerl('release-chain-'+n,source,String(n));}
 else assert.ok(o.heap.used>0,'fatal errors preserve the partially released state');
 assert.ok([...r.writes.keys()].every(a=>a>=abi.IMAGE_HEADER),'no writes below the image header');
});
for(const n of [100,103])test('code and PV compete for the shared heap '+n,()=>{
 const source=`my $f;my $i=0;my $prefix='abcdefghij';while($i<${n}){my $old=$f;my $s=$prefix.'klmnopqrst';$f=sub{print $s;return $old;};$i++;}print $i;`;
 const {o}=execute('shared-heap-'+n,source,{...(n===100?{stdout:'100'}:{code:38,message:'Z80 string heap capacity error'}),maxTstates:100_000_000,traceLimit:0});
 assert.equal(o.heap.used,n===100?4000:4080);assert.ok(o.heap.highWater<=4096);
});
test('code reference return and die keep the active closure visible',()=>{
 const source='my $f;{my $s="live";$f=sub{warn $s,"\\n";die "stop\\n";};}$f->();print "unreached";';
 const {o}=execute('closure-die',source,{code:35,stderr:'live\nstop\n'});
 assert.equal(o.calls.depth,1);assert.equal(o.calls.frames[0].code,o.codes[0].address);
 comparePerl('closure-die',source,'',{abnormal:true,stderr:'live\nstop\n'});
});
after(()=>save('closures'));
