"""Pinned Perl is the oracle; generated expectations never execute guest code."""
import json, subprocess, os, tempfile, random
from pathlib import Path
root=Path(__file__).resolve().parents[2];os.chdir(root)
p=root/'build/m0/reference/perl-5.44.0'
env={k:v for k,v in os.environ.items() if not k.startswith('PERL')};env.update(LC_ALL='C',LANG='C')
assert subprocess.check_output([str(p/'perl'),'-I'+str(p/'lib'),'-e','print $^V'],env=env)==b'v5.44.0'
cases=[]
def add(n,s): cases.append((n,s))
for op,body in [('map','$_*2'),('grep','$_>1')]:
 for src in ['()','(1)','(1,2,3)','(0,undef,1,2)','@v']:
  add(op+'-list-'+src,f'my @v=(1,2,3);print {op} {{{body}}} {src};')
  add(op+'-scalar-'+src,f'my @v=(1,2,3);my $n={op} {{{body}}} {src};print $n;')
 add(op+'-restore',f'$_="outer";my @v=(1,2);my @r={op} {{$_++;$_}} @v;print @r,"/",@v,"/",$_;')
 add(op+'-sub-tail',f'sub f {{{op} {{{body}}} (1,2,3)}}print f(),"/",scalar f();f();')
 add(op+'-explicit-return',f'sub f {{return {op} {{{body}}} (1,2,3);}}print f(),"/",scalar f();')
 add(op+'-body-return',f'sub f {{my @r={op} {{return $_+7}} (1,2);return 9;}}print f();')
 add(op+'-empty-block',f'print "[",{op} {{;}} (1,2),"]";my $x={op} {{;}} (1,2);print $x;')
 add(op+'-array-alias',f'my @v=(1,2,3);for({op} {{$_>0 ? $_:0}} @v){{$_+=10;}}print @v;')
 add(op+'-scalar-alias',f'my $x=2;my @r={op} {{$_+=4;$_}} ($x);print $x,"/",@r;')
 add(op+'-hash-alias',f'my %h=(x=>1,y=>2);my @r={op} {{$_+=4;$_}} values %h;print $h{{x}},$h{{y}};')
 add(op+'-copy-assignment',f'my @v=(1,2);my @r={op} {{$_}} @v;$r[0]=9;print @v,@r;')
 add(op+'-nested',f'$_=9;my @r={op} {{my $n=$_;my @r={op} {{$_+$n}} (1,2);print $_;scalar @r}} (3,4);print @r,"/",$_;')
 for control in ['last','next','redo']:
  body=f'$_++;{control} if $_<2;$_'
  if control=='redo': body='$_++;redo if $_<2;$_'
  add(op+'-'+control,f'my $n=0;for(1,2){{$n++;my @r={op} {{{body}}} ($n);print @r;}}print "/",$n;')
add('map-zero-many','print map {$_>1 ? ($_,$_*2) : ()} (1,2,3);my $n=map {$_>1 ? ($_,$_*2) : ()} (1,2,3);print "/",$n;')
add('map-list-sub','sub f {return wantarray?(3,4):5;}print map {f()} (1,2);')
add('grep-scalar-sub','sub f {return wantarray?():1;}print grep {f()} (1,2);')
add('map-if','print map {if($_>1){($_,$_*2)}else{()}} (1,2,3);')
add('map-bare-block','print map {;{($_,$_*2)}} (1,2);')
add('map-branch-missing','print map {if($_>1){$_*2}} (1,2);')
add('map-lexical-return','my @r=map {my $n=$_*3;$n} (1,2);print @r;')
add('map-reference',r'my @r=map {my $n=$_;\$n} (1,2);print ${$r[0]},${$r[1]};')
add('map-closure','my @r=map {my $n=$_;sub {$n}} (1,2);print $r[0]->(),$r[1]->();')
add('map-string','print join(":",map {"x".$_} (1,2,3));')
add('map-hash','my %h=map {($_,$_*2)} (1,2);print $h{1},$h{2};')
add('map-join','print join(":",map {($_,$_*2)} grep {$_>1} (1,2,3));')
add('map-wantarray','sub f {map {wantarray?1:defined(wantarray)?2:3} (1)}print f(),scalar f();f();')
for op in ['map','grep']:
 add(op+'-readonly',f'{op} {{$_++}} (1,2);')
 add(op+'-undef-write',f'{op} {{$_=1}} (undef);')
 add(op+'-missing-element',f'my @v;print {op} {{defined($_)}} ($v[2]);print scalar @v;')
 add(op+'-missing-write',f'my @v;print {op} {{$_=7}} ($v[2]);print scalar @v,$v[2];')
 add(op+'-argument-alias',f'sub f {{my @r={op} {{$_+=2;$_}} @_;}}my @v=(1,2);f(@v);print @v;')
 add(op+'-void',f'my @v=(1,2);{op} {{$_+=2}} @v;print @v;')
