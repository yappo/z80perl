import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {createHash} from 'node:crypto';
import {assembleFile, runSource, inspectResult} from '../../../build/m20/tools.mjs';
const image=assembleFile('runtime/m20.asm');
const reference=path.resolve('build/m0/reference/perl-5.44.0');
const env={...Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL'))),LANG:'C',LC_ALL:'C'};
const version=spawnSync(reference+'/perl',['-I'+reference+'/lib','-e','print $^V'],{env});
if(version.stdout.toString()!=='v5.44.0') throw new Error('Wrong reference Perl');
const cases=[];
function add(name,source,category='compatibility'){cases.push({name,source,category});}
for(const e of ['1+2','1-2','2*3','6/2','-3','+"abc"','1<2','1<=>2','"a" cmp "b"','!1','defined(1)','length("abcd")','join("-",1,2)','1?2:3','0?2:3','1&&2','0||2','0//2','1+(2*3)','1/(2-2)','(1,2)+3','((),2)+3','(2,())+3']) {
 add('expression '+e,`print ${e},"\\n";`);
 add('argument update '+e,`sub f { $_[0]=9; print $_[0]; } f(${e});`);
}
for(const body of ['43','1;43','1+2;43','(1,43)','(43)','return 43','if(1){43}','"abc"','1<2','0||43','undef','()']) {
 add('constant sub '+body,`sub F () {${body}} print F(),"\\n";`);
 add('constant sub reference '+body,`sub F () {${body}} my $f=\\&F; sub change {$_[0]=9;print $_[0];} change($f->());`);
}
add('runtime string temporary readonly','my $a="a"; print substr($a."bc",1,1,"X");');
add('array alias deletion','my @a=(1,2); sub f {shift @a; $_[0]=7;} f($a[0]); print join(",",@a);');
add('hash alias deletion','my %h=(a=>1); sub f {delete $h{a}; $_[0]=7;} f($h{a}); print exists $h{a};');
add('map returned variable alias','my @a=(1,2); my @b=map {$_} @a; $b[0]=9; print join(",",@a),"/",join(",",@b);');
add('grep returned variable alias','my @a=(1,2); for(grep {1} @a){$_++;} print join(",",@a);');
add('sort returned variable alias','my @a=(2,1); for(sort @a){$_++;} print join(",",@a);');
add('map closure distinct','my @a=(1,2); my @f=map {my $x=$_;sub {$x++}} @a;print $f[0]->(),$f[1]->(),$f[0]->();');
add('argument alias return','my $x=1;sub f {return $_[0]} my $a=f($x);$x=2;print $a;');
add('argument array capture','sub f {my $r=\\@_;return sub {$r->[0]++;}}my $x=1;my $f=f($x);print $f->(),":",$x;');
add('named sub recursive pad','sub f {my $x=$_[0];return $x<2?$x:f($x-1)+f($x-2);}print f(8);');
add('warn empty after die dead','if(0){die "x";}warn "";print "ok";');
add('sub redefinition before call','sub f {1} print f(); sub f {2} print f();');
add('constant redefinition before call','sub f (){1} print f(); sub f (){2} print f();');
add('defined readonly argument','sub f {$_[0]=3;print $_[0]} my $x=1;f(defined $x);');
add('runtime comparison readonly argument','sub f {$_[0]=3;print $_[0]} my $x=1;f($x==1);');
add('runtime not readonly argument','sub f {$_[0]=3;print $_[0]} my $x=1;f(!$x);');
add('runtime boolean foreach','my $x=1;for($x==1){$_=3;print $_;}');
add('conditional uninitialized reference','my $r;print defined $r; if(0){$r->{x}=2;}print defined $r;');
add('nested reference ownership','my $x=1;my $r=\\$x;my $a=[$r];$r=undef;${$a->[0]}=7;print $x;');
if(process.argv[2]) { cases.length=0; cases.push(...JSON.parse(fs.readFileSync(process.argv[2]))); }
const referenceOptions=process.argv.includes('--native')?[]:['-Minteger'];
const dir=fs.mkdtempSync(path.resolve('build/audit-'));
const results=[];
try { for(const c of cases){
 fs.writeFileSync(dir+'/case.pl',c.source);
 const p=spawnSync(reference+'/perl',['-I'+reference+'/lib',...referenceOptions,'case.pl'],{env,cwd:dir,timeout:5000});
 const r=runSource(c.source,{image,maxTstates:30000000}); const o=inspectResult(r);
 const perl={stdout:p.stdout.toString(),stderr:p.stderr.toString(),status:p.status,signal:p.signal};
 const z80={stdout:o.stdout,stderr:o.stderr,code:o.exitCode,termination:o.termination,fault:o.fault,tstates:o.tstates,opCount:o.opCount,svCount:o.svCount,constantBytes:o.constantBytes,cpuHighWaterBytes:o.cpuHighWaterBytes};
 const match=perl.stdout===z80.stdout&&perl.stderr===z80.stderr&&(perl.status===0)===(z80.termination==='normal')&&!perl.signal&&!z80.fault;
 results.push({...c,perl,z80,match});
 if(!match) console.log(JSON.stringify(results.at(-1)));
 }} finally {fs.rmSync(dir,{recursive:true});}
const output={commit:spawnSync('git',['rev-parse','HEAD']).stdout.toString().trim(),reference:'5.44.0',referenceOptions,binarySha256:createHash('sha256').update(image.binary).digest('hex'),note:referenceOptions.length?'Integer pragma used for this exploratory set; no strict/warnings. Differences require classification.':'Native Perl with no pragmas. Differences require classification.',results};
fs.writeFileSync(process.argv[3]??'docs/reviews/z80perl-2026-09-27/probes.json',JSON.stringify(output,null,2)+'\n');
console.log(JSON.stringify({total:results.length,matches:results.filter(x=>x.match).length}));
