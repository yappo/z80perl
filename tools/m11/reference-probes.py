import pathlib,subprocess,json,tempfile,os
root=pathlib.Path.cwd();ref=root/'build/m0/reference/perl-5.44.0'
cases=[
('answer','sub answer{return 42;} my $r=answer();'),
('empty','sub f{} my $r=f();'),('return-empty','sub f{return;}my $r=f();'),
('tail-expression','sub f{40+2;}my $r=f();'),('tail-my','sub f{my $x=7;}my $r=f();'),
('tail-my-undef','sub f{my $x;}my $r=f();'),('tail-assign','sub f{$x=7;}my $r=f();'),
('tail-preinc','sub f{my $x=7;++$x;}my $r=f();'),('tail-postinc','sub f{my $x=7;$x++;}my $r=f();'),
('tail-undef-postinc','sub f{my $x;$x++;}my $r=f();'),
('tail-if-true','sub f{if(1){7}}my $r=f();'),('tail-if-false','sub f{if(0){7}}my $r=f();'),
('tail-if-empty','sub f{if(1){}}my $r=f();'),('tail-elsif-false','sub f{if(0){7}elsif(0){8}}my $r=f();'),
('tail-while','sub f{my $x=0;while($x<3){$x++;7;}}my $r=f();'),
('tail-while-zero','sub f{while(0){7}}my $r=f();'),
('tail-warn','sub f{warn "w\\n";}my $r=f();'),
('forward','my $r=f();sub f{return 9;}'),('redefine','sub f{1}my $x=f();sub f{2}my $r=$x.f();'),
('sub-in-false','if(0){sub f{9}}my $r=f();'),('nested-sub','sub outer{sub inner{8}return inner();}my $r=inner();'),
('return-outside','return 4;my $r;'),('return-outside-unreached','if(0){return 4;}my $r=7;'),
('undefined','my $r=missing();'),
('return-snapshot','$g=1;sub f{return $g;}sub change{$g=2;return 3;}my $r=f().change();'),
('default-snapshot','$g=1;sub f{$g}sub change{$g=2;return 3;}my $r=f().change();'),
]
env={k:v for k,v in os.environ.items() if not k.startswith('PERL')};env.update(LC_ALL='C',LANG='C')
version=subprocess.run([str(ref/'perl'),'-I'+str(ref/'lib'),'-e','print $^V'],capture_output=True,text=True,env=env,check=True)
assert version.stdout=='v5.44.0'
result=[]
for name,source in cases:
 with tempfile.TemporaryDirectory(dir=root/'build/m11') as tmp:
  pathlib.Path(tmp,'case.pl').write_text(source+'print defined($r) ? "defined[$r]" : "undef";')
  p=subprocess.run([str(ref/'perl'),'-I'+str(ref/'lib'),'case.pl'],cwd=tmp,capture_output=True,text=True,env=env,timeout=5)
  result.append(dict(name=name,source=source,status=p.returncode,stdout=p.stdout,stderr=p.stderr))
pathlib.Path('build/m11/reference-probes.json').write_text(json.dumps(result,indent=2)+'\n')
for r in result:print(json.dumps(r))
