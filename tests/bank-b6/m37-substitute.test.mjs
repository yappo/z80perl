import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m37/reference.mjs';
const cases=[
 ['dependency-carp-escape',String.raw`my $arg='a"b$c@d\\e';$arg =~ s/([\"\\\$\@])/\\$1/g;print $arg;`],
 ['dependency-carp-eval',String.raw`my $eval="a'b\\c";$eval =~ s/([\\\'])/\\$1/g;print $eval;`],
 ['dependency-exporter-package','my $c="A::B::C";$c =~ s/.*:://;print $c;'],
 ['dependency-exporter-ampersand','my @a=("&one","two");s/^&// foreach @a;print join(":",@a);'],
 ['dependency-exporter-location',String.raw`my $text="failed at lib/Exporter.pm line 10.\n";$text =~ s/ at \S*Exporter\S*.pm line \d+.*\n//;print $text;`],
 ['dependency-exporter-prefix',String.raw`my $sym="&name";print(($sym =~ s/^(\W)//),":",$1,":",$sym);`],
 ['g-anchor-position',String.raw`my $s="abc";pos($s)=1;$s =~ s/\G./X/g;print $s;`],
 ['non-g-anchor-position','my $s="aba";pos($s)=2;$s =~ s/a/X/g;print $s;'],

 ['default-copy','$_="abc";print s/a/X/r,":",$_;'],

 ['empty-replacement','my $s="aba";print(($s =~ s/a//g),":",$s);'],
 ['special-capture',String.raw`my $s="aba";$s =~ s/a/<$&>/g;print $s;`],
 ['replacement-escape',String.raw`my $s="a";$s =~ s/a/\n/;print length($s),":",ord($s);`],
 ['single-quote',String.raw`my $s="a";$s =~ s'a'$1';print $s;`],
 ['single-quote-backslash',String.raw`my $s="a";$s =~ s'a'\\';print length($s),":",$s;`],
 ['target-substr','my $s="abc";substr($s,1,1) =~ s/b/X/;print $s;'],
 ['target-element','my @a=("aba");$a[0] =~ s/a/X/g;print $a[0];'],
 ['readonly','sub f{$_[0] =~ s/a/X/}eval{f("abc")};print length($@)>0?1:0;'],
 ['readonly-no-match','sub f{$_[0] =~ s/z/X/}eval{f("abc")};print length($@)>0?1:0;'],
 ['negative','my $s="aa";print "<",($s !~ s/a/X/g),">",$s;'],
 ['negative-no-match','my $s="aa";print "<",($s !~ s/z/X/g),">",$s;'],
 ['prior-empty','"a" =~ /(a)/;my $s="aa";$s =~ s//X/g;print $s;'],
 ['keep-position-no-match','my $s="aba";$s =~ /a/g;$s =~ s/z/X/;print pos($s);'],
 ['capture-number-position','my $s="xxabcY";$s =~ s/(a)(b)(c)/X/;print join(":",@-),";",join(":",@+);'],

 ['simple','my $s="aba";my $n=($s =~ s/a/X/);print $n,":",$s;'],
 ['global','my $s="aba";print(($s =~ s/a/XY/g),":",$s);'],
 ['capture','my $s="abc";print(($s =~ s/(.)/$1$1/g),":",$s,":",$1);'],
 ['none','my $s="abc";print "<",($s =~ s/z/X/),">",$s;'],
 ['default','$_="abc";s/b/X/;print $_;'],
 ['copy','my $s="abc";print(($s =~ s/b/X/r),":",$s);'],
 ['copy-constant','print("abc" =~ s/b/X/r);'],
 ['empty','my $s="ab";print(($s =~ s//X/g),":",$s);'],
 ['lazy','my $s="ab";print(($s =~ s/.*?/X/g),":",$s);'],
 ['alternate','my $s="ab";print(($s =~ s/(|a)/X/g),":",$s);'],
 ['delimiters','my $s="abc";$s =~ s{b}[X];print $s;'],
 ['ignore-case','my $s="Aa";$s =~ s/a/X/ig;print $s;'],
 ['array','my @a=("X","Y");my $s="ab";$s =~ s/a/@a/;print $s;'],
 ['scope','"q" =~ /(q)/;{my $s="ab";$s =~ s/(a)/X/;print $1}print $1;'],
 ['nested-expr','my $s="aa";print 2+($s =~ s/a/X/g),":",$s;'],
 ['argument','sub f{$_[0] =~ s/a/X/g}my $s="aa";print f($s),":",$s;'],
 ['position','my $s="aba";$s =~ /a/g;$s =~ s/b/X/;print defined(pos($s))?1:0,":",$s;'],
];
for(const [name,code] of cases)test('M37 substitute '+name,async()=>{
 const ref=reference('substitute-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const session=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180_000_000});const r=run(session);
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,phase:r.phase,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(session.memory,s,{machineRoots:true}).problems,[]);
});
