import json,subprocess,os
from pathlib import Path
root=Path(__file__).resolve().parents[2];os.chdir(root)
p=root/'build/m0/reference/perl-5.44.0';env={k:v for k,v in os.environ.items() if not k.startswith('PERL')};env.update(LC_ALL='C',LANG='C')
cases=[
('scalar',r'my $x=3;my $r=\$x;print $$r;$$r=4;print $x,ref $r;'),
('scalar-braces',r'my $x=3;my $r=\$x;${$r}++;print $x;'),
('array-sharing','my $a=[1,2];my $b=$a;$b->[0]=9;print $a->[0],ref $a;'),
('hash-sharing','my $a={x=>3};my $b=$a;$b->{x}++;print $a->{x},ref $a;'),
('array-element-held',r'my @a=(3);my $r=\$a[0];@a=(7);print $$r,$a[0];'),
('hash-element-held',r'my %h=(x=>3);my $r=\$h{x};delete $h{x};$h{x}=7;print $$r,$h{x};'),
('array-named',r'my @a=(2,3);my $r=\@a;push @{$r},4;print @a,scalar @{$r};'),
('hash-named',r'my %h=(x=>3);my $r=\%h;$r->{x}=4;print $h{x},scalar %{$r};'),
('nested','my $r={values=>[1,2]};$r->{values}->[1]++;print $r->{values}->[1];'),
('array-nested','my $r=[{x=>3}];print $r->[0]->{x};'),
('vivify-hash-read','my $r;print defined $r->{x},ref $r,scalar %{$r};'),
('vivify-array-read','my $r;print defined $r->[2],ref $r,scalar @{$r};'),
('vivify-scalar-read','my $r;print defined $$r,ref $r;'),
('vivify-nested-read','my $r;print defined $r->{x}->[2],ref $r,ref $r->{x},scalar @{$r->{x}};'),
('vivify-nested-write','my $r;$r->{x}->[2]=7;print $r->{x}->[2],scalar @{$r->{x}};'),
('ref-undef','my $r;print "[",ref($r),"]";'),
('ref-number','print "[",ref(3),"]";'),
('ref-string','print "[",ref("abc"),"]";'),
('ref-ref',r'my $r=[];my $p=\$r;print ref($p);$r=3;print ref($p);'),
('code-ref',r'sub f {return 7;}my $r=\&f;print ref($r),$r->();'),
('anon-code-ref','my $r=sub {return 8;};print ref $r,$r->();'),
('nested-ref',r'my $x=3;my $r=\$x;my $p=\$r;print $$$p;'),
('closure',r'sub f {my @a=(3);return sub {return \@a;};}my $f=f();my $r=$f->();print $r->[0];'),
('arg-scalar',r'sub f { ${$_[0]}++; }my $x=2;f(\$x);print $x;'),
('arg-array','sub f {$_[0]->[0]++;}my $a=[2];f($a);print $a->[0];'),
('arg-hash','sub f {$_[0]->{x}++;}my $a={x=>2};f($a);print $a->{x};'),
('arg-element','sub f {$_[0]++;}my $a=[2];f($a->[0]);print $a->[0];'),
('arg-missing-array','sub f {print scalar @{$r};$_[0]=4;}my $x=0;$r=[];f($r->[2]);print $r->[2];'),
('arg-missing-hash','sub f {print scalar %{$r};$_[0]=4;}my $x=0;$r={};f($r->{x});print $r->{x};'),
('foreach','my $r=[1,2];for(@{$r}){$_++;}print @{$r};'),
('foreach-values','my $r={x=>3};for(values %{$r}){$_++;}print $r->{x};'),
('assign-array','my $r=[1,2];@{$r}=(3,4);print @{$r};'),
('assign-hash','my $r={x=>1};%{$r}=(y=>2);print $r->{y},exists $r->{x};'),
('delete','my $r={x=>3};print exists $r->{x},delete $r->{x},exists $r->{x};'),
('keys-values','my $r={x=>3};print keys %{$r},values %{$r};'),
('empty-anon','my $a=[];my $h={};print scalar @{$a},scalar %{$h};'),
('anon-values-copied','my $x=1;my $a=[$x];$a->[0]=2;print $x,$a->[0];'),
('container-copies-shared','my $r=[1];my @a=($r);my @b=@a;$b[0]->[0]=3;print $a[0]->[0];'),
('element-growth',r'my @a=(3);my $r=\$a[0];$a[100]=7;$$r=4;print $a[0],$a[100];'),
('hash-growth',r'my %h=(x=>3);my $r=\$h{x};my $n=0;while($n<20){$h{$n}=1;$n++;}$$r=4;print $h{x];'),
('self-cycle-break','{my $r=[];$r->[0]=$r;print ref $r->[0];$r->[0]=undef;}'),
('mutual-cycle-break','{my $a=[];my $b={};$a->[0]=$b;$b->{a}=$a;print ref $a->[0];delete $b->{a};}'),
('scalar-cycle-break',r'{my $x;$x=\$x;print ref $x;$x=undef;}'),
('nested-release','{my $r={a=>[1,{b=>[2,3]}]};print $r->{a}->[1]->{b}->[0];}'),
('return-array','sub f {return [1,2];}my $r=f();print @{$r};'),
('return-list','sub f {my $r=[1,2];return @{$r};}print f();'),
('tail-list','sub f {my $r=[1,2];@{$r}}print f();'),
('tail-hash','sub f {my $r={x=>3};%{$r}}print f();'),
('negative','my $r=[1,2];print $r->[-1];'),
('key-effect','my $r={};my $n=0;$r->{++$n}=++$n;print $r->{2},$n;'),
('missing-reference',r'my @a;my $r=\$a[2];print scalar @a;$$r=3;print $a[2];'),
('missing-hash-reference',r'my %h;my $r=\$h{x};print exists $h{x};$$r=3;print $h{x};'),
('scalar-arg-alias',r'sub f {$_[0]++;}my $x=3;my $r=\$x;f($$r);print $x;'),
]
cases=[(n,s.replace('$h{x]','$h{x}')) for n,s in cases]
results=[]
for name,source in cases:
 r=subprocess.run([str(p/'perl'),'-I'+str(p/'lib'),'-e',source],env=env,capture_output=True)
 results.append(dict(name=name,source=source,stdout=r.stdout.decode(),stderr=r.stderr.decode(),status=r.returncode))
 if r.returncode:print(name,r.stderr.decode())
Path('tests/m19/reference-data-cases.json').write_text(json.dumps(results,indent=2)+'\n')
print(len(results),'Perl 5.44.0 probes')
