import test from 'node:test';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,metadata,imageText,source,run} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

const cases=[
 ['regex-list-expression','my @a=grep\n /a/,\n ("a","b");\nmy @b=map\n /(.)/,\n @a;\nprint @b;'],
 ['regex','my $r=qr/(a)/;\nmy $s="a";\nprint $s =~ $r?1:0;\nprint $1;\nprint "b" !~ /b/?1:0;'],
 ['empty-regex','print "a" =~ //?1:0;\nmy $r=qr//;\nprint ref($r);'],
 ['symbolic-calls','sub f{7}\nmy $n="f";\nmy $r=\\&{$n};\nprint &f(),$r->(),defined &f;\nsub forward{goto &f}\nprint forward();'],
 ['glob-slots','our $x=3;\nmy $r=*x{SCALAR};\n{local *y;*y=*x;print $y}\nprint $$r;'],

 ['phases','BEGIN {\n print "B";\n}\nUNITCHECK { print "U"; }\nCHECK { print "C"; }\nINIT { print "I"; }\nEND { print "E"; }\nprint "R";'],
 ['block-eval','my $x=eval {\n die "bad\\n";\n};\nprint $@;'],
 ['empty-eval','eval {};\nprint length $@;'],
 ['shift/pop','sub f {\n my $x=shift;\n my $y=pop();\n return $x+$y;\n}\nprint f(2,3);'],
 ['return-empty','sub f {\n return;\n}\nprint defined f()?1:0;'],
 ['anonymous-sub','my $f=\n sub {\n return 3;\n};\nprint $f->();'],
 ['callback','sub f { return sub { 4 }; }\nprint f->();'],
 ['empty-push','my @a=(1);\npush @a;\nunshift(@a);\nprint @a;'],
 ['empty-list','my @a=\n ();\nprint scalar @a;'],
 ['empty-references','my $a=\n [];\nmy $h=\n {};\nprint ref($a),ref($h);'],
 ['default-print','$_="x";\nprint;\nprint();'],
 ['default-length','$_="abc";\nprint length;\nprint length();'],
 ['calls','sub f { 2 }\nprint f();\nprint f();'],
 ['empty-blocks','if(1) {} else {}\nwhile(0) {}'],
 ['control','my $n=0;\nwhile($n<2){\n $n++;\n if($n==1){next;}else{print $n;}\n}\nprint $n;'],
 ['foreach','for my $x (1,2) {\n print $x;\n}'],
 ['list-operators','my @a=map {$_+1} (1,2);\nmy @b=grep {$_>1} @a;\nprint sort {$b<=>$a} @b;'],
 ['conditional','my $n=0;\nprint $n ? 1 : 2;\nprint $n || 3;\nprint $n // 4;'],
 ['strings','my $s="abc";\nprint length($s),index($s,"b"),substr($s,1,1);\nprint "x${s}",qq{$s},q{z},join(":",qw(a b));'],
 ['collections','my @a=(1,2);\npush @a,3;\nprint shift @a,pop(@a);\nmy %h=(a=>4);\nprint $h{a},exists $h{a},delete $h{a};'],
 ['references','my $n=3;\nmy $r=\\$n;\nmy $a=[1];\nmy $h={a=>2};\nprint $$r,$a->[0],$h->{a};'],
 ['declarations','my $n;\nmy ($x,undef,@a)=(1,2,3);\nour $g=4;\n{ local $g=5;print $g;}'],
 ['objects','package A;\nsub new {my $class=shift;return bless {},$class;}\nsub x {return 7;}\npackage main;\nmy $o=A->new();\nprint $o->x();'],
 ['constant-sub','sub F () { 1+2 }\nprint F;'],
 ['empty-sub','sub f {}\nmy $f=sub {};\nprint defined f()?1:0;\nprint defined $f->()?1:0;'],
 ['caller','sub f {print scalar caller;}\nf();'],
 ['diagnostic','warn\n "message";'],
 ['empty-quotes','print q{};\nprint qq{};\nprint "";\nmy @a=qw();\nprint scalar @a;'],
 ['multiline-interpolation','my $s="x";\nprint qq{\n$s\n};'],
 ['empty-iteration','my @a=map {$_} ();\nmy @b=grep {$_} ();\nprint sort @a;'],
 ['nested-anonymous','my $f=sub {return sub {return;}};\nmy $g=$f->();\nprint defined $g->()?1:0;'],
 ['postfix','my $n=0;\n$n++ while $n<2;\nprint $n if $n;\nprint $_ for (1,2);'],
];

const exact={
 'shift/pop':[[55,[2,3]],[61,[2,3]]],
 'return-empty':[[31,[2]]],
 'anonymous-sub':[[33,[2]]],
 'callback':[[30,[2]],[34,[2]]],
 'empty-push':[[60,[2,3]]],
 'empty-list':[[54,[2]]],
 'empty-references':[[80,[2]],[81,[4]]],
 'default-print':[[2,[2,3]]],
 'default-length':[[88,[2,3]]],
 'empty-sub':[[33,[2]]],
 'empty-quotes':[[28,[2,3]]],
 'multiline-interpolation':[[28,[2]]],
};

for(const [name,code] of cases)test('all source OPs have locations: '+name,async()=>{
  const ref=spawnSync('build/m0/reference/perl-5.44.0/perl',['-e',code],{encoding:'utf8'});
  assert.equal(ref.status,0,ref.stderr);
  const session=await ExecutionSession.create(metadata,imageText,[source(code)]);
  run(session);
  // This test checks every OP, not the console's bounded initial page.
  // Native function records may fill that page even for a short program.
  const r=session.observe({maxRows:1024});
  assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);
  assert.equal(r.stderr,ref.stderr.replaceAll(' at -e line ',' at case.pl line '));
  assert.deepEqual(r.issues,[]);
  assert.deepEqual(r.ops.filter(o=>!o.line).map(o=>({id:o.id,kind:o.kind})),[]);
  assert(r.ops.every(o=>o.line>=1&&o.line<=code.split('\n').length));
  for(const [kind,lines] of exact[name]??[])assert.deepEqual(r.ops.filter(o=>o.kind===kind).map(o=>o.line),lines,`kind ${kind}`);
  assert.deepEqual(checkBankOwnership(session.memory,session.image.kernel.symbols,{machineRoots:true}).problems,[]);
});
