"""Generate M20 expectations only with pinned Perl 5.44.0; no host evaluator."""
import json,subprocess,os,tempfile
from pathlib import Path
root=Path(__file__).resolve().parents[2];os.chdir(root)
p=root/'build/m0/reference/perl-5.44.0'
env={k:v for k,v in os.environ.items() if not k.startswith('PERL')};env.update(LC_ALL='C',LANG='C')
assert subprocess.check_output([str(p/'perl'),'-I'+str(p/'lib'),'-e','print $^V'],env=env)==b'v5.44.0'
cases=[
('length-values','my $x;print defined(length($x)),"/",length(""),"/",length("abc"),"/",length(123),"/",length(-32768);'),
('length-default','$_="abc";print length,"/",length();$_="12345";print length;'),
('length-precedence','print length "ab" . "c","/",length("ab")+2,"/",length(scalar(1,23));'),
('length-return','sub f {return "abcd";}print length f();'),
('length-array','my @a=(1,2,3);print length(@a);'),
('length-missing','print defined length $missing;print defined $missing;'),
('index-iv','print index(12323,23),"/",index(-32768,76),"/",index(123,45);'),
('index-undef','my $u;print index($u,""),"/",index("abc",$u),"/",index($u,"x");'),
('index-bare','print index "abcabc", "bc", 2;'),
('index-context','sub f {return wantarray ? ("wrong","wrong") : "abc";}my @a=(1,2);print index(f(),"b"),index(@a,2);'),
('index-evaluation','my $s="abc";print index($s,$s="b"),"/",$s;'),
('substr-temp','sub f {return "abcd";}print substr(f(),1,2,"X");'),
('substr-expr','my $p="ab";print substr($p."cd",1,2,"X");'),
('substr-readonly','print substr("abcd",1,2,"X");'),
('substr-share','my $a="abcd";my $b=$a;my $old=substr($a,1,2,"X");print $a,",",$b,",",$old;'),
('substr-dynamic-share','my $a="ab"."cd";my $b=$a;my $old=substr($a,1,2,"X");print $a,",",$b,",",$old;'),
('substr-iv','my $x=-32768;print substr($x,1,3,"X"),"/",$x;'),
('substr-read-iv','my $x=12345;print substr($x,1,2),"/",$x+1;'),
('substr-undef','my $x;print defined(substr($x,0)),"/",defined($x);my $o=substr($x,0,0,"ab");print "[",$o,"]",$x;'),
('substr-undef-length','print "[",substr("abc",0,undef),"]";my $x="abc";print substr($x,1,undef,"X"),$x;'),
('substr-array','my @a=("abcd");print substr($a[0],1,2,"X"),$a[0];'),
('substr-hash','my %h=(x=>"abcd");print substr($h{x},1,2,"X"),$h{x};'),
('substr-reference',r'my $x="abcd";my $p=\$x;print substr($$p,1,2,"X"),$x;'),
('substr-nested','my $r={x=>["abcd"]};print substr($r->{x}->[0],1,2,"X"),$r->{x}->[0];'),
('substr-alias','sub f {return substr($_[0],1,2,"X");}my $x="abcd";print f($x),$x;'),
('substr-missing-alias','sub f {print substr($_[0],0,0,"X");}my @a;f($a[2]);print scalar @a,$a[2];'),
('substr-missing-hash-alias','sub f {print substr($_[0],0,0,"X");}my %h;f($h{x});print exists $h{x},$h{x};'),
('substr-foreach','my @a=("abcd","efgh");for(@a){substr($_,1,2,"X");}print @a;'),
('substr-closure','sub f {my $x="abcd";return sub {return substr($x,0,1,"X");};}my $c=f();print $c->(),$c->();'),
('substr-self-replacement','my $x="abcd";print substr($x,1,2,$x),"/",$x;'),
('substr-evaluation','my $x="abcd";print substr($x,0,2,$x="XY"),"/",$x;'),
('substr-bare','my $x="abcd";my $y=substr $x,1,2,"X";print $x,$y;'),
('substr-context','sub f {return wantarray ? "wrong" : "abc";}print substr(f(),1,1);'),
('substr-return','sub f {return substr($_[0],1);}print f("abc");'),
('substr-nested-call','print substr(substr("abcdef",1,4),index("abcd","b"),length("xx"));'),
('join-values','print join("-","abc",123,undef,-32768,""),"/",join(":",()),"/",join("!","a");'),
('join-empty','print "[",join("!"),"]", "[",join("!",()),"]";'),
('join-undef-separator','print join(undef,1,2,3);'),
('join-number-separator','print join(-32,12,34,56);'),
('join-array','my @a=(1,2,3);print join ":", @a;'),
('join-list-return','sub f {return wantarray ? (1,2,3) : 9;}print join("/",f());'),
('join-scalar-separator','my @a=(1,2);print join(@a,"a","b");'),
('join-expression','print join("-",(1,2),3),"/",join("-",1+2,3*4);'),
('join-nested','print join(":",join("-",1,2),join("/",3,4));'),
('join-alias','my $s="-";print join($s,($s="!","a","b"));'),
('join-length','my @a=("ab","cd");print length(join("/",@a));'),
('join-substr','my $s="abcd";print join("/",substr($s,1,2,"X"),$s);'),
('join-empty-elements','print join("/","","",""),"/",join("",1,2);'),
('join-hash','my %h=(x=>3);print join("/",keys %h),join("/",values %h);'),
('join-return','sub f {return join("-", @_);}print f(1,2);'),
('mutable-return','my $x=substr("abcd",1,2);$x.="X";print $x;my $y=join("-",1,2);$y.="Y";print $y;'),
]
for needle in ['', 'a','bc','zz','abcdef']:
 for position in [-32768,-1,0,1,3,4,32767]:
  cases.append((f'index-{needle or "empty"}-{position}',f'print index("abca","{needle}",{position});'))
# Negative start, end overlap, reversed/empty range, signed extrema.
for offset in [-32768,-6,-4,-1,0,2,4,5,32767]:
 for length in [None,-32768,-6,-2,0,2,32767]:
  args=f'"abcd",{offset}'+('' if length is None else f',{length}')
  cases.append((f'substr-{offset}-{length}',f'my $v=substr({args});print defined($v),"[",$v,"]";'))
for offset,length in [(-6,1),(-6,2),(-6,3),(-4,0),(-1,-2),(0,-6),(0,-1),(2,0),(4,2),(5,1),(32767,0)]:
 cases.append((f'replace-{offset}-{length}',f'my $x="abcd";my $old=substr($x,{offset},{length},"X");print "[",$old,"]",$x;'))
results=[]
with tempfile.TemporaryDirectory(dir=root/'build/m20') as d:
 for name,source in cases:
  Path(d,'case.pl').write_text(source)
  r=subprocess.run([str(p/'perl'),'-I'+str(p/'lib'),'case.pl'],cwd=d,env=env,capture_output=True)
  results.append(dict(name=name,source=source,stdout=r.stdout.decode(),stderr=r.stderr.decode(),status=r.returncode))
Path('tests/m20/string-builtin-cases.json').write_text(json.dumps(results,indent=2)+'\n')
print(len(results),'Perl 5.44.0 string probes')
for r in results:
 if r['status']: print(r['name'],r['status'],r['stderr'].strip())