for s in ['@empty','(1)','(3,2,1)','(1,1,1)','(10,2,100,-2,0)','("z","ab","a","")','(undef,"",0,"0")']:
 add('sort-default-'+s,f'print join(":",sort {s});')
for body in ['$a<=>$b','$b<=>$a','$a cmp $b']:
 add('sort-body-'+body,f'print join(":",sort {{{body}}} (10,2,100,-2,0,2));')
add('sort-restore','$a=7;$b=8;print sort {$a<=>$b} (3,1,2);print "/",$a,$b;')
add('sort-lexical','my $a=8;my $b=9;print sort {$a<=>$b} (2,1);print $a,$b;')
add('sort-lexical-one','$b=77;my $a=0;print sort {$a<=>$b} (2,1);print $a,$b;')
add('sort-return','sub f {my @x=sort {return $a<=>$b} (3,1,2);print @x;return 9;}print f();')
add('sort-return-top','print sort {return $a<=>$b} (3,1,2);')
add('sort-return-nested-map','print sort {my @x=map {return $a<=>$b} (1);9} (3,1,2);')
add('sort-return-empty','print sort {return} (3,1,2);')
add('sort-sub-call','sub f {wantarray?(9,8):$a<=>$b}print sort {f()} (3,1,2);')
add('sort-sub-return','sub f {return wantarray?(9,8):$a<=>$b;}print sort {return f()} (3,1,2);')
add('sort-nested','print sort {my $v=$a<=>$b;my @x=sort {$b<=>$a} (7,8);$v} (3,1,2);')
add('sort-stable','my @x=([2,"a"],[1,"b"],[2,"c"],[1,"d"]);for(sort {$a->[0]<=>$b->[0]} @x){print $_->[1];}')
add('sort-alias','my @x=(3,1,2);for(sort @x){$_+=10;}print @x;')
add('sort-arg-alias','sub f {$_[0]+=10;}my @x=(3,1,2);f(sort @x);print @x;')
add('grep-arg-alias','sub f {$_[0]+=10;}my @x=(3,1,2);f(grep {$_>1} @x);print @x;')
add('sort-copy','my @x=(3,1,2);my @y=sort @x;$y[0]=9;print @x,@y;')
add('sort-wantarray','sub f {my @x=sort {print wantarray?"L":defined(wantarray)?"S":"V";$a<=>$b} (2,1);@x}print f(),scalar f();f();')
add('sort-void','sort {print "BAD";$a<=>$b} (3,2);print "ok";')
add('sort-tail-list','sub f {sort {$a<=>$b} (3,1,2)}print f();')
add('sort-empty-block','print sort {;} (3,1,2);')
for c in ['last','next','redo']:
 add('sort-'+c,f'for(1){{my @x=sort {{{c}}} (2,1);print "X";}}print "end";')
add('sort-inner-loop','print sort {my $v;for(1){$v=$a<=>$b;last;}$v} (3,1,2);')
for op in ['map','grep']:
 add(op+'-die',f'print "before";my @r={op} {{die "bye\\n";$_}} (1,2);print "after";')
 add(op+'-warn',f'print {op} {{warn "w\\n";$_}} (1,2);')
rng=random.Random(20)
for n in range(20):
 values=[rng.randrange(-32768,32768) for _ in range(n)]
 for kind,body in [('lex',''),('num','{$a<=>$b}'),('rev','{$b<=>$a}')]:
  if n==0 and kind=='lex': continue
  add(f'sort-random-{kind}-{n}','print join(":",sort '+body+' ('+','.join(map(str,values))+'));')
add('map-tail-warn','my @r=map {warn "w\\n"} (1,2);print scalar @r,"[",@r,"]";')
add('grep-tail-warn','my @r=grep {warn "w\\n"} (1,2);print @r;')
add('map-condition-false','my @r=map {if($_){2}} (0,1);print scalar @r,"[",@r,"]";')
add('map-condition-empty','my @r=map {if($_){;}else{;}} (0,1);print scalar @r,"[",@r,"]";')
add('sort-condition','print sort {if($a>$b){1}else{if($a<$b){-1}else{0}}} (3,1,2);')
results=[]
with tempfile.TemporaryDirectory(dir=root/'build/m20') as d:
 for name,source in cases:
  Path(d,'case.pl').write_text(source)
  r=subprocess.run([str(p/'perl'),'-I'+str(p/'lib'),'case.pl'],cwd=d,env=env,capture_output=True,timeout=5)
  results.append(dict(name=name,source=source,stdout=r.stdout.decode(),stderr=r.stderr.decode(),status=r.returncode))
Path('tests/m20/list-operator-cases.json').write_text(json.dumps(results,indent=2)+'\n')
print(len(results),'fixed Perl cases')
for c in results:
 if c['status']: print(c['name'],repr(c['stderr']))
