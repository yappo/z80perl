import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession} from '../../build/m12/session.mjs';
import {execute,comparePerl,save,observations,image,abi,word} from './helpers.mjs';
const raw=String.raw;
const cases=[
 ['saved-interpolation','my $n=1;my $s="count: $n";$n=2;print $s,"\n";','count: 1\n'],
 ['concat-precedence','print 1 . 2+3, "|", 4+5 . 6;','15|96'],
 ['concat-associated','my $a="a";my $b="b";print $a.$b."c";','abc'],
 ['concat-integer','my $u;print $u . 0 . -32768 . 32767;','0-3276832767'],
 ['concat-copy','my $a="a"."b";my $b=$a;$a="c"."d";print $a,$b;','cdab'],
 ['concat-self','my $a="a"."b";$a=$a;$a=$a.$a;print $a;','abab'],
 ['concat-leave','my $s;if(1){my $a="a"."b";$s=$a;}print $s;','ab'],
 ['concat-clear','my $u;my $a="a"."b";$a=$u;print "[$a]";','[]'],
 ['names',raw`my $x=3;my $xy=4;print "$x/${'${x}'}y/$xy/$_";`,'3/3y/4/'],
 ['braced-suffix',raw`my $x=3;print "${'${x}'}[0]|${'${x}'}{a}|${'${x}'}->a";`,'3[0]|3{a}|3->a'],
 ['quote-snapshot','my $a="a"."b";my $s="$a";$a="new";print $s;','ab'],
 ['empty-quotes','print "",q{},qq{};',''],
 ['q-nesting',raw`print q{a{b}c},"|",q{\{\}\n\\\q};`,'a{b}c|{}\\n\\\\q'],
 ['qq-nesting',raw`my $n=3;print qq{a{$n}b\{c\}};`,'a{3}b{c}'],
 ['q-literal',raw`print q{$n @x "hello"};`,'$n @x "hello"'],
 ['qq-space',raw`my $x=2;print q {a},qq {b$x};`,'ab2'],
 ['escapes',raw`my $x=3;print "\$x\@a\n\r\t\\\"",qq{\$x\{\}};`,'$x@a\n\r\t\\"$x{}'],
 ['quote-lexical','my $x=1;if(1){my $x=2;print "$x";}print "$x";','21'],
 ['default-print','$_="d";print;print();my $r=print;print ":",$r;','ddd:1'],
 ['default-undef','my $r=print();print "[$r]";','[1]'],
 ['default-IV','$_=-32768;print();','-32768'],
 ['default-copy','$_="a"."b";my $r=print();print $r;','ab1'],
 ['print-assignment','my $r=print 2+3;print ":",$r;','5:1'],
 ['print-call-arithmetic','my $r=print(2)+3;print ":",$r;','2:4'],
 ['print-left-arithmetic','my $r=2+print 3+4;print ":",$r;','7:3'],
 ['print-group','my $r=(print 2)+3;print ":",$r;','2:4'],
 ['print-leading-paren','print (2)+3;print "x";','2x'],
 ['print-nested-bare','print "a",print "b","c";','bca1'],
 ['print-nested-call','print("a",print("b"),"c");','ba1c'],
 ['print-return-truth','if(print "x"){print "yes";}','xyes'],
 ['print-return-comparison','if(print(2)<1){print "bad";}else{print "ok";}','2ok'],
 ['print-comment',"print # comment\n(2)+3;print 'x';",'2x'],
 ['print-return-string','my $s="a".print("b");print $s;','ba1'],
 ['print-bare-right','my $s="a".print "b"."c";print $s;','bca1'],
 ['print-empty-right','my $x=2+print;print $x;','3'],
 ['print-nested-evaluation','$_="z";print(print(),print("b"));','zb11'],
 ['concat-truth','my $s=""."0";if($s){print "bad";}else{print "ok";}','ok'],
 ['diagnostic-generated','my $n=3;warn qq{n=$n\n};print "done";','done','n=3\n'],
];
for(const [name,source,stdout,stderr=''] of cases)test('string/print: '+name,()=>{
 const {r}=execute(name,source,{stdout,stderr});comparePerl(name,source,stdout,{stderr});heapInvariant(r);
});
// An independent observer accounts for every physical byte and every owning SV.
export function heapInvariant(r){
 const m=r.memory,w=a=>word(m,a),owners=new Map();
 for(let a=abi.POOL_BASE;a<abi.POOL_END;a+=8)if(m[a]===2&&w(a+6)>0){const p=w(a+2);if(p>=abi.HEAP_BASE&&p<abi.HEAP_END)owners.set(p,(owners.get(p)??0)+1);}
 let a=abi.HEAP_BASE,used=0,live=0,wasFree=false;
 while(a<abi.HEAP_END){const size=w(a),refs=w(a+2);assert.ok(size>=4&&a+size<=abi.HEAP_END,'valid block boundary');
  assert.equal(refs,owners.get(a+4)??0,'one buffer owner per live SV object');
  if(refs){used+=size;live++;owners.delete(a+4);}else assert.equal(wasFree,false,'adjacent free blocks must coalesce');
  wasFree=!refs;a+=size;
 }
 assert.equal(a,abi.HEAP_END);assert.equal(owners.size,0);assert.equal(w(abi.HEAP_USED),used);assert.equal(w(abi.HEAP_LIVE),live);
 assert.ok(w(abi.HEAP_HIGH_WATER)>=used&&w(abi.HEAP_HIGH_WATER)<=abi.HEAP_CAPACITY);
 return {used,live,highWater:w(abi.HEAP_HIGH_WATER)};
}
const metadata={stage:'M12',symbols:abi,origin:image.origin,entry:image.entry,perl:'5.44.0',binarySha256:'test-image'};
function finish(s){while(s.status==='running')s.advance();return s.snapshot();}
test('each OP boundary preserves immutable buffer ownership through aliasing and reclamation',()=>{
 const source='my $a="a"."b";my $b=$a;print $a,$a;$a=$a.$a;print "$b/$a";$b=1;$a=2;';
 const s=new ExecutionSession(metadata,image.binary,source);s.start('compile');finish(s);const snapshots=[];
 while(!s.machine.done){s.start('op');const o=finish(s);heapInvariant(s.machine.result());snapshots.push({op:o.currentOp,heap:o.heap,stack:o.valueStack,pads:o.pads});}
 assert.equal(s.snapshot().stdout,'ababab/abab');assert.equal(s.snapshot().heap.used,0);
 assert.ok(snapshots.some(p=>p.heap.blocks.some(b=>b.refcount===2)));
 assert.ok(snapshots.some(p=>p.pads[0]?.value.refcount>=3&&p.heap.blocks.some(b=>b.refcount===2)),'stack refs do not add buffer owners');
 observations.push({name:'buffer-ownership-op-steps',source,snapshots});
});
for(const n of [10,100,1000])test('variable-sized heap reuse: '+n,()=>{
 const source=`my $i=0;my $s;while($i<${n}){if($i/2*2==$i){$s="a"."b";}else{$s="long"."er";}my $t="$s/$s";$i++;}print $s;`;
 const {r,o}=execute('heap-loop-'+n,source,{stdout:'longer',maxTstates:250_000_000,traceLimit:0});const heap=heapInvariant(r);
 assert.equal(heap.used,10);assert.equal(heap.live,1);assert.equal(heap.highWater,27);
 comparePerl('heap-loop-'+n,source,'longer',{integer:true});observations.push({name:'heap-loop-measure-'+n,source,heap,pool:o.pool,tstates:o.tstates});
});
for(const [name,source,code=23] of [
 ['bare-print-comparison','if(print 2<1){print "x";}'],
 ['right-bare-print-comparison','if(2<print 1){print "x";}'],
 ['parenthesized-bare-print-comparison','if((print 2)<1){print "x";}'],
 ['other-q-delimiter','print q/a/;'],['other-qq-delimiter','print qq[a];'],
 ['array-interpolation','print "@a";'],['array-suffix','print "$x[0]";'],['hash-suffix','print "$x{a}";'],['deref-suffix','print "$x->a";'],
 ['package-suffix','print "$x::a";'],['special-variable','print "$1";'],
 ['unclosed-q','print q{a{b};',21],['unclosed-qq','print qq{a{b};',21],['unclosed-double','print "abc;',21],
 ['unclosed-interpolation','print "${x";'],['unknown-escape','print "\\x41";',21],
 ['warn-parentheses','warn("x");',22],['die-empty','die;',22],['general-comma','print(),"x";',22],
 ])test('explicit subset rejection: '+name,()=>execute(name,source,{code,compileError:true,message:code===21?'Z80 lexical error':code===23?'Z80 unsupported syntax':'Z80 syntax error'}));
