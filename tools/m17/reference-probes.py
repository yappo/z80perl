import pathlib,subprocess,json,tempfile,os
root=pathlib.Path.cwd();ref=root/'build/m0/reference/perl-5.44.0'
cases=[(c['name'],c['source']) for c in json.loads(pathlib.Path('tests/m17/general-reference-cases.json').read_text())]
cases += [tuple(c) for c in json.loads(pathlib.Path('tests/m17/array-reference-inputs.json').read_text())]
cases += [tuple(c) for c in json.loads(pathlib.Path("tests/m17/argument-reference-inputs.json").read_text()) if c[0] != "missing-removed-existing"]
cases += [(c['name'],c['source']) for c in json.loads(pathlib.Path('tests/m17/loop-reference-cases.json').read_text())]
env={k:v for k,v in os.environ.items() if not k.startswith('PERL')};env.update(LC_ALL='C',LANG='C')
version=subprocess.run([str(ref/'perl'),'-I'+str(ref/'lib'),'-e','print $^V'],capture_output=True,text=True,env=env,check=True)
assert version.stdout=='v5.44.0'
result=[]
for name,source in cases:
 with tempfile.TemporaryDirectory(dir=root/'build/m17') as tmp:
  pathlib.Path(tmp,'case.pl').write_text(source)
  p=subprocess.run([str(ref/'perl'),'-I'+str(ref/'lib'),'case.pl'],cwd=tmp,capture_output=True,text=True,env=env,timeout=5)
  result.append(dict(name=name,source=source,status=p.returncode,stdout=p.stdout,stderr=p.stderr))
pathlib.Path('build/m17/reference-probes.json').write_text(json.dumps(result,indent=2)+'\n')
for r in result:print(json.dumps(r))
