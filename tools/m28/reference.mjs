import fs from 'node:fs';
import {spawnSync} from 'node:child_process';
import assert from 'node:assert/strict';
const perl='build/m0/reference/perl-5.44.0/perl';
const env=Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL')));
assert.equal(spawnSync(perl,['-e','print $^V'],{env,encoding:'utf8'}).stdout,'v5.44.0');
export const cases=[
 ['normal','my $x=eval { 7 };print $x,":",defined($@)?1:0,":",length($@);'],
 ['caught','my $x=eval { die "oops\\n"; };print defined($x)?1:0,":",$@;print "after";'],
 ['list','my @x=eval { (1,2,3) };print join(",",@x);@x=eval { die "bad\\n" };print ":",scalar(@x),":",$@;'],
 ['return','sub f { my $x=eval { return 7; };print "after:",$x;return 9; } print ":",f();'],
 ['local',' $x=1;eval { local $x=2;die "bad\\n"; };print $x,":",$@;'],
 ['nested','eval { eval { die "inner\\n" };print $@; };print "outer:",length($@);'],
 ['entry',' $@="old";eval { print "in:",$@; };print ":out:",$@;'],
 ['reference','my $r=[];eval { die $r };print ref($@),":",$@==$r?1:0;'],
 ['rethrow','eval { eval { die "one\\n" };die $@; };print $@;'],
 ['empty','eval { die "" };print $@;'],
 ['local-error','eval { local $@="local";die "bad\\n"; };print $@;'],
 ['escape','for(1,2){eval {last;};print "bad";}print "done";'],
 ['warn','eval {warn "warning\\n";7};print length($@);'],
 ['division','my $z=0;eval { print 1/$z; };print $@;'],
];
const records=cases.map(([name,source])=>{const r=spawnSync(perl,['-Ibuild/m0/reference/perl-5.44.0/lib','-e',source],{env,encoding:'utf8',timeout:5000});assert.ifError(r.error);assert.equal(r.signal,null);return {name,source,status:r.status,stdout:r.stdout,stderr:r.stderr};});
fs.mkdirSync('build/m28',{recursive:true});fs.writeFileSync('build/m28/reference.json',JSON.stringify(records,null,2)+'\n');
for(const r of records)console.log(r.name,JSON.stringify({status:r.status,stdout:r.stdout,stderr:r.stderr}));