test('string to number remains unsupported',()=>execute('PV-numeric','my $x="1"."2";print $x+1;',{code:5,message:'Z80 numeric type error'}));
// 4092 live bytes plus 4 header bytes fit exactly; operands remain alive while
// constructing the result, so use two immutable constants as input.
for(const [name,n,code]of [['heap-exact',2046,0],['heap-too-large',2047,38]])test(name,()=>{
 const source=`my $a='${'x'.repeat(n)}';my $b=$a.$a;print $b;`;
 const {r,o}=execute(name,source,{stdout:code?'':'x'.repeat(n*2),code,...(code?{message:'Z80 string heap capacity error'}:{})});
 if(!code){assert.equal(o.heap.used,4096);heapInvariant(r);comparePerl(name,source,'x'.repeat(n*2));}
});
test('final buffer release coalesces every free block',()=>{
 const source='my $a="a"."b";my $b="long"."string";my $c="c"."d";$b=0;$a=0;$c=0;print "done";';
 const {r,o}=execute('coalesce-all',source,{stdout:'done'});heapInvariant(r);
 assert.deepEqual(o.heap.blocks,[{address:abi.HEAP_BASE,payload:abi.HEAP_BASE+4,size:4096,refcount:0}]);
});
after(()=>save('strings'));
for(const n of [-32768,-32767,-10000,-1000,-100,-10,-1,0,1,9,10,99,100,999,1000,9999,10000,32767])test('IV string conversion '+n,()=>{
 const source=`my $n=${n};print "$n",'|',$n.'';`;
 const {r}=execute('IV-string-'+n,source,{stdout:n+'|'+n});comparePerl('IV-string-'+n,source,n+'|'+n);heapInvariant(r);
});
test('fragmentation reports capacity without destroying surviving buffers',()=>{
 const source=`my $x='${'x'.repeat(1000)}';my $a=$x.'';my $b=$x.'';my $c=$x.'';my $d=$x.'';$b=0;$d=0;my $large=$x.'${'y'.repeat(500)}';`;
 const {r,o}=execute('heap-fragmentation',source,{code:38,message:'Z80 string heap capacity error'});heapInvariant(r);
 assert.equal(o.heap.used,2008);assert.equal(o.heap.highWater,4016);
 assert.equal(Math.max(...o.heap.blocks.filter(b=>!b.refcount).map(b=>b.size)),1084);
 for(const name of ['$a','$c'])assert.equal(Buffer.from(o.pads.find(p=>p.name===name).value.bytes).toString(),'x'.repeat(1000));
});
test('self concatenation requires space for live input and result',()=>{
 const source=`my $x='${'x'.repeat(1000)}';my $a=$x.$x;$a=$a.$a;`;
 const {r,o}=execute('heap-self-capacity',source,{code:38,message:'Z80 string heap capacity error'});heapInvariant(r);
 assert.equal(Buffer.from(o.pads[1].value.bytes).toString(),'x'.repeat(2000));assert.equal(o.heap.used,2004);
});
for(const [name,source,terminator]of [['q','print q{a{b};','"}"'],['qq','print qq{a{b};','"}"'],['double','print "abc;',`'"'`]])test('unterminated quote comparison: '+name,()=>{
 execute('unterminated-'+name,source,{code:21,message:'Z80 lexical error',compileError:true});
 comparePerl('unterminated-'+name,source,'',{abnormal:true,stderr:`Can't find string terminator ${terminator} anywhere before EOF at case.pl line 1.\n`});
});
test('unterminated quote retains its opening line and never runs prior output',()=>{
 const source='print "never";\nprint qq{first\nsecond';
 execute('unterminated-line',source,{code:21,line:2,message:'Z80 lexical error',compileError:true});
 comparePerl('unterminated-line',source,'',{abnormal:true,stderr:'Can\'t find string terminator "}" anywhere before EOF at case.pl line 2.\n'});
});
