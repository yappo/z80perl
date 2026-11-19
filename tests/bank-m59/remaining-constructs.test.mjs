import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

// Independent diagnostic inputs for constructs used by the remaining original
// Test::Builder/Test::More source. These are not substitute modules or evidence
// that the originals have completed. Keep each case independent so a failure
// does not prevent the other constructs from being checked.
const cases=[
 ["quote-reference-slice", "my $a=[1,2];print \"@{$a}[1,0]\";"],
 ["quote-reference-element", "my $a=[1,2];print \"${$a}[1]\";"],
 ["quote-reference-hash", "my $h={x=>3};print \"${$h}{x}\";"],
 ["quote-reference-hash-slice", "my $h={x=>3,y=>4};print \"@{$h}{qw(y x)}\";"],
 ["quote-named-brackets", "my @a=(1,2);print \"@{a}[1]\";"],
 ["quote-named-spaces", "my @a=(1,2);my $x=3;print \"@{ a }:${ x }\";"],
 ["quote-unicode-expression", "BEGIN{$^H |= 8388608;}my $あ=3;print \"@{[ $あ+1 ]}\";"],
 ["quote-local-expression", "our $x=1;print \"@{[ do {local $x=3;$x} ]}:$x\";"],
 ["quote-package-call", "package A;sub f{[3]}package main;print \"@{A::f()}\";"],
 ['quote-array-expression',"my $n=3;print \"planned @{[ $n+1 ]} end\\n\";"],
 ['quote-method-expression',"package A;sub n{$_[0]{n}}package main;my $a=bless {n=>4},\"A\";print \"@{[ $a->n ]}\\n\";"],
 ['quote-array-reference',"my $a=[1,2];print \"@{$a}\\n\";"],
 ['quote-call-reference',"sub a{[1,2]}print \"@{a()}\\n\";"],
 ['quote-scalar-expression',"my $n=4;print \"value ${\\($n+1)}\\n\";"],
 ['quote-scalar-reference',"my $n=4;my $r=\\$n;print \"value ${$r}\\n\";"],
 ['quote-nested',"my $n=4;print \"@{[ qq(value $n), q(end) ]}\\n\";"],
 ['quote-separator',"local $\"=\":\";my $a=[1,2];print \"@{$a}\\n\";"],
 ['quote-named-braces',"my @a=(1,2);my $x=3;print \"@{a}:${x}\\n\";"],
 ['quote-literal-braces',"my $var=\"x\";print \"\\${$var}\\n\";"],
 ['quote-regex-expression',"my $n=2;my $s=\"a2\";print $s =~ /a@{[ $n ]}/ ? 1 : 0;"],
 ['quote-replacement-expression',"my $n=2;my $s=\"a\";$s =~ s/a/@{[ $n+1 ]}/;print $s;"],
 ['slice-reference',"my $h={done=>[9,\"file\",7]};my($f,$l)=@{$h->{done}}[1,2];print \"$f:$l\";"],
 ['slice-nested',"my @s=({vals=>[1,2,3]});my @a=@{$s[-1]{vals}}[0,1];print join \":\",@a;"],
 ['method-chain-container',"package A;sub hub{$_[0]}sub meta{$_[0]{m} ||= $_[2]}package main;my $a=bless {},\"A\";push @{$a->hub->meta(\"x\",{todo=>[]})->{todo}} => [2,3];my $v=pop @{$a->hub->meta(\"x\",{todo=>[]})->{todo}};print join \":\",@$v;"],
 ['symbolic-package-local',"our $TODO=\"old\";my $p=\"main\";{local ${ $p . '::TODO' }=\"new\";print $TODO}print $TODO;"],
 ['array-reference-length',"my $a=[1,2];my $b=[3];print $#$a,\":\",$#$b;"],
 ['hash-key-count-condition',"my $a={a=>1,b=>2};my $b={a=>1};my $x=keys %$a > keys %$b ? $a : $b;print scalar keys %$x;"],
 ['default-ref-grep',"my $a=[1,[],2,{}];my @r=grep(ref,@$a);my @s=grep(!ref,@$a);print scalar(@r),\":\",join(\":\",@s);"],
 ['recursive-hash-local',"our %seen=(base=>1);sub f{my$n=shift;local %seen=%seen;$seen{$n}=1;f($n-1) if $n>0;print scalar(keys %seen),\":\"}f(2);print scalar keys %seen;"],
 ['glob-handle-local',"local $\\;local $,;print STDOUT \"x\";my $fh=\\*STDOUT;print {$fh} \"y\";"],
 ['eval-diagnostic-local',"my $ok;my $error;{local $!;local $@;local $SIG{__DIE__};$ok=eval {die \"problem\\n\";1};$error=$@}print defined($ok)?1:0,\":\",$error;"],
 ['eval-line-directive',"my $code=\"#line 8 \\\"example.pl\\\"\\ndie \\\"problem\\\";\";eval $code;print $@;"],
 ['capture-two-values',"my $s=\"abc:123\";my($a,$b)=$s =~ /([^:]+):(\\d+)/;print \"$a:$b\";"],
 ['sort-reference-values',"my @a=(\"c\",[],\"a\",{});my @s=sort grep(!ref,@a);print join \":\",@s;"],
];
for(const [name,code] of cases)test('M59 remaining construct '+name,async()=>{
 const p=reference('m59-remaining-'+name,code);
 assert.equal(p.status,0,'invalid diagnostic input: '+p.stderr);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180000000}),r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
